/**
  ******************************************************************************
  * @file    app_clock.c
  * @brief   Digital Clock (12h/24h, Manual Time Set, LSI RTC, Alarm).
  ******************************************************************************
  */

#include "app_clock.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include "main.h"
#include <stdio.h>

static uint8_t  s_h = 0U, s_m = 0U, s_s = 0U;
static bool     s_is_12h       = false;
static uint8_t  s_alarm_h      = 7U;
static uint8_t  s_alarm_m      = 0U;
static bool     s_alarm_en     = false;
static bool     s_alarm_ring   = false;
static uint8_t  s_alarm_last_m = 0xFFU;

/* 0=view, 1=clk H, 2=clk M, 3=clk S, 4=alm H, 5=alm M, 6=alm EN */
static uint8_t  s_edit_field   = 0U;
static uint32_t s_last_sec_ms  = 0U;
static uint32_t s_last_draw    = 0U;
static bool     s_rtc_ok       = false;
static bool     s_full_redraw  = true;

static void sync_from_rtc(void)
{
    RTC_TimeTypeDef t = {0};
    RTC_DateTypeDef d = {0};
    if (HAL_RTC_GetTime(&hrtc, &t, RTC_FORMAT_BIN) == HAL_OK &&
        HAL_RTC_GetDate(&hrtc, &d, RTC_FORMAT_BIN) == HAL_OK) {
        s_h = t.Hours;
        s_m = t.Minutes;
        s_s = t.Seconds;
        s_rtc_ok = true;
    }
}

static void write_to_rtc(uint8_t h, uint8_t m, uint8_t s)
{
    RTC_TimeTypeDef t = {0};
    t.Hours   = h;
    t.Minutes = m;
    t.Seconds = s;
    t.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    t.StoreOperation = RTC_STOREOPERATION_RESET;
    if (HAL_RTC_SetTime(&hrtc, &t, RTC_FORMAT_BIN) == HAL_OK) {
        s_rtc_ok = true;
    }
}

void AppClock_Init(void)
{
    s_last_sec_ms = HAL_GetTick();
    sync_from_rtc();
}

void AppClock_Enter(void)
{
    s_edit_field  = 0U;
    s_last_draw   = 0U;
    s_full_redraw = true;
    sync_from_rtc();
}

void AppClock_BackgroundTick(void)
{
    uint32_t now = HAL_GetTick();
    if (s_edit_field == 0U || s_edit_field > 3U) {
        if (s_rtc_ok) {
            sync_from_rtc();
        } else if ((now - s_last_sec_ms) >= 1000U) {
            s_last_sec_ms += 1000U;
            s_s++;
            if (s_s >= 60U) { s_s = 0U; s_m++; }
            if (s_m >= 60U) { s_m = 0U; s_h++; }
            if (s_h >= 24U) { s_h = 0U; }
        }
    }

    if (s_alarm_en && s_h == s_alarm_h && s_m == s_alarm_m && s_s == 0U && s_alarm_last_m != s_m) {
        s_alarm_last_m = s_m;
        s_alarm_ring   = true;
        Buzzer_PlayAlarm();
        LED_StartBlink(LED_ID_RED, 300U);
    } else if (s_m != s_alarm_last_m && s_s > 1U) {
        s_alarm_last_m = 0xFFU;
    }
}

void AppClock_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }

    if (s_alarm_ring) {
        s_alarm_ring = false;
        Buzzer_Stop();
        LED_RestoreDefault(true);
        s_last_draw = 0U;
        return;
    }

    switch (evt->type) {
        case INPUT_LEFT:
        case INPUT_RIGHT:
        case INPUT_ACTION:
            s_is_12h = !s_is_12h;
            Buzzer_PlayClick();
            s_last_draw = 0U;
            break;

        case INPUT_SELECT:
            s_edit_field = (uint8_t)((s_edit_field + 1U) % 7U);
            if (s_edit_field == 4U || s_edit_field == 0U) {
                write_to_rtc(s_h, s_m, s_s);
            }
            Buzzer_PlayClick();
            s_last_draw = 0U;
            break;

        case INPUT_UP:
            if (s_edit_field == 1U)      { s_h = (uint8_t)((s_h + 1U) % 24U); write_to_rtc(s_h, s_m, s_s); }
            else if (s_edit_field == 2U) { s_m = (uint8_t)((s_m + 1U) % 60U); write_to_rtc(s_h, s_m, s_s); }
            else if (s_edit_field == 3U) { s_s = (uint8_t)((s_s + 1U) % 60U); write_to_rtc(s_h, s_m, s_s); }
            else if (s_edit_field == 4U) { s_alarm_h = (uint8_t)((s_alarm_h + 1U) % 24U); }
            else if (s_edit_field == 5U) { s_alarm_m = (uint8_t)((s_alarm_m + 1U) % 60U); }
            else if (s_edit_field == 6U) { s_alarm_en = !s_alarm_en; }
            else                         { s_alarm_en = !s_alarm_en; }
            Buzzer_PlayClick();
            s_last_draw = 0U;
            break;

        case INPUT_DOWN:
            if (s_edit_field == 1U)      { s_h = (s_h == 0U) ? 23U : (uint8_t)(s_h - 1U); write_to_rtc(s_h, s_m, s_s); }
            else if (s_edit_field == 2U) { s_m = (s_m == 0U) ? 59U : (uint8_t)(s_m - 1U); write_to_rtc(s_h, s_m, s_s); }
            else if (s_edit_field == 3U) { s_s = (s_s == 0U) ? 59U : (uint8_t)(s_s - 1U); write_to_rtc(s_h, s_m, s_s); }
            else if (s_edit_field == 4U) { s_alarm_h = (s_alarm_h == 0U) ? 23U : (uint8_t)(s_alarm_h - 1U); }
            else if (s_edit_field == 5U) { s_alarm_m = (s_alarm_m == 0U) ? 59U : (uint8_t)(s_alarm_m - 1U); }
            else if (s_edit_field == 6U) { s_alarm_en = !s_alarm_en; }
            else                         { s_alarm_en = !s_alarm_en; }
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

void AppClock_Update(void) {}

void AppClock_Render(void)
{
    uint32_t now = HAL_GetTick();
    if (!s_full_redraw && (now - s_last_draw) < 150U) { return; }
    s_last_draw = now;

    const ThemePalette_t *th = Settings_GetTheme();
    if (s_full_redraw) {
        ST7735_FillScreen(th->bg);
        GFX_DrawAppTitleBar("DIGITAL CLOCK");
        GFX_DrawPanel(6, 18, 148, 92, COLOR_BLACK, th->accent);
        GFX_DrawFooterBar("5:SET 4/6:12/24H", "2/8:ADJ B:HOME");
        s_full_redraw = false;
    }

    char buf[30];
    uint8_t disp_h = s_h;
    const char *ampm = "   ";
    if (s_is_12h) {
        ampm = (s_h >= 12U) ? "PM " : "AM ";
        disp_h = (uint8_t)(s_h % 12U);
        if (disp_h == 0U) { disp_h = 12U; }
    }

    snprintf(buf, sizeof(buf), "%02u:%02u:%02u", disp_h, s_m, s_s);
    ST7735_DrawString(20, 28, buf, th->accent, COLOR_BLACK, 2U);
    ST7735_DrawString(124, 34, ampm, COLOR_YELLOW, COLOR_BLACK, 1U);

    ST7735_DrawString(14, 52, s_rtc_ok ? "SRC: LSI RTC (MANUAL)" : "SRC: SW CLK (MANUAL)",
                      COLOR_LIGHT_GRAY, COLOR_BLACK, 1U);

    snprintf(buf, sizeof(buf), "ALARM %02u:%02u [%s]", s_alarm_h, s_alarm_m, s_alarm_en ? "ON " : "OFF");
    ST7735_DrawString(14, 68, buf, s_alarm_ring ? COLOR_RED : (s_alarm_en ? COLOR_GREEN : COLOR_GRAY),
                      COLOR_BLACK, 1U);

    static const char * const hints[7] = {
        "5:SET TIME/ALM       ",
        "EDIT CLOCK HOURS     ",
        "EDIT CLOCK MINUTES   ",
        "EDIT CLOCK SECONDS   ",
        "EDIT ALARM HOURS     ",
        "EDIT ALARM MINUTES   ",
        "TOGGLE ALARM ON/OFF  "
    };
    ST7735_DrawString(14, 86, s_alarm_ring ? "ALARM! PRESS ANY KEY " : hints[s_edit_field],
                      s_alarm_ring ? COLOR_RED : COLOR_YELLOW, COLOR_BLACK, 1U);
}

void AppClock_Exit(void)
{
    s_alarm_ring = false;
    Buzzer_Stop();
    LED_RestoreDefault(false);
}

void AppClock_GetTime(uint8_t *h, uint8_t *m, uint8_t *s, bool *alarm_en)
{
    if (h != NULL)        { *h = s_h; }
    if (m != NULL)        { *m = s_m; }
    if (s != NULL)        { *s = s_s; }
    if (alarm_en != NULL) { *alarm_en = s_alarm_en; }
}
