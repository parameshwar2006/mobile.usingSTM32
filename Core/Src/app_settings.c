/**
  ******************************************************************************
  * @file    app_settings.c
  * @brief   System Settings (Sound, LED FX, Difficulty, 4 Themes, Speeds, Reset, About).
  ******************************************************************************
  */

#include "app_settings.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include <stdio.h>

#define SET_ITEMS 12U

typedef enum {
    CONF_NONE = 0,
    CONF_HIGH_SCORES,
    CONF_FACTORY_RESET
} ConfirmMode_t;

static uint8_t       s_sel        = 0U;
static bool          s_show_about = false;
static ConfirmMode_t s_confirm    = CONF_NONE;
static uint8_t       s_confirm_yes = 0U;
static bool          s_dirty      = true;
static bool          s_full_redraw = true;

void AppSettings_Init(void) {}

void AppSettings_Enter(void)
{
    s_sel         = 0U;
    s_show_about  = false;
    s_confirm     = CONF_NONE;
    s_dirty       = true;
    s_full_redraw = true;
}

void AppSettings_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }

    if (s_show_about) {
        if (evt->type == INPUT_BACK || evt->type == INPUT_SELECT) {
            s_show_about  = false;
            s_full_redraw = true;
            Buzzer_PlayClick();
        }
        return;
    }

    if (s_confirm != CONF_NONE) {
        if (evt->type == INPUT_LEFT || evt->type == INPUT_RIGHT ||
            evt->type == INPUT_UP   || evt->type == INPUT_DOWN) {
            s_confirm_yes ^= 1U;
            s_dirty = true;
            Buzzer_PlayClick();
        } else if (evt->type == INPUT_SELECT) {
            if (s_confirm_yes == 1U) {
                if (s_confirm == CONF_HIGH_SCORES) {
                    Settings_ResetHighScores();
                } else {
                    Settings_ResetDefaults();
                }
                Buzzer_PlaySuccess();
            } else {
                Buzzer_PlayClick();
            }
            s_confirm     = CONF_NONE;
            s_full_redraw = true;
        } else if (evt->type == INPUT_BACK) {
            s_confirm     = CONF_NONE;
            s_full_redraw = true;
            Buzzer_PlayClick();
        }
        return;
    }

    switch (evt->type) {
        case INPUT_UP:
            s_sel = (s_sel == 0U) ? (SET_ITEMS - 1U) : (uint8_t)(s_sel - 1U);
            s_dirty = true;
            Buzzer_PlayClick();
            break;
        case INPUT_DOWN:
            s_sel = (uint8_t)((s_sel + 1U) % SET_ITEMS);
            s_dirty = true;
            Buzzer_PlayClick();
            break;
        case INPUT_SELECT:
        case INPUT_RIGHT:
            if (s_sel == 0U) {
                g_settings.sound_enabled = !g_settings.sound_enabled;
                Settings_ApplyHardware();
            } else if (s_sel == 1U) {
                g_settings.buzzer_active_dc = !g_settings.buzzer_active_dc;
                Settings_ApplyHardware();
            } else if (s_sel == 2U) {
                g_settings.pot_enabled = !g_settings.pot_enabled;
            } else if (s_sel == 3U) {
                g_settings.led_fx_enabled = !g_settings.led_fx_enabled;
                Settings_ApplyHardware();
            } else if (s_sel == 4U) {
                g_settings.difficulty = (uint8_t)((g_settings.difficulty + 1U) % 3U);
            } else if (s_sel == 5U) {
                g_settings.theme = (ThemeId_t)(((uint8_t)g_settings.theme + 1U) % THEME_COUNT);
                s_full_redraw = true;
            } else if (s_sel == 6U) {
                g_settings.anim_speed = (uint8_t)((g_settings.anim_speed + 1U) % 3U);
            } else if (s_sel == 7U) {
                g_settings.key_repeat_speed = (uint8_t)((g_settings.key_repeat_speed + 1U) % 3U);
                Settings_ApplyHardware();
            } else if (s_sel == 8U) {
                s_confirm     = CONF_HIGH_SCORES;
                s_confirm_yes = 0U;
            } else if (s_sel == 9U) {
                s_confirm     = CONF_FACTORY_RESET;
                s_confirm_yes = 0U;
            } else if (s_sel == 10U) {
                s_show_about = true;
            } else if (s_sel == 11U) {
                AppManager_ReturnHome();
                return;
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

void AppSettings_Update(void) {}

void AppSettings_Render(void)
{
    if (!s_dirty && !s_full_redraw) { return; }
    const ThemePalette_t *th = Settings_GetTheme();

    if (s_show_about) {
        ST7735_FillScreen(th->bg);
        GFX_DrawAppTitleBar("ABOUT SYSTEM");
        GFX_DrawPanel(8, 20, 144, 86, th->panel, th->accent);
        ST7735_DrawString(14, 26, "STM32 SMART PLAY OS", th->accent, th->panel, 1U);
        ST7735_DrawString(14, 38, "Software : VERSION 2.0", th->text, th->panel, 1U);
        ST7735_DrawString(14, 50, "Board    : tce. F401RE", th->text, th->panel, 1U);
        ST7735_DrawString(14, 62, "Display  : ST7735 160x128", th->text, th->panel, 1U);
        ST7735_DrawString(14, 74, "Apps     : 18 Built-in", COLOR_GREEN, th->panel, 1U);
        ST7735_DrawString(14, 88, "Inputs   : 4Btn+4x3+Touch", COLOR_YELLOW, th->panel, 1U);
        GFX_DrawFooterBar("SEL/B4:RETURN", "");
        s_dirty       = false;
        s_full_redraw = false;
        return;
    }

    if (s_full_redraw) {
        ST7735_FillScreen(th->bg);
        GFX_DrawAppTitleBar("SYSTEM SETTINGS");
        GFX_DrawFooterBar("B1/2:NAV B3:CHG", "B4:HOME");
        s_full_redraw = false;
    }

    if (s_confirm != CONF_NONE) {
        GFX_DrawPanel(18, 34, 124, 58, th->header_bg, COLOR_YELLOW);
        ST7735_DrawString(26, 42, (s_confirm == CONF_HIGH_SCORES) ? "RESET HIGH SCORES?" : "RESET ALL SETTINGS?",
                          COLOR_WHITE, th->header_bg, 1U);
        ST7735_FillRect(32, 62, 40, 16, s_confirm_yes ? th->panel : th->accent);
        ST7735_DrawString(44, 66, "NO", s_confirm_yes ? th->text : COLOR_BLACK, s_confirm_yes ? th->panel : th->accent, 1U);
        ST7735_FillRect(88, 62, 40, 16, s_confirm_yes ? th->accent : th->panel);
        ST7735_DrawString(98, 66, "YES", s_confirm_yes ? COLOR_BLACK : th->text, s_confirm_yes ? th->accent : th->panel, 1U);
        s_dirty = false;
        return;
    }

    static const char * const diff_s[3] = { "EASY", "NORM", "HARD" };
    static const char * const spd_s[3]  = { "FAST", "NORM", "SLOW" };
    static const char * const rep_s[3]  = { "SLOW", "NORM", "FAST" };

    char rows[SET_ITEMS][28];
    snprintf(rows[0],  sizeof(rows[0]),  "Sound      : %s", g_settings.sound_enabled ? "ON " : "OFF");
    snprintf(rows[1],  sizeof(rows[1]),  "Buzzer Mode: %s", g_settings.buzzer_active_dc ? "ACTIVE" : "TONE  ");
    snprintf(rows[2],  sizeof(rows[2]),  "Pot PA0    : %s", g_settings.pot_enabled ? "ON " : "OFF");
    snprintf(rows[3],  sizeof(rows[3]),  "LED FX     : %s", g_settings.led_fx_enabled ? "ON " : "OFF");
    snprintf(rows[4],  sizeof(rows[4]),  "Difficulty : %s", diff_s[g_settings.difficulty]);
    snprintf(rows[5],  sizeof(rows[5]),  "Theme      : %-10s", th->name);
    snprintf(rows[6],  sizeof(rows[6]),  "Anim Speed : %s", spd_s[g_settings.anim_speed]);
    snprintf(rows[7],  sizeof(rows[7]),  "Key Repeat : %s", rep_s[g_settings.key_repeat_speed]);
    snprintf(rows[8],  sizeof(rows[8]),  "Reset High Scores");
    snprintf(rows[9],  sizeof(rows[9]),  "Reset Settings");
    snprintf(rows[10], sizeof(rows[10]), "About System (V2.0)");
    snprintf(rows[11], sizeof(rows[11]), "Return to Home");

    uint8_t start = (s_sel >= 7U) ? (uint8_t)(s_sel - 7U) : 0U;
    for (uint8_t r = 0U; r < 8U; r++) {
        uint8_t idx = (uint8_t)(start + r);
        if (idx >= SET_ITEMS) { break; }
        bool sel = (idx == s_sel);
        uint16_t bg = sel ? th->accent : th->panel;
        uint16_t fg = sel ? COLOR_BLACK : th->text;
        ST7735_FillRect(6, (int16_t)(17 + r * 12), 148, 11, bg);
        ST7735_DrawString(9, (int16_t)(19 + r * 12), rows[idx], fg, bg, 1U);
    }
    s_dirty = false;
}

void AppSettings_Exit(void) {}
