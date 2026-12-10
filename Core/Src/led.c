/**
  ******************************************************************************
  * @file    led.c
  * @brief   Centralized Non-Blocking LED Manager (PC1 LED1, PB0 LED2, PB10 LED3, PA1 LED4).
  ******************************************************************************
  */

#include "led.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    bool          on;
    bool          pulsing;
    uint32_t      pulse_end;
    bool          blinking;
    uint16_t      blink_half_ms;
    uint32_t      blink_ts;
} LedSlot_t;

static LedSlot_t       s_leds[LED_COUNT];
static bool            s_rgb[3]       = { false, false, false };
static LedEffectMode_t s_mode         = LED_MODE_MANUAL;
static bool            s_fx_enabled   = true;
static bool            s_app_override = false;
static uint16_t        s_fx_step_ms   = 140U;
static uint8_t         s_fx_step      = 0U;
static uint32_t        s_fx_ts        = 0U;
static uint8_t         s_breath_phase = 0U;
static uint8_t         s_breath_pwm   = 0U;
static uint32_t        s_last_upd     = 0U;

static void write_hw(LedId_t id, bool on)
{
    s_leds[id].on = on;
    HAL_GPIO_WritePin(s_leds[id].port, s_leds[id].pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    s_leds[LED_ID_RED].port    = LED_RED_GPIO_Port;    s_leds[LED_ID_RED].pin    = LED_RED_Pin;
    s_leds[LED_ID_GREEN].port  = LED_GREEN_GPIO_Port;  s_leds[LED_ID_GREEN].pin  = LED_GREEN_Pin;
    s_leds[LED_ID_BLUE].port   = LED_BLUE_GPIO_Port;   s_leds[LED_ID_BLUE].pin   = LED_BLUE_Pin;
    s_leds[LED_ID_YELLOW].port = LED_YELLOW_GPIO_Port; s_leds[LED_ID_YELLOW].pin = LED_YELLOW_Pin;

    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    for (uint8_t i = 0U; i < LED_COUNT; i++) {
        GPIO_InitStruct.Pin = s_leds[i].pin;
        HAL_GPIO_Init(s_leds[i].port, &GPIO_InitStruct);
    }

    HAL_GPIO_WritePin(GPIOC, RGB_R_Pin | RGB_G_Pin | RGB_B_Pin, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin = RGB_R_Pin | RGB_G_Pin | RGB_B_Pin;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    LED_AllOff();
}

void LED_SetRGB(bool r, bool g, bool b)
{
    s_rgb[0] = r;
    s_rgb[1] = g;
    s_rgb[2] = b;
    HAL_GPIO_WritePin(RGB_R_GPIO_Port, RGB_R_Pin, r ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(RGB_G_GPIO_Port, RGB_G_Pin, g ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(RGB_B_GPIO_Port, RGB_B_Pin, b ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool LED_GetRGB(uint8_t channel)
{
    return (channel < 3U) ? s_rgb[channel] : false;
}

void LED_Set(LedId_t id, bool on)
{
    if ((uint8_t)id >= LED_COUNT) { return; }
    s_mode = LED_MODE_MANUAL;
    s_leds[id].pulsing  = false;
    s_leds[id].blinking = false;
    write_hw(id, on);
}

void LED_Toggle(LedId_t id)
{
    if ((uint8_t)id >= LED_COUNT) { return; }
    s_mode = LED_MODE_MANUAL;
    write_hw(id, !s_leds[id].on);
}

bool LED_GetState(LedId_t id)
{
    if ((uint8_t)id >= LED_COUNT) { return false; }
    return s_leds[id].on;
}

void LED_AllOff(void)
{
    s_mode = LED_MODE_MANUAL;
    for (uint8_t i = 0U; i < LED_COUNT; i++) {
        s_leds[i].pulsing  = false;
        s_leds[i].blinking = false;
        write_hw((LedId_t)i, false);
    }
    LED_SetRGB(false, false, false);
}

void LED_AllOn(void)
{
    s_mode = LED_MODE_MANUAL;
    for (uint8_t i = 0U; i < LED_COUNT; i++) {
        s_leds[i].pulsing  = false;
        s_leds[i].blinking = false;
        write_hw((LedId_t)i, true);
    }
}

void LED_Pulse(LedId_t id, uint16_t duration_ms)
{
    if ((uint8_t)id >= LED_COUNT || !s_fx_enabled) { return; }
    s_leds[id].pulsing   = true;
    s_leds[id].pulse_end = HAL_GetTick() + duration_ms;
    write_hw(id, true);
}

void LED_StartBlink(LedId_t id, uint16_t period_ms)
{
    if ((uint8_t)id >= LED_COUNT) { return; }
    s_mode = LED_MODE_BLINK;
    s_leds[id].blinking      = true;
    s_leds[id].blink_half_ms = (uint16_t)(period_ms / 2U);
    if (s_leds[id].blink_half_ms < 20U) { s_leds[id].blink_half_ms = 20U; }
    s_leds[id].blink_ts = HAL_GetTick();
    write_hw(id, true);
}

static void init_pattern(LedEffectMode_t mode, uint16_t step_ms)
{
    s_mode       = mode;
    s_fx_step_ms = (step_ms < 20U) ? 20U : step_ms;
    s_fx_step    = 0U;
    s_fx_ts      = HAL_GetTick();
    for (uint8_t i = 0U; i < LED_COUNT; i++) {
        s_leds[i].blinking = false;
        s_leds[i].pulsing  = false;
    }
}

void LED_StartRunning(uint16_t step_ms)
{
    init_pattern(LED_MODE_RUNNING, step_ms);
    for (uint8_t i = 0U; i < LED_COUNT; i++) { write_hw((LedId_t)i, (i == 0U)); }
}

void LED_StartAlternating(uint16_t step_ms)
{
    init_pattern(LED_MODE_ALTERNATING, step_ms);
    write_hw(LED_ID_RED, true);
    write_hw(LED_ID_GREEN, false);
    write_hw(LED_ID_BLUE, true);
    write_hw(LED_ID_YELLOW, false);
}

void LED_StartSequential(uint16_t step_ms)
{
    init_pattern(LED_MODE_SEQUENTIAL, step_ms);
    LED_AllOff();
    s_mode = LED_MODE_SEQUENTIAL;
}

void LED_StartBreathing(uint16_t step_ms)
{
    init_pattern(LED_MODE_BREATHING, step_ms);
    s_breath_phase = 0U;
    s_breath_pwm   = 0U;
}

void LED_SetMusicSync(uint8_t beat_step)
{
    if (!s_fx_enabled) { return; }
    s_mode = LED_MODE_MUSIC_SYNC;
    for (uint8_t i = 0U; i < LED_COUNT; i++) {
        write_hw((LedId_t)i, ((beat_step & (1U << i)) != 0U) || ((beat_step % LED_COUNT) == i));
    }
    LED_SetRGB((beat_step & 1U) != 0U, (beat_step & 2U) != 0U, (beat_step & 4U) != 0U);
}

void LED_SetEffectsEnabled(bool enabled)
{
    s_fx_enabled = enabled;
    if (!enabled) {
        LED_AllOff();
    }
}

bool LED_IsEffectsEnabled(void) { return s_fx_enabled; }

void LED_SetAppOverride(bool override_active)
{
    s_app_override = override_active;
}

void LED_RestoreDefault(bool app_running)
{
    s_app_override = false;
    LED_AllOff();
    if (!s_fx_enabled) { return; }
    write_hw(app_running ? LED_ID_BLUE : LED_ID_GREEN, true);
    LED_SetRGB(false, !app_running, app_running);
}

void LED_RunBootAnimation(void)
{
    if (!s_fx_enabled) { return; }
    for (uint8_t pass = 0U; pass < 2U; pass++) {
        for (uint8_t i = 0U; i < LED_COUNT; i++) {
            LED_AllOff();
            write_hw((LedId_t)i, true);
            HAL_Delay(40);
        }
    }
    LED_RestoreDefault(false);
}

void LED_Update(void)
{
    uint32_t now = HAL_GetTick();

    if (s_mode == LED_MODE_BREATHING) {
        /* 10-step software PWM breathing at ~100 Hz */
        s_breath_pwm = (uint8_t)((s_breath_pwm + 1U) % 10U);
        if ((now - s_fx_ts) >= (uint32_t)(s_fx_step_ms / 10U + 15U)) {
            s_fx_ts = now;
            s_breath_phase = (uint8_t)((s_breath_phase + 1U) % 20U);
        }
        uint8_t duty = (s_breath_phase < 10U) ? s_breath_phase : (uint8_t)(19U - s_breath_phase);
        bool on = (s_breath_pwm < duty);
        for (uint8_t i = 0U; i < LED_COUNT; i++) { write_hw((LedId_t)i, on); }
        return;
    }

    if ((now - s_last_upd) < 10U) {
        return;
    }
    s_last_upd = now;

    if (s_mode == LED_MODE_RUNNING && (now - s_fx_ts) >= s_fx_step_ms) {
        s_fx_ts = now;
        s_fx_step = (uint8_t)((s_fx_step + 1U) % LED_COUNT);
        for (uint8_t i = 0U; i < LED_COUNT; i++) { write_hw((LedId_t)i, (i == s_fx_step)); }
        LED_SetRGB((s_fx_step == 0U), (s_fx_step == 1U), (s_fx_step >= 2U));
        return;
    }

    if (s_mode == LED_MODE_ALTERNATING && (now - s_fx_ts) >= s_fx_step_ms) {
        s_fx_ts = now;
        s_fx_step ^= 1U;
        for (uint8_t i = 0U; i < LED_COUNT; i++) {
            write_hw((LedId_t)i, ((i & 1U) == s_fx_step));
        }
        return;
    }

    if (s_mode == LED_MODE_SEQUENTIAL && (now - s_fx_ts) >= s_fx_step_ms) {
        s_fx_ts = now;
        s_fx_step = (uint8_t)((s_fx_step + 1U) % (LED_COUNT * 2U));
        for (uint8_t i = 0U; i < LED_COUNT; i++) {
            bool on = (s_fx_step < LED_COUNT) ? (i <= s_fx_step) : (i >= (s_fx_step - LED_COUNT + 1U));
            write_hw((LedId_t)i, on);
        }
        return;
    }

    for (uint8_t i = 0U; i < LED_COUNT; i++) {
        if (s_leds[i].pulsing && (int32_t)(now - s_leds[i].pulse_end) >= 0) {
            s_leds[i].pulsing = false;
            write_hw((LedId_t)i, false);
        } else if (s_leds[i].blinking && (now - s_leds[i].blink_ts) >= s_leds[i].blink_half_ms) {
            s_leds[i].blink_ts = now;
            write_hw((LedId_t)i, !s_leds[i].on);
        }
    }
    (void)s_app_override;
}
