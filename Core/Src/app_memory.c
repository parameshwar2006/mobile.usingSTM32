/**
  ******************************************************************************
  * @file    app_memory.c
  * @brief   4-Colour Pattern Memory Challenge (TFT + LEDs + Buzzer + Keypad/Touch).
  ******************************************************************************
  */

#include "app_memory.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include <stdio.h>

#define MEM_MAX_SEQ 32U

typedef enum {
    MSTATE_SHOW = 0,
    MSTATE_PAUSE_GAP,
    MSTATE_INPUT,
    MSTATE_GAME_OVER
} MemState_t;

static const uint16_t s_pad_colors[4] = { COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_YELLOW };
static const uint16_t s_pad_tones[4]  = { 330U, 440U, 554U, 659U };
static const char    *s_pad_hints[4]  = { "1/U", "2/L", "3/R", "4/D" };

static uint8_t    s_seq[MEM_MAX_SEQ];
static uint8_t    s_seq_len;
static uint8_t    s_play_idx;
static uint8_t    s_in_idx;
static int8_t     s_lit_pad;
static MemState_t s_mstate;
static uint32_t   s_step_ts;
static uint32_t   s_rng;
static bool       s_dirty;
static bool       s_full_redraw;

static uint32_t next_rng(void)
{
    s_rng = s_rng * 1664525UL + 1013904223UL;
    return s_rng;
}

static void light_pad(int8_t pad, uint16_t dur_ms)
{
    s_lit_pad = pad;
    s_dirty   = true;
    LED_AllOff();
    if (pad >= 0 && pad < 4) {
        LED_Set((LedId_t)pad, true);
        Buzzer_PlayTone(s_pad_tones[pad], dur_ms);
    }
}

static void append_step(void)
{
    if (s_seq_len < MEM_MAX_SEQ) {
        s_seq[s_seq_len++] = (uint8_t)(next_rng() % 4U);
    }
    s_play_idx = 0U;
    s_in_idx   = 0U;
    s_mstate   = MSTATE_SHOW;
    s_step_ts  = HAL_GetTick();
    light_pad((int8_t)s_seq[0], 260U);
}

void AppMemory_Init(void) {}

void AppMemory_Enter(void)
{
    s_rng         = HAL_GetTick() ^ 0xCAFEBABEUL;
    s_seq_len     = 0U;
    s_lit_pad     = -1;
    s_full_redraw = true;
    s_dirty       = true;
    append_step();
}

static void submit_pad(uint8_t pad)
{
    if (s_mstate != MSTATE_INPUT) { return; }
    light_pad((int8_t)pad, 180U);

    if (pad == s_seq[s_in_idx]) {
        s_in_idx++;
        if (s_in_idx >= s_seq_len) {
            uint16_t score = s_seq_len;
            if (score > g_settings.memory_high_score) {
                g_settings.memory_high_score = score;
            }
            Buzzer_PlaySuccess();
            s_mstate  = MSTATE_PAUSE_GAP;
            s_step_ts = HAL_GetTick() + 450U;
        }
    } else {
        s_mstate = MSTATE_GAME_OVER;
        Buzzer_PlayError();
        LED_AllOff();
        LED_Set(LED_ID_RED, true);
        s_dirty = true;
    }
}

void AppMemory_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }
    if (evt->type == INPUT_BACK) {
        AppManager_ReturnHome();
        return;
    }
    if (s_mstate == MSTATE_GAME_OVER) {
        if (evt->type == INPUT_SELECT) {
            Buzzer_PlaySelect();
            AppMemory_Enter();
        }
        return;
    }

    if (evt->raw_key == '1' || evt->type == INPUT_UP)    { submit_pad(0U); }
    else if (evt->raw_key == '2' || evt->type == INPUT_LEFT)  { submit_pad(1U); }
    else if (evt->raw_key == '3' || evt->type == INPUT_RIGHT) { submit_pad(2U); }
    else if (evt->raw_key == '4' || evt->type == INPUT_DOWN)  { submit_pad(3U); }
}

void AppMemory_Update(void)
{
    uint32_t now = HAL_GetTick();
    if (s_mstate == MSTATE_SHOW) {
        uint32_t on_ms  = (g_settings.difficulty == 2U) ? 200U : 300U;
        uint32_t gap_ms = (g_settings.difficulty == 2U) ? 110U : 160U;
        if (s_lit_pad >= 0 && (now - s_step_ts) >= on_ms) {
            light_pad(-1, 0U);
            s_step_ts = now;
        } else if (s_lit_pad < 0 && (now - s_step_ts) >= gap_ms) {
            s_play_idx++;
            if (s_play_idx < s_seq_len) {
                s_step_ts = now;
                light_pad((int8_t)s_seq[s_play_idx], (uint16_t)(on_ms - 30U));
            } else {
                s_mstate = MSTATE_INPUT;
                s_dirty  = true;
            }
        }
    } else if (s_mstate == MSTATE_PAUSE_GAP) {
        if ((int32_t)(now - s_step_ts) >= 0) {
            append_step();
        }
    }
}

void AppMemory_Render(void)
{
    if (!s_dirty && !s_full_redraw) { return; }
    const ThemePalette_t *th = Settings_GetTheme();

    if (s_full_redraw) {
        ST7735_FillScreen(th->bg);
        GFX_DrawAppTitleBar("MEMORY CHALLENGE");
        GFX_DrawFooterBar("1/2/3/4 or ARROWS", "B:HOME");
        s_full_redraw = false;
    }

    char buf[36];
    snprintf(buf, sizeof(buf), "LV:%-2u HI:%-2u %s",
             (unsigned)s_seq_len, (unsigned)g_settings.memory_high_score,
             (s_mstate == MSTATE_SHOW) ? "WATCH    " : ((s_mstate == MSTATE_INPUT) ? "YOUR TURN" : "GAME OVER"));
    ST7735_DrawString(8, 17, buf, th->accent, th->bg, 1U);

    for (uint8_t i = 0U; i < 4U; i++) {
        int16_t bx = (int16_t)(18 + (i % 2U) * 66);
        int16_t by = (int16_t)(30 + (i / 2U) * 42);
        bool lit = (s_lit_pad == (int8_t)i);
        uint16_t fill = lit ? COLOR_WHITE : s_pad_colors[i];
        GFX_DrawRoundedTile(bx, by, 58, 36, fill, lit ? th->accent : COLOR_BLACK, th->bg);
        ST7735_DrawString(bx + 18, by + 14, s_pad_hints[i], COLOR_BLACK, fill, 1U);
    }

    if (s_mstate == MSTATE_GAME_OVER) {
        GFX_DrawPanel(24, 42, 112, 46, COLOR_NAVY, COLOR_RED);
        ST7735_DrawString(42, 49, "WRONG SEQ!", COLOR_RED, COLOR_NAVY, 1U);
        ST7735_DrawString(32, 68, "5:RETRY  B:HOME", COLOR_CYAN, COLOR_NAVY, 1U);
    }

    s_dirty = false;
}

void AppMemory_Exit(void)
{
    Buzzer_Stop();
    LED_RestoreDefault(false);
}
