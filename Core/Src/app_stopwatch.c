/**
  ******************************************************************************
  * @file    app_stopwatch.c
  * @brief   Precision Millisecond Stopwatch with 4-Slot Lap History.
  ******************************************************************************
  */

#include "app_stopwatch.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include <stdio.h>

#define MAX_LAPS 4U

static bool     s_running;
static uint32_t s_elapsed_ms;
static uint32_t s_start_tick;
static uint32_t s_laps[MAX_LAPS];
static uint8_t  s_lap_count;
static uint32_t s_last_draw;
static bool     s_full_redraw;

static uint32_t current_total_ms(void)
{
    return s_elapsed_ms + (s_running ? (HAL_GetTick() - s_start_tick) : 0U);
}

void AppStopwatch_Init(void)
{
    s_running    = false;
    s_elapsed_ms = 0U;
    s_lap_count  = 0U;
}

void AppStopwatch_Enter(void)
{
    s_last_draw   = 0U;
    s_full_redraw = true;
}

void AppStopwatch_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }

    switch (evt->type) {
        case INPUT_SELECT:
            if (!s_running) {
                s_running    = true;
                s_start_tick = HAL_GetTick();
            } else {
                s_elapsed_ms += (HAL_GetTick() - s_start_tick);
                s_running     = false;
            }
            Buzzer_PlayClick();
            s_last_draw = 0U;
            break;

        case INPUT_RIGHT:
        case INPUT_UP: /* Record Lap */
            if (s_running || current_total_ms() > 0U) {
                uint32_t t = current_total_ms();
                if (s_lap_count < MAX_LAPS) {
                    s_laps[s_lap_count++] = t;
                } else {
                    for (uint8_t i = 0U; i < MAX_LAPS - 1U; i++) { s_laps[i] = s_laps[i + 1U]; }
                    s_laps[MAX_LAPS - 1U] = t;
                }
                Buzzer_PlaySelect();
                s_last_draw = 0U;
            }
            break;

        case INPUT_DOWN:
        case INPUT_ACTION: /* Reset */
            s_running    = false;
            s_elapsed_ms = 0U;
            s_lap_count  = 0U;
            Buzzer_PlayClick();
            s_last_draw = 0U;
            break;

        case INPUT_BACK:
            AppManager_ReturnHome();
            break;

        default:
            break;
    }
}

void AppStopwatch_Update(void) {}

void AppStopwatch_Render(void)
{
    uint32_t now = HAL_GetTick();
    if (!s_full_redraw && (now - s_last_draw) < 40U) { return; }
    s_last_draw = now;

    const ThemePalette_t *th = Settings_GetTheme();
    if (s_full_redraw) {
        ST7735_FillScreen(th->bg);
        GFX_DrawAppTitleBar("STOPWATCH");
        GFX_DrawPanel(6, 17, 148, 36, COLOR_BLACK, th->accent);
        GFX_DrawPanel(6, 57, 148, 54, th->panel, th->border);
        GFX_DrawFooterBar("5:RUN 6:LAP", "8:RST B:HOME");
        s_full_redraw = false;
    }

    uint32_t ms   = current_total_ms();
    uint32_t mins = (ms / 60000U) % 100U;
    uint32_t secs = (ms / 1000U) % 60U;
    uint32_t cs   = (ms / 10U) % 100U;

    char buf[26];
    snprintf(buf, sizeof(buf), "%02lu:%02lu.%02lu", (unsigned long)mins, (unsigned long)secs, (unsigned long)cs);
    ST7735_DrawString(24, 27, buf, s_running ? COLOR_GREEN : COLOR_YELLOW, COLOR_BLACK, 2U);

    ST7735_DrawString(12, 60, "LAP HISTORY:", th->accent, th->panel, 1U);
    for (uint8_t i = 0U; i < MAX_LAPS; i++) {
        if (i < s_lap_count) {
            uint32_t lt = s_laps[i];
            snprintf(buf, sizeof(buf), "L%u: %02lu:%02lu.%02lu     ",
                     i + 1U, (unsigned long)((lt / 60000U) % 100U),
                     (unsigned long)((lt / 1000U) % 60U), (unsigned long)((lt / 10U) % 100U));
        } else {
            snprintf(buf, sizeof(buf), "L%u: --:--.--     ", i + 1U);
        }
        ST7735_DrawString(12, (int16_t)(72 + i * 9), buf, th->text, th->panel, 1U);
    }
}

void AppStopwatch_Exit(void) {}
