/**
  ******************************************************************************
  * @file    app_led.c
  * @brief   Graphical LED Controller (Individual, Patterns, Speed, Breathing).
  ******************************************************************************
  */

#include "app_led.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "led.h"
#include "buzzer.h"
#include <stdio.h>

#define LED_MENU_ITEMS 14U

static uint8_t  s_sel        = 0U;
static uint16_t s_step_ms    = 160U;
static uint8_t  s_active_pat = 0U; /* 0=manual, 1=run, 2=alt, 3=seq, 4=breath */
static uint8_t  s_last_pot   = 0U;
static uint32_t s_last_pot_ms = 0U;
static bool     s_dirty      = true;
static bool     s_full_redraw = true;

static void apply_pattern(uint8_t pat)
{
    s_active_pat = pat;
    if (pat == 1U)      { LED_StartRunning(s_step_ms); }
    else if (pat == 2U) { LED_StartAlternating(s_step_ms); }
    else if (pat == 3U) { LED_StartSequential(s_step_ms); }
    else if (pat == 4U) { LED_StartBreathing(s_step_ms); }
}

void AppLED_Init(void) {}

void AppLED_Enter(void)
{
    s_sel         = 0U;
    s_active_pat  = 0U;
    s_last_pot    = (uint8_t)Pot_ReadPercent();
    s_dirty       = true;
    s_full_redraw = true;
    LED_SetAppOverride(true);
}

void AppLED_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }

    switch (evt->type) {
        case INPUT_UP:
            s_sel = (s_sel == 0U) ? (LED_MENU_ITEMS - 1U) : (uint8_t)(s_sel - 1U);
            s_dirty = true;
            Buzzer_PlayClick();
            break;
        case INPUT_DOWN:
            s_sel = (uint8_t)((s_sel + 1U) % LED_MENU_ITEMS);
            s_dirty = true;
            Buzzer_PlayClick();
            break;
        case INPUT_LEFT:
            if (s_step_ms > 60U) { s_step_ms -= 30U; }
            if (s_active_pat != 0U) { apply_pattern(s_active_pat); }
            s_dirty = true;
            Buzzer_PlayClick();
            break;
        case INPUT_RIGHT:
            if (s_step_ms < 450U) { s_step_ms += 30U; }
            if (s_active_pat != 0U) { apply_pattern(s_active_pat); }
            s_dirty = true;
            Buzzer_PlayClick();
            break;
        case INPUT_SELECT:
            if (s_sel < 4U) {
                s_active_pat = 0U;
                LED_Toggle((LedId_t)s_sel);
            } else if (s_sel == 4U) {
                s_active_pat = 0U;
                LED_AllOn();
            } else if (s_sel == 5U) {
                s_active_pat = 0U;
                LED_AllOff();
            } else if (s_sel >= 6U && s_sel <= 9U) {
                apply_pattern((uint8_t)(s_sel - 5U));
            } else if (s_sel == 10U) {
                s_active_pat = 0U;
                LED_SetMusicSync((uint8_t)(HAL_GetTick() >> 6U));
            } else {
                s_active_pat = 0U;
                bool r = LED_GetRGB(0U), g = LED_GetRGB(1U), b = LED_GetRGB(2U);
                if (s_sel == 11U)      { r = !r; }
                else if (s_sel == 12U) { g = !g; }
                else                   { b = !b; }
                LED_SetRGB(r, g, b);
            }
            s_dirty = true;
            Buzzer_PlaySelect();
            break;
        case INPUT_BACK:
            AppManager_ReturnHome();
            break;
        default:
            break;
    }
}

void AppLED_Update(void)
{
    uint32_t now = HAL_GetTick();
    if ((now - s_last_pot_ms) < 50U) { return; }
    s_last_pot_ms = now;

    uint8_t pot = 0U;
    if (Pot_PollChanged(&s_last_pot, 4U, &pot)) {
        s_step_ms = (uint16_t)(60U + ((uint32_t)pot * 390U) / 100U);
        if (s_active_pat != 0U) { apply_pattern(s_active_pat); }
        s_dirty = true;
    }
}

void AppLED_Render(void)
{
    if (!s_dirty && !s_full_redraw) { return; }
    const ThemePalette_t *th = Settings_GetTheme();

    if (s_full_redraw) {
        ST7735_FillScreen(th->bg);
        GFX_DrawAppTitleBar("LED CONTROLLER");
        GFX_DrawFooterBar("5:ACT 4/6:SPD", "B:HOME");
        s_full_redraw = false;
    }

    static const char * const labels[LED_MENU_ITEMS] = {
        "LED 1 (PC1)",
        "LED 2 (PB0)",
        "LED 3 (PB10)",
        "LED 4 (PA1)",
        "All LEDs ON",
        "All LEDs OFF",
        "Mode: Running",
        "Mode: Alternating",
        "Mode: Sequential",
        "Mode: Breathing",
        "Pulse Music Sync",
        "RGB Red (PC3)",
        "RGB Green (PC0)",
        "RGB Blue (PC2)"
    };

    /* Live 4-LED preview indicators at top */
    static const uint16_t led_cols[4] = { COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_YELLOW };
    for (uint8_t i = 0U; i < 4U; i++) {
        bool on = LED_GetState((LedId_t)i);
        ST7735_FillCircle((int16_t)(22 + i * 24), 22, 5, on ? led_cols[i] : COLOR_DARK_GRAY);
        ST7735_DrawCircle((int16_t)(22 + i * 24), 22, 5, COLOR_WHITE);
    }
    char spd[16];
    snprintf(spd, sizeof(spd), "SPD:%3ums", s_step_ms);
    ST7735_DrawString(104, 18, spd, th->accent, th->bg, 1U);

    /* Scrollable window of 7 items */
    uint8_t start = (s_sel >= 6U) ? (uint8_t)(s_sel - 6U) : 0U;
    for (uint8_t row = 0U; row < 7U; row++) {
        uint8_t idx = (uint8_t)(start + row);
        if (idx >= LED_MENU_ITEMS) { break; }
        bool sel = (idx == s_sel);
        uint16_t bg = sel ? th->accent : th->panel;
        uint16_t fg = sel ? COLOR_BLACK : th->text;
        char line[26];
        if (idx < 4U) {
            snprintf(line, sizeof(line), "%-18s %s", labels[idx], LED_GetState((LedId_t)idx) ? "ON " : "OFF");
        } else if (idx >= 11U) {
            snprintf(line, sizeof(line), "%-18s %s", labels[idx], LED_GetRGB((uint8_t)(idx - 11U)) ? "ON " : "OFF");
        } else {
            snprintf(line, sizeof(line), "%-22s", labels[idx]);
        }
        ST7735_FillRect(6, (int16_t)(32 + row * 12), 148, 11, bg);
        ST7735_DrawString(9, (int16_t)(34 + row * 12), line, fg, bg, 1U);
    }
    s_dirty = false;
}

void AppLED_Exit(void)
{
    LED_RestoreDefault(false);
}
