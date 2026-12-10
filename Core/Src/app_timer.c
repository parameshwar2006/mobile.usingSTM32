/**
  ******************************************************************************
  * @file    app_timer.c
  * @brief   Countdown Timer (HH:MM:SS, Progress Bar, Background Tick, Alarm).
  ******************************************************************************
  */

#include "app_timer.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include <stdio.h>

static uint8_t  s_set_h = 0U, s_set_m = 0U, s_set_s = 30U;
static int32_t  s_rem_ms = 30000;
static int32_t  s_total_ms = 30000;
static bool     s_running = false;
static bool     s_alarm   = false;
static uint8_t  s_field   = 2U; /* 0=HH, 1=MM, 2=SS */
static uint32_t s_last_tick = 0U;
static uint32_t s_last_draw = 0U;
static bool     s_full_redraw = true;

static void reload_timer(void)
{
    s_total_ms = ((int32_t)s_set_h * 3600 + (int32_t)s_set_m * 60 + (int32_t)s_set_s) * 1000;
    if (s_total_ms < 1000) { s_set_s = 1U; s_total_ms = 1000; }
    s_rem_ms = s_total_ms;
}

void AppTimer_Init(void)
{
    reload_timer();
    s_last_tick = HAL_GetTick();
}

void AppTimer_Enter(void)
{
    s_last_draw   = 0U;
    s_full_redraw = true;
}

void AppTimer_BackgroundTick(void)
{
    uint32_t now = HAL_GetTick();
    if (s_running) {
        uint32_t dt = now - s_last_tick;
        s_last_tick = now;
        s_rem_ms -= (int32_t)dt;
        if (s_rem_ms <= 0) {
            s_rem_ms  = 0;
            s_running = false;
            s_alarm   = true;
            Buzzer_PlayAlarm();
            LED_StartBlink(LED_ID_RED, 250U);
        }
    } else {
        s_last_tick = now;
    }
}

void AppTimer_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }

    if (s_alarm) {
        s_alarm = false;
        Buzzer_Stop();
        LED_RestoreDefault(true);
        reload_timer();
        s_last_draw = 0U;
        return;
    }

    switch (evt->type) {
        case INPUT_SELECT:
            if (!s_running && s_rem_ms <= 0) { reload_timer(); }
            s_running   = !s_running;
            s_last_tick = HAL_GetTick();
            Buzzer_PlayClick();
            break;

        case INPUT_LEFT:
            if (!s_running) {
                s_field = (s_field == 0U) ? 2U : (uint8_t)(s_field - 1U);
                Buzzer_PlayClick();
            }
            break;

        case INPUT_RIGHT:
            if (!s_running) {
                s_field = (uint8_t)((s_field + 1U) % 3U);
                Buzzer_PlayClick();
            }
            break;

        case INPUT_UP:
            if (!s_running) {
                if (s_field == 0U)      { s_set_h = (uint8_t)((s_set_h + 1U) % 24U); }
                else if (s_field == 1U) { s_set_m = (uint8_t)((s_set_m + 1U) % 60U); }
                else                    { s_set_s = (uint8_t)((s_set_s + 5U) % 60U); }
                reload_timer();
                Buzzer_PlayClick();
            }
            break;

        case INPUT_DOWN:
            if (!s_running) {
                if (s_field == 0U)      { s_set_h = (s_set_h == 0U) ? 23U : (uint8_t)(s_set_h - 1U); }
                else if (s_field == 1U) { s_set_m = (s_set_m == 0U) ? 59U : (uint8_t)(s_set_m - 1U); }
                else                    { s_set_s = (s_set_s < 5U) ? 55U : (uint8_t)(s_set_s - 5U); }
                reload_timer();
                Buzzer_PlayClick();
            }
            break;

        case INPUT_ACTION:
            s_running = false;
            reload_timer();
            Buzzer_PlaySelect();
            break;

        case INPUT_BACK:
            AppManager_ReturnHome();
            break;

        default:
            break;
    }
    s_last_draw = 0U;
}

void AppTimer_Update(void) {}

void AppTimer_Render(void)
{
    uint32_t now = HAL_GetTick();
    if (!s_full_redraw && (now - s_last_draw) < 100U) { return; }
    s_last_draw = now;

    const ThemePalette_t *th = Settings_GetTheme();
    if (s_full_redraw) {
        ST7735_FillScreen(th->bg);
        GFX_DrawAppTitleBar("COUNTDOWN TIMER");
        GFX_DrawPanel(6, 18, 148, 92, COLOR_BLACK, th->accent);
        GFX_DrawFooterBar("5:GO 4/6:FLD", "2/8:ADJ D:RST");
        s_full_redraw = false;
    }

    uint32_t rem_s = (uint32_t)((s_rem_ms + 999) / 1000);
    uint32_t hh = rem_s / 3600U;
    uint32_t mm = (rem_s / 60U) % 60U;
    uint32_t ss = rem_s % 60U;

    char buf[28];
    snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", (unsigned long)hh, (unsigned long)mm, (unsigned long)ss);
    ST7735_DrawString(24, 30, buf, s_alarm ? COLOR_RED : (s_running ? COLOR_GREEN : COLOR_ORANGE), COLOR_BLACK, 2U);

    uint8_t pct = (s_total_ms > 0) ? (uint8_t)(((int64_t)s_rem_ms * 100) / s_total_ms) : 0U;
    GFX_DrawProgressBar(16, 58, 128, 12, pct, s_alarm ? COLOR_RED : th->accent, COLOR_DARK_GRAY);

    if (s_alarm) {
        ST7735_DrawString(24, 80, "TIME UP! PRESS ANY", COLOR_RED, COLOR_BLACK, 1U);
    } else if (s_running) {
        ST7735_DrawString(24, 80, "RUNNING (5:PAUSE) ", COLOR_GREEN, COLOR_BLACK, 1U);
    } else {
        static const char * const fn[3] = { "SET HOURS   (2/8)", "SET MINUTES (2/8)", "SET SECONDS (2/8)" };
        ST7735_DrawString(24, 80, fn[s_field], COLOR_YELLOW, COLOR_BLACK, 1U);
    }
}

void AppTimer_Exit(void)
{
    if (s_alarm) {
        s_alarm = false;
        Buzzer_Stop();
    }
    LED_RestoreDefault(false);
}
