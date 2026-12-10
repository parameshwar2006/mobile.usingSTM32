/**
  ******************************************************************************
  * @file    buzzer.c
  * @brief   Non-blocking TIM3 Interrupt Tone Buzzer Driver on PA4.
  ******************************************************************************
  */

#include "buzzer.h"

#define BUZZER_QUEUE_LEN 16U

static TIM_HandleTypeDef *s_htim       = NULL;
static bool               s_enabled     = true;
static bool               s_active_mode = false; /* false=PWM/IRQ tones, true=solid HIGH for active buzzers */
static bool               s_playing     = false;
static volatile bool      s_tone_active = false;
static volatile bool      s_pin_high    = false;
static uint32_t           s_note_end    = 0U;
static uint32_t           s_last_upd    = 0U;

static BuzzerNote_t s_seq[BUZZER_QUEUE_LEN];
static uint8_t      s_seq_len = 0U;
static uint8_t      s_seq_idx = 0U;

static uint32_t get_tim3_clock_hz(void)
{
    uint32_t pclk1 = HAL_RCC_GetPCLK1Freq();
    /* On STM32F4, if APB1 prescaler != 1, TIM3 clock = 2 * PCLK1 */
    if ((RCC->CFGR & RCC_CFGR_PPRE1) != RCC_CFGR_PPRE1_DIV1) {
        return pclk1 * 2U;
    }
    return pclk1;
}

static void buzzer_pin_low(void)
{
    s_pin_high = false;
    BUZZER_GPIO_Port->BSRR = ((uint32_t)BUZZER_Pin << 16U);
}

static void buzzer_pin_high(void)
{
    s_pin_high = true;
    BUZZER_GPIO_Port->BSRR = (uint32_t)BUZZER_Pin;
}

void Buzzer_TimerIRQ(void)
{
    if (s_playing && s_enabled && s_tone_active) {
        if (s_active_mode) {
            buzzer_pin_high();
        } else {
            s_pin_high = !s_pin_high;
            BUZZER_GPIO_Port->BSRR = s_pin_high
                ? (uint32_t)BUZZER_Pin
                : ((uint32_t)BUZZER_Pin << 16U);
        }
    } else {
        buzzer_pin_low();
    }
}

static void apply_freq(uint16_t freq_hz)
{
    if (s_htim == NULL) {
        return;
    }
    if (freq_hz == 0U || !s_enabled) {
        s_tone_active = false;
        HAL_TIM_Base_Stop_IT(s_htim);
        buzzer_pin_low();
        return;
    }
    if (s_active_mode) {
        HAL_TIM_Base_Stop_IT(s_htim);
        s_tone_active = true;
        buzzer_pin_high();
        return;
    }
    if (freq_hz < 30U) {
        freq_hz = 30U;
    } else if (freq_hz > 15000U) {
        freq_hz = 15000U;
    }
    /* Shift low notes up one octave into the louder piezo resonant band */
    if (freq_hz < 1100U) {
        freq_hz = (uint16_t)(freq_hz * 2U);
    }

    uint32_t tim_clk = get_tim3_clock_hz();
    /* Target 1 MHz timer counter tick (1 us resolution) */
    uint32_t psc = (tim_clk / 1000000U);
    if (psc > 0U) {
        psc -= 1U;
    }
    uint32_t tick_hz = tim_clk / (psc + 1U);
    uint32_t half_ticks = tick_hz / ((uint32_t)freq_hz * 2U);
    if (half_ticks < 10U) {
        half_ticks = 10U;
    } else if (half_ticks > 65535U) {
        half_ticks = 65535U;
    }

    HAL_TIM_Base_Stop_IT(s_htim);
    __HAL_TIM_SET_PRESCALER(s_htim, (uint16_t)psc);
    __HAL_TIM_SET_AUTORELOAD(s_htim, (uint16_t)(half_ticks - 1U));
    __HAL_TIM_SET_COUNTER(s_htim, 0U);
    HAL_TIM_GenerateEvent(s_htim, TIM_EVENTSOURCE_UPDATE);
    __HAL_TIM_CLEAR_FLAG(s_htim, TIM_FLAG_UPDATE);
    s_tone_active = true;
    HAL_TIM_Base_Start_IT(s_htim);
}

void Buzzer_Init(TIM_HandleTypeDef *htim, uint32_t channel)
{
    (void)channel;
    s_htim        = htim;
    s_playing     = false;
    s_tone_active = false;
    s_seq_len     = 0U;
    s_seq_idx     = 0U;

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitStruct.Pin   = BUZZER_Pin;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(BUZZER_GPIO_Port, &GPIO_InitStruct);
    buzzer_pin_low();

    if (s_htim != NULL) {
        HAL_TIM_Base_Stop_IT(s_htim);
    }
}

void Buzzer_PlayTone(uint16_t freq_hz, uint16_t duration_ms)
{
    BuzzerNote_t note = { freq_hz, duration_ms };
    Buzzer_PlaySequence(&note, 1U);
}

void Buzzer_PlaySequence(const BuzzerNote_t *notes, uint8_t count)
{
    if (notes == NULL || count == 0U || !s_enabled) {
        return;
    }
    if (count > BUZZER_QUEUE_LEN) {
        count = BUZZER_QUEUE_LEN;
    }
    for (uint8_t i = 0U; i < count; i++) {
        s_seq[i] = notes[i];
    }
    s_seq_len = count;
    s_seq_idx = 0U;
    s_playing = true;
    apply_freq(s_seq[0].freq_hz);
    s_note_end = HAL_GetTick() + s_seq[0].duration_ms;
}

void Buzzer_Stop(void)
{
    s_playing     = false;
    s_tone_active = false;
    s_seq_len     = 0U;
    s_seq_idx     = 0U;
    if (s_htim != NULL) {
        HAL_TIM_Base_Stop_IT(s_htim);
    }
    buzzer_pin_low();
}

void Buzzer_Update(void)
{
    uint32_t now = HAL_GetTick();
    if ((now - s_last_upd) < 2U) {
        return;
    }
    s_last_upd = now;

    if (!s_playing) {
        return;
    }

    if ((int32_t)(now - s_note_end) >= 0) {
        s_seq_idx++;
        if (s_seq_idx < s_seq_len) {
            apply_freq(s_seq[s_seq_idx].freq_hz);
            s_note_end = now + s_seq[s_seq_idx].duration_ms;
        } else {
            Buzzer_Stop();
        }
    }
}

void Buzzer_PlayClick(void)
{
    Buzzer_PlayTone(2400U, 35U);
}

void Buzzer_PlaySelect(void)
{
    static const BuzzerNote_t seq[] = { { 2000U, 45U }, { 2700U, 65U } };
    Buzzer_PlaySequence(seq, 2U);
}

void Buzzer_PlaySuccess(void)
{
    static const BuzzerNote_t seq[] = { { 1046U, 80U }, { 1318U, 80U }, { 1568U, 100U }, { 2093U, 160U } };
    Buzzer_PlaySequence(seq, 4U);
}

void Buzzer_PlayError(void)
{
    static const BuzzerNote_t seq[] = { { 600U, 120U }, { 0U, 35U }, { 400U, 180U } };
    Buzzer_PlaySequence(seq, 3U);
}

void Buzzer_PlayAlarm(void)
{
    static const BuzzerNote_t seq[] = {
        { 2400U, 110U }, { 0U, 45U }, { 2400U, 110U }, { 0U, 45U },
        { 2700U, 150U }, { 0U, 45U }, { 2700U, 150U }
    };
    Buzzer_PlaySequence(seq, 7U);
}

void Buzzer_PlayMelody(uint8_t melody_id)
{
    static const BuzzerNote_t m_startup[] = {
        { 1046U, 85U }, { 1318U, 85U }, { 1568U, 85U }, { 2093U, 180U }
    };
    static const BuzzerNote_t m_victory[] = {
        { 1046U, 90U }, { 1318U, 90U }, { 1568U, 90U }, { 2093U, 170U },
        { 1568U, 90U }, { 2093U, 240U }
    };
    static const BuzzerNote_t m_arcade[] = {
        { 880U, 75U }, { 1109U, 75U }, { 1318U, 75U }, { 1760U, 130U }
    };
    switch (melody_id) {
        case 0U: Buzzer_PlaySequence(m_startup, 4U); break;
        case 1U: Buzzer_PlaySuccess(); break;
        case 2U: Buzzer_PlayError(); break;
        case 3U: Buzzer_PlaySequence(m_victory, 6U); break;
        default: Buzzer_PlaySequence(m_arcade, 4U); break;
    }
}

void Buzzer_SetEnabled(bool enabled)
{
    s_enabled = enabled;
    if (!enabled) {
        Buzzer_Stop();
    }
}

bool Buzzer_IsEnabled(void) { return s_enabled; }
bool Buzzer_IsPlaying(void) { return s_playing; }

void Buzzer_SetActiveMode(bool active_dc)
{
    s_active_mode = active_dc;
    if (!s_playing) {
        buzzer_pin_low();
    }
}

bool Buzzer_IsActiveMode(void) { return s_active_mode; }
