/**
  ******************************************************************************
  * @file    keypad.c
  * @brief   4x3 Matrix Keypad Driver (Open-Drain Rows, Pull-Up Columns, Non-Blocking).
  ******************************************************************************
  */

#include "keypad.h"
#include "st7735.h"
#include "led.h"
#include "buzzer.h"
#include "buttons.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
} KeypadPin_t;

/*
 * ============================================================================
 * SINGLE-POINT WIRING CONFIGURATION
 * Reorder rows or columns here if your physical keypad connector is reversed
 * or uses different GPIO pins. No changes needed in scanning logic below.
 * ============================================================================
 */
static const KeypadPin_t KEYPAD_ROW_PINS[KEYPAD_ROWS] = {
    { KEY_R1_GPIO_Port, KEY_R1_Pin }, /* Row 0 -> PA10 */
    { KEY_R2_GPIO_Port, KEY_R2_Pin }, /* Row 1 -> PB15 */
    { KEY_R3_GPIO_Port, KEY_R3_Pin }, /* Row 2 -> PB14 */
    { KEY_R4_GPIO_Port, KEY_R4_Pin }  /* Row 3 -> PB13 */
};

static const KeypadPin_t KEYPAD_COL_PINS[KEYPAD_COLS] = {
    { KEY_C1_GPIO_Port, KEY_C1_Pin }, /* Col 0 -> PB3 */
    { KEY_C2_GPIO_Port, KEY_C2_Pin }, /* Col 1 -> PC4 */
    { KEY_C3_GPIO_Port, KEY_C3_Pin }  /* Col 2 -> PB5 */
};

static const char KEYPAD_MAP[KEYPAD_ROWS][KEYPAD_COLS] = {
    { '1', '2', '3' },
    { '4', '5', '6' },
    { '7', '8', '9' },
    { '*', '0', '#' }
};

/* Driver state */
typedef struct {
    uint8_t  raw_active_idx;    /* 0..15, or 0xFF if none/ambiguous */
    uint8_t  stable_idx;        /* Debounced active key index, or 0xFF */
    uint32_t debounce_ts;
    uint32_t press_ts;
    uint32_t repeat_ts;
    bool     long_sent;
    uint32_t last_scan_ts;
} KeypadState_t;

static KeypadState_t s_state;
static KeypadDiag_t  s_diag;
static KeypadEvent_t s_queue[KEYPAD_EVENT_QUEUE_SIZE];
static uint8_t       s_q_head = 0U;
static uint8_t       s_q_tail = 0U;
static uint16_t      s_rep_delay_ms = KEYPAD_REPEAT_DELAY_MS;
static uint16_t      s_rep_rate_ms  = KEYPAD_REPEAT_RATE_MS;

void Keypad_SetRepeatTiming(uint16_t delay_ms, uint16_t rate_ms)
{
    s_rep_delay_ms = (delay_ms < 120U) ? 120U : delay_ms;
    s_rep_rate_ms  = (rate_ms < 50U) ? 50U : rate_ms;
}

static void push_event(KeypadEventType_t type, char key, uint8_t row, uint8_t col, uint32_t dur)
{
    uint8_t next = (uint8_t)((s_q_head + 1U) % KEYPAD_EVENT_QUEUE_SIZE);
    if (next == s_q_tail) {
        s_q_tail = (uint8_t)((s_q_tail + 1U) % KEYPAD_EVENT_QUEUE_SIZE); /* Overwrite oldest */
    }
    s_queue[s_q_head].type        = type;
    s_queue[s_q_head].key         = key;
    s_queue[s_q_head].row         = row;
    s_queue[s_q_head].col         = col;
    s_queue[s_q_head].duration_ms = dur;
    s_q_head = next;
}

static inline void release_all_rows(void)
{
    for (uint8_t r = 0U; r < KEYPAD_ROWS; r++) {
        HAL_GPIO_WritePin(KEYPAD_ROW_PINS[r].port, KEYPAD_ROW_PINS[r].pin, GPIO_PIN_SET);
    }
}

static inline void settling_delay(void)
{
    /* ~10 us settling at 84 MHz to overcome carrier board trace/ribbon capacitance */
    for (volatile uint32_t i = 0U; i < 300U; i++) {
        __NOP();
    }
}

static uint16_t scan_matrix_raw(uint8_t *col_idle_mask)
{
    uint16_t mask = 0U;

    /* Sample resting columns while all rows are Hi-Z (released) */
    release_all_rows();
    settling_delay();
    uint8_t idle_c = 0U;
    for (uint8_t c = 0U; c < KEYPAD_COLS; c++) {
        if (HAL_GPIO_ReadPin(KEYPAD_COL_PINS[c].port, KEYPAD_COL_PINS[c].pin) == GPIO_PIN_SET) {
            idle_c |= (uint8_t)(1U << c);
        }
    }
    if (col_idle_mask != NULL) {
        *col_idle_mask = idle_c;
    }

    for (uint8_t r = 0U; r < KEYPAD_ROWS; r++) {
        HAL_GPIO_WritePin(KEYPAD_ROW_PINS[r].port, KEYPAD_ROW_PINS[r].pin, GPIO_PIN_RESET);
        settling_delay();

        for (uint8_t c = 0U; c < KEYPAD_COLS; c++) {
            if (HAL_GPIO_ReadPin(KEYPAD_COL_PINS[c].port, KEYPAD_COL_PINS[c].pin) == GPIO_PIN_RESET) {
                mask |= (uint16_t)(1U << (r * KEYPAD_COLS + c));
            }
        }

        HAL_GPIO_WritePin(KEYPAD_ROW_PINS[r].port, KEYPAD_ROW_PINS[r].pin, GPIO_PIN_SET);
        settling_delay();
    }

    return mask;
}

static uint8_t count_bits16(uint16_t v)
{
    uint8_t cnt = 0U;
    while (v != 0U) {
        cnt += (uint8_t)(v & 1U);
        v >>= 1U;
    }
    return cnt;
}

void Keypad_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* Rows: Open-Drain Output with internal Pull-Up, initialized HIGH (Hi-Z) */
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull  = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    for (uint8_t r = 0U; r < KEYPAD_ROWS; r++) {
        GPIO_InitStruct.Pin = KEYPAD_ROW_PINS[r].pin;
        HAL_GPIO_Init(KEYPAD_ROW_PINS[r].port, &GPIO_InitStruct);
        HAL_GPIO_WritePin(KEYPAD_ROW_PINS[r].port, KEYPAD_ROW_PINS[r].pin, GPIO_PIN_SET);
        settling_delay();
    }

    /* Columns: Input with Internal Pull-Up */
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    for (uint8_t c = 0U; c < KEYPAD_COLS; c++) {
        GPIO_InitStruct.Pin = KEYPAD_COL_PINS[c].pin;
        HAL_GPIO_Init(KEYPAD_COL_PINS[c].port, &GPIO_InitStruct);
    }

    memset(&s_state, 0, sizeof(s_state));
    s_state.raw_active_idx = 0xFFU;
    s_state.stable_idx     = 0xFFU;

    Keypad_ResetDiag();
    s_q_head = 0U;
    s_q_tail = 0U;
}

void Keypad_ResetDiag(void)
{
    memset(&s_diag, 0, sizeof(s_diag));
    s_diag.last_key = '-';
    s_diag.last_row = 0xFFU;
    s_diag.last_col = 0xFFU;
}

void Keypad_Update(void)
{
    uint32_t now = HAL_GetTick();
    if ((now - s_state.last_scan_ts) < 2U) {
        return; /* 2 ms scan interval */
    }
    s_state.last_scan_ts = now;

    uint8_t col_idle = 0U;
    uint16_t raw_mask = scan_matrix_raw(&col_idle);
    s_diag.raw_col_mask = col_idle;
    s_diag.raw_row_mask = 0x0FU; /* Resting Hi-Z */

    uint8_t pressed_cnt = count_bits16(raw_mask);
    s_diag.multi_key_detected = (pressed_cnt > 1U);

    uint8_t candidate = 0xFFU;
    if (pressed_cnt == 1U) {
        for (uint8_t i = 0U; i < KEYPAD_KEY_COUNT; i++) {
            if ((raw_mask & (1U << i)) != 0U) {
                candidate = i;
                break;
            }
        }
    } else if (pressed_cnt > 1U) {
        /* Safe handling of simultaneous keys: hold existing stable key if still down, else ignore */
        if (s_state.stable_idx != 0xFFU && (raw_mask & (1U << s_state.stable_idx)) != 0U) {
            candidate = s_state.stable_idx;
        } else {
            candidate = 0xFFU;
        }
    }

    if (candidate != s_state.raw_active_idx) {
        s_state.raw_active_idx = candidate;
        s_state.debounce_ts    = now;
    }

    if ((now - s_state.debounce_ts) >= KEYPAD_DEBOUNCE_MS) {
        if (s_state.raw_active_idx != s_state.stable_idx) {
            /* Release old key if any */
            if (s_state.stable_idx != 0xFFU) {
                uint8_t r = s_state.stable_idx / KEYPAD_COLS;
                uint8_t c = s_state.stable_idx % KEYPAD_COLS;
                uint32_t dur = now - s_state.press_ts;
                s_diag.currently_pressed = false;
                s_diag.last_duration_ms  = dur;
                push_event(KEYPAD_EVT_RELEASE, KEYPAD_MAP[r][c], r, c, dur);
            }

            s_state.stable_idx = s_state.raw_active_idx;

            /* Press new key if any */
            if (s_state.stable_idx != 0xFFU) {
                uint8_t r = s_state.stable_idx / KEYPAD_COLS;
                uint8_t c = s_state.stable_idx % KEYPAD_COLS;
                char ch = KEYPAD_MAP[r][c];
                s_state.press_ts  = now;
                s_state.repeat_ts = now + s_rep_delay_ms;
                s_state.long_sent = false;

                s_diag.last_key          = ch;
                s_diag.last_row          = r;
                s_diag.last_col          = c;
                s_diag.press_count++;
                s_diag.last_duration_ms  = 0U;
                s_diag.currently_pressed = true;
                if ((s_diag.tested_keys_mask & (1U << s_state.stable_idx)) == 0U) {
                    s_diag.tested_keys_mask |= (uint16_t)(1U << s_state.stable_idx);
                    s_diag.tested_keys_total = count_bits16(s_diag.tested_keys_mask);
                }

                push_event(KEYPAD_EVT_PRESS, ch, r, c, 0U);
            }
        } else if (s_state.stable_idx != 0xFFU) {
            uint8_t r = s_state.stable_idx / KEYPAD_COLS;
            uint8_t c = s_state.stable_idx % KEYPAD_COLS;
            char ch = KEYPAD_MAP[r][c];
            uint32_t dur = now - s_state.press_ts;
            s_diag.last_duration_ms = dur;

            if (!s_state.long_sent && dur >= KEYPAD_LONG_PRESS_MS) {
                s_state.long_sent = true;
                push_event(KEYPAD_EVT_LONG_PRESS, ch, r, c, dur);
            }
            if ((ch == '2' || ch == '4' || ch == '6' || ch == '8') &&
                (int32_t)(now - s_state.repeat_ts) >= 0) {
                s_state.repeat_ts = now + s_rep_rate_ms;
                push_event(KEYPAD_EVT_REPEAT, ch, r, c, dur);
            }
        }
    }
}

bool Keypad_GetEvent(KeypadEvent_t *evt)
{
    if (evt == NULL || s_q_head == s_q_tail) {
        return false;
    }
    *evt = s_queue[s_q_tail];
    s_q_tail = (uint8_t)((s_q_tail + 1U) % KEYPAD_EVENT_QUEUE_SIZE);
    return true;
}

char Keypad_GetKey(void)
{
    KeypadEvent_t evt;
    while (Keypad_GetEvent(&evt)) {
        if (evt.type == KEYPAD_EVT_PRESS) {
            return evt.key;
        }
    }
    return '\0';
}

bool Keypad_IsPressed(char key)
{
    if (s_state.stable_idx == 0xFFU) {
        return false;
    }
    uint8_t r = s_state.stable_idx / KEYPAD_COLS;
    uint8_t c = s_state.stable_idx % KEYPAD_COLS;
    return (KEYPAD_MAP[r][c] == key);
}

void Keypad_GetDiag(KeypadDiag_t *diag)
{
    if (diag != NULL) {
        *diag = s_diag;
    }
}

/* Standalone interactive keyboard diagnostic screen (exits on BACK button B4) */
void Keypad_Test(void)
{
    typedef struct {
        GPIO_TypeDef *port;
        uint16_t      pin;
        const char   *name;
    } ProbePin_t;

    static const ProbePin_t probes[] = {
        { GPIOB, GPIO_PIN_14, "PB14(REV)" },
        { GPIOA, GPIO_PIN_6,  "PA6"  },
        { GPIOA, GPIO_PIN_8,  "PA8"  },
        { GPIOA, GPIO_PIN_11, "PA11" },
        { GPIOA, GPIO_PIN_12, "PA12" },
        { GPIOB, GPIO_PIN_2,  "PB2"  },
        { GPIOB, GPIO_PIN_4,  "PB4"  },
        { GPIOB, GPIO_PIN_7,  "PB7"  },
        { GPIOC, GPIO_PIN_9,  "PC9"  },
        { GPIOC, GPIO_PIN_13, "PC13" }
    };
    enum { PROBE_CNT = (int)(sizeof(probes) / sizeof(probes[0])) };

    char line[32];
    uint32_t last_draw = 0U;
    uint32_t last_uart = 0U;
    uint16_t probe_idle_mask = 0U;
    const char *detected_alt = "NONE";

    GPIO_InitTypeDef gis = {0};
    gis.Mode = GPIO_MODE_INPUT;
    gis.Pull = GPIO_PULLUP;
    for (int i = 1; i < PROBE_CNT; i++) {
        gis.Pin = probes[i].pin;
        HAL_GPIO_Init(probes[i].port, &gis);
    }
    settling_delay();
    for (int i = 0; i < PROBE_CNT; i++) {
        if (HAL_GPIO_ReadPin(probes[i].port, probes[i].pin) == GPIO_PIN_SET) {
            probe_idle_mask |= (uint16_t)(1U << i);
        }
    }

    Keypad_ResetDiag();
    ST7735_FillScreen(COLOR_DARK_NAVY);
    ST7735_FillRect(0, 0, 160, 16, COLOR_NAVY);
    ST7735_DrawString(6, 4, "KEYBOARD TEST", COLOR_CYAN, COLOR_NAVY, 1U);
    ST7735_DrawString(104, 4, "B4=EXIT", COLOR_YELLOW, COLOR_NAVY, 1U);

    UART_Log("\r\n=== KEYBOARD TEST MODE STARTED (115200 baud) ===\r\n");

    for (;;) {
        Keypad_Update();
        Buttons_Update();
        Buzzer_Update();
        LED_Update();

        /* Reverse-scan R3/probe check when no standard key is active */
        if (!s_diag.currently_pressed) {
            release_all_rows();
            gis.Mode = GPIO_MODE_INPUT;
            gis.Pull = GPIO_PULLUP;
            gis.Pin  = KEY_R3_Pin;
            HAL_GPIO_Init(KEY_R3_GPIO_Port, &gis);

            gis.Mode = GPIO_MODE_OUTPUT_OD;
            gis.Pull = GPIO_PULLUP;
            for (uint8_t c = 0U; c < KEYPAD_COLS; c++) {
                gis.Pin = KEYPAD_COL_PINS[c].pin;
                HAL_GPIO_Init(KEYPAD_COL_PINS[c].port, &gis);
                HAL_GPIO_WritePin(KEYPAD_COL_PINS[c].port, KEYPAD_COL_PINS[c].pin, GPIO_PIN_RESET);
            }
            settling_delay();

            const char *hit = NULL;
            for (int i = 0; i < PROBE_CNT; i++) {
                if (((probe_idle_mask & (uint16_t)(1U << i)) != 0U) &&
                    (HAL_GPIO_ReadPin(probes[i].port, probes[i].pin) == GPIO_PIN_RESET)) {
                    hit = probes[i].name;
                    break;
                }
            }
            if (hit != NULL) {
                detected_alt = hit;
            }

            /* Restore Cols to Input Pull-Up and R3 to OD Row */
            gis.Mode = GPIO_MODE_INPUT;
            gis.Pull = GPIO_PULLUP;
            for (uint8_t c = 0U; c < KEYPAD_COLS; c++) {
                gis.Pin = KEYPAD_COL_PINS[c].pin;
                HAL_GPIO_Init(KEYPAD_COL_PINS[c].port, &gis);
            }
            gis.Mode  = GPIO_MODE_OUTPUT_OD;
            gis.Pull  = GPIO_PULLUP;
            gis.Speed = GPIO_SPEED_FREQ_HIGH;
            gis.Pin   = KEY_R3_Pin;
            HAL_GPIO_Init(KEY_R3_GPIO_Port, &gis);
            HAL_GPIO_WritePin(KEY_R3_GPIO_Port, KEY_R3_Pin, GPIO_PIN_SET);
        }

        KeypadEvent_t ke;
        while (Keypad_GetEvent(&ke)) {
            if (ke.type == KEYPAD_EVT_PRESS) {
                Buzzer_PlayClick();
                LED_Pulse(LED_ID_YELLOW, 80U);
                UART_Log("[KEY PRESS] key=%c row=%u col=%u cnt=%lu\r\n",
                         ke.key, ke.row, ke.col, (unsigned long)s_diag.press_count);
            } else if (ke.type == KEYPAD_EVT_LONG_PRESS) {
                UART_Log("[KEY LONG ] key=%c dur=%lums\r\n", ke.key, (unsigned long)ke.duration_ms);
            } else if (ke.type == KEYPAD_EVT_RELEASE) {
                UART_Log("[KEY REL  ] key=%c dur=%lums\r\n", ke.key, (unsigned long)ke.duration_ms);
            }
        }

        ButtonEvent_t be;
        while (Buttons_GetEvent(&be)) {
            if (be.id == BTN_ID_BACK && be.type == BTN_EVT_PRESS) {
                Buzzer_PlayClick();
                UART_Log("=== KEYBOARD TEST EXITED ===\r\n");
                return;
            }
        }

        uint32_t now = HAL_GetTick();
        if ((now - last_draw) >= 60U) {
            last_draw = now;

            snprintf(line, sizeof(line), "Last Key : %c    ", s_diag.last_key);
            ST7735_DrawString(4, 20, line, COLOR_WHITE, COLOR_DARK_NAVY, 1U);

            if (s_diag.last_row < 4U) {
                snprintf(line, sizeof(line), "Row:%u Col:%u    ", s_diag.last_row, s_diag.last_col);
            } else {
                snprintf(line, sizeof(line), "Row:- Col:-    ");
            }
            ST7735_DrawString(4, 30, line, COLOR_LIGHT_GRAY, COLOR_DARK_NAVY, 1U);

            snprintf(line, sizeof(line), "C:%X R3Probe:%-8s", s_diag.raw_col_mask, detected_alt);
            ST7735_DrawString(4, 40, line, COLOR_CYAN, COLOR_DARK_NAVY, 1U);

            snprintf(line, sizeof(line), "Count:%-4lu Dur:%-4lums",
                     (unsigned long)s_diag.press_count, (unsigned long)s_diag.last_duration_ms);
            ST7735_DrawString(4, 50, line, COLOR_WHITE, COLOR_DARK_NAVY, 1U);

            snprintf(line, sizeof(line), "State:%s        ",
                     s_diag.currently_pressed ? "PRESSED " : "RELEASED");
            ST7735_DrawString(4, 60, line,
                              s_diag.currently_pressed ? COLOR_GREEN : COLOR_ORANGE,
                              COLOR_DARK_NAVY, 1U);

            snprintf(line, sizeof(line), "Detected : %2u/%u ", s_diag.tested_keys_total, KEYPAD_KEY_COUNT);
            ST7735_DrawString(4, 70, line, COLOR_YELLOW, COLOR_DARK_NAVY, 1U);

            /* 4x3 visual key coverage matrix */
            for (uint8_t r = 0U; r < KEYPAD_ROWS; r++) {
                for (uint8_t c = 0U; c < KEYPAD_COLS; c++) {
                    uint8_t idx = (uint8_t)(r * KEYPAD_COLS + c);
                    bool tested = ((s_diag.tested_keys_mask & (1U << idx)) != 0U);
                    bool down   = (s_diag.currently_pressed && s_state.stable_idx == idx);
                    uint16_t bg = down ? COLOR_CYAN : (tested ? COLOR_GREEN : COLOR_PANEL);
                    uint16_t fg = (down || tested) ? COLOR_BLACK : COLOR_WHITE;
                    int16_t bx = (int16_t)(28 + c * 36);
                    int16_t by = (int16_t)(82 + r * 11);
                    ST7735_FillRect(bx, by, 30, 10, bg);
                    ST7735_DrawChar(bx + 12, by + 1, KEYPAD_MAP[r][c], fg, bg, 1U);
                }
            }
        }

        if ((now - last_uart) >= 1000U) {
            last_uart = now;
            UART_Log("[DIAG] RawCols=0x%X Last=%c Count=%lu Detected=%u/%u Alt=%s\r\n",
                     s_diag.raw_col_mask, s_diag.last_key,
                     (unsigned long)s_diag.press_count, s_diag.tested_keys_total, KEYPAD_KEY_COUNT, detected_alt);
        }
    }
}
