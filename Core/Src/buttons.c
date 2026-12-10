/**
  ******************************************************************************
  * @file    buttons.c
  * @brief   Non-blocking Debounced Push-Button Driver (PB8, PC6, PB9, PC5).
  ******************************************************************************
  */

#include "buttons.h"
#include <string.h>

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    bool          active_low;
    bool          raw_pressed;
    bool          stable_pressed;
    bool          long_sent;
    uint32_t      debounce_ts;
    uint32_t      press_ts;
    uint32_t      repeat_ts;
} ButtonState_t;

static ButtonState_t s_btns[BTN_COUNT];
static ButtonEvent_t s_q[BTN_QUEUE_SIZE];
static uint8_t       s_q_head  = 0U;
static uint8_t       s_q_tail  = 0U;
static uint32_t      s_last_ms = 0U;

static void push_evt(ButtonId_t id, ButtonEventType_t type, uint32_t dur)
{
    uint8_t next = (uint8_t)((s_q_head + 1U) % BTN_QUEUE_SIZE);
    if (next == s_q_tail) {
        s_q_tail = (uint8_t)((s_q_tail + 1U) % BTN_QUEUE_SIZE);
    }
    s_q[s_q_head].id          = id;
    s_q[s_q_head].type        = type;
    s_q[s_q_head].duration_ms = dur;
    s_q_head = next;
}

void Buttons_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    memset(s_btns, 0, sizeof(s_btns));
    s_btns[BTN_ID_UP].port     = BTN_UP_GPIO_Port;     s_btns[BTN_ID_UP].pin     = BTN_UP_Pin;
    s_btns[BTN_ID_DOWN].port   = BTN_DOWN_GPIO_Port;   s_btns[BTN_ID_DOWN].pin   = BTN_DOWN_Pin;
    s_btns[BTN_ID_SELECT].port = BTN_SELECT_GPIO_Port; s_btns[BTN_ID_SELECT].pin = BTN_SELECT_Pin;
    s_btns[BTN_ID_BACK].port   = BTN_BACK_GPIO_Port;   s_btns[BTN_ID_BACK].pin   = BTN_BACK_Pin;

    /* Probe each button with internal pull-up to support both active-LOW and ext pull-down active-HIGH */
    for (uint8_t i = 0U; i < BTN_COUNT; i++) {
        GPIO_InitStruct.Pin  = s_btns[i].pin;
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
        GPIO_InitStruct.Pull = GPIO_PULLUP;
        HAL_GPIO_Init(s_btns[i].port, &GPIO_InitStruct);
    }
    for (volatile uint32_t d = 0U; d < 200U; d++) {
        __NOP();
    }
    for (uint8_t i = 0U; i < BTN_COUNT; i++) {
        if (HAL_GPIO_ReadPin(s_btns[i].port, s_btns[i].pin) == GPIO_PIN_RESET) {
            s_btns[i].active_low = false;
            GPIO_InitStruct.Pin  = s_btns[i].pin;
            GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
            GPIO_InitStruct.Pull = GPIO_PULLDOWN;
            HAL_GPIO_Init(s_btns[i].port, &GPIO_InitStruct);
        } else {
            s_btns[i].active_low = true;
        }
    }

    s_q_head = 0U;
    s_q_tail = 0U;
}

void Buttons_Update(void)
{
    uint32_t now = HAL_GetTick();
    if ((now - s_last_ms) < 5U) {
        return;
    }
    s_last_ms = now;

    for (uint8_t i = 0U; i < BTN_COUNT; i++) {
        GPIO_PinState val = HAL_GPIO_ReadPin(s_btns[i].port, s_btns[i].pin);
        bool pressed = s_btns[i].active_low ? (val == GPIO_PIN_RESET) : (val == GPIO_PIN_SET);

        if (pressed != s_btns[i].raw_pressed) {
            s_btns[i].raw_pressed = pressed;
            s_btns[i].debounce_ts = now;
        }

        if ((now - s_btns[i].debounce_ts) >= BTN_DEBOUNCE_MS) {
            if (s_btns[i].raw_pressed != s_btns[i].stable_pressed) {
                s_btns[i].stable_pressed = s_btns[i].raw_pressed;
                if (s_btns[i].stable_pressed) {
                    s_btns[i].press_ts  = now;
                    s_btns[i].repeat_ts = now + BTN_REPEAT_DELAY_MS;
                    s_btns[i].long_sent = false;
                    push_evt((ButtonId_t)i, BTN_EVT_PRESS, 0U);
                } else {
                    push_evt((ButtonId_t)i, BTN_EVT_RELEASE, now - s_btns[i].press_ts);
                }
            } else if (s_btns[i].stable_pressed) {
                uint32_t dur = now - s_btns[i].press_ts;
                if (!s_btns[i].long_sent && dur >= BTN_LONG_PRESS_MS) {
                    s_btns[i].long_sent = true;
                    push_evt((ButtonId_t)i, BTN_EVT_LONG_PRESS, dur);
                }
                if ((i == BTN_ID_UP || i == BTN_ID_DOWN) &&
                    (int32_t)(now - s_btns[i].repeat_ts) >= 0) {
                    s_btns[i].repeat_ts = now + BTN_REPEAT_RATE_MS;
                    push_evt((ButtonId_t)i, BTN_EVT_REPEAT, dur);
                }
            }
        }
    }
}

bool Buttons_GetEvent(ButtonEvent_t *evt)
{
    if (evt == NULL || s_q_head == s_q_tail) {
        return false;
    }
    *evt = s_q[s_q_tail];
    s_q_tail = (uint8_t)((s_q_tail + 1U) % BTN_QUEUE_SIZE);
    return true;
}

bool Buttons_IsPressed(ButtonId_t id)
{
    if ((uint8_t)id >= BTN_COUNT) {
        return false;
    }
    return s_btns[(uint8_t)id].stable_pressed;
}

bool Buttons_IsActiveLow(ButtonId_t id)
{
    if ((uint8_t)id >= BTN_COUNT) {
        return true;
    }
    return s_btns[(uint8_t)id].active_low;
}
