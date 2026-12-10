/**
  ******************************************************************************
  * @file    touch.c
  * @brief   TTP223 Capacitive Touch Driver for PC8 (Carrier Board Touch Sensor).
  ******************************************************************************
  */

#include "touch.h"
#include <string.h>

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    bool          raw_state;
    bool          stable_state;
    bool          long_sent;
    uint32_t      debounce_ts;
    uint32_t      press_ts;
} TouchChannel_t;

static TouchChannel_t s_ch[TOUCH_SENSOR_COUNT];
static bool           s_active_high = true; /* Standard TTP223 default */
static uint32_t       s_debounce_ms = TOUCH_DEBOUNCE_MS;
static uint32_t       s_long_ms     = TOUCH_LONG_PRESS_MS;
static uint32_t       s_last_scan   = 0U;

static TouchEvent_t   s_q[TOUCH_QUEUE_SIZE];
static uint8_t        s_q_head = 0U;
static uint8_t        s_q_tail = 0U;

static void push_evt(TouchId_t id, TouchEventType_t type, uint32_t dur)
{
    uint8_t next = (uint8_t)((s_q_head + 1U) % TOUCH_QUEUE_SIZE);
    if (next == s_q_tail) {
        s_q_tail = (uint8_t)((s_q_tail + 1U) % TOUCH_QUEUE_SIZE);
    }
    s_q[s_q_head].id          = id;
    s_q[s_q_head].type        = type;
    s_q[s_q_head].duration_ms = dur;
    s_q_head = next;
}

void Touch_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitStruct.Pin  = TOUCH_1_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(TOUCH_1_GPIO_Port, &GPIO_InitStruct);

    memset(s_ch, 0, sizeof(s_ch));
    s_ch[0].port = TOUCH_1_GPIO_Port;
    s_ch[0].pin  = TOUCH_1_Pin;
    s_q_head = 0U;
    s_q_tail = 0U;
}

void Touch_SetActiveHigh(bool active_high) { s_active_high = active_high; }
bool Touch_GetActiveHigh(void)             { return s_active_high; }

void Touch_SetThresholds(uint32_t debounce_ms, uint32_t long_ms)
{
    s_debounce_ms = debounce_ms;
    s_long_ms     = long_ms;
}

void Touch_Update(void)
{
    uint32_t now = HAL_GetTick();
    if ((now - s_last_scan) < 5U) {
        return;
    }
    s_last_scan = now;

    for (uint8_t i = 0U; i < TOUCH_SENSOR_COUNT; i++) {
        GPIO_PinState pin_val = HAL_GPIO_ReadPin(s_ch[i].port, s_ch[i].pin);
        bool touched = s_active_high ? (pin_val == GPIO_PIN_SET) : (pin_val == GPIO_PIN_RESET);

        if (touched != s_ch[i].raw_state) {
            s_ch[i].raw_state   = touched;
            s_ch[i].debounce_ts = now;
        }

        if ((now - s_ch[i].debounce_ts) >= s_debounce_ms) {
            if (s_ch[i].raw_state != s_ch[i].stable_state) {
                s_ch[i].stable_state = s_ch[i].raw_state;
                if (s_ch[i].stable_state) {
                    s_ch[i].press_ts  = now;
                    s_ch[i].long_sent = false;
                } else {
                    uint32_t dur = now - s_ch[i].press_ts;
                    if (!s_ch[i].long_sent) {
                        push_evt((TouchId_t)i, TOUCH_EVT_SHORT_PRESS, dur);
                    }
                    push_evt((TouchId_t)i, TOUCH_EVT_RELEASE, dur);
                }
            } else if (s_ch[i].stable_state && !s_ch[i].long_sent) {
                uint32_t dur = now - s_ch[i].press_ts;
                if (dur >= s_long_ms) {
                    s_ch[i].long_sent = true;
                    push_evt((TouchId_t)i, TOUCH_EVT_LONG_PRESS, dur);
                }
            }
        }
    }
}

bool Touch_GetEvent(TouchEvent_t *evt)
{
    if (evt == NULL || s_q_head == s_q_tail) {
        return false;
    }
    *evt = s_q[s_q_tail];
    s_q_tail = (uint8_t)((s_q_tail + 1U) % TOUCH_QUEUE_SIZE);
    return true;
}

bool Touch_IsTouched(TouchId_t id)
{
    if ((uint8_t)id >= TOUCH_SENSOR_COUNT) {
        return false;
    }
    return s_ch[(uint8_t)id].stable_state;
}
