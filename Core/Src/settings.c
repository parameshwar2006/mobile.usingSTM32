/**
  ******************************************************************************
  * @file    settings.c
  * @brief   System Settings Storage & 4 UI Theme Palettes.
  ******************************************************************************
  */

#include "settings.h"
#include "st7735.h"
#include "buzzer.h"
#include "led.h"
#include "keypad.h"

SystemSettings_t g_settings;

static const ThemePalette_t s_themes[THEME_COUNT] = {
    [THEME_DARK_NEON] = {
        .name      = "Dark Neon",
        .bg        = RGB565(8, 12, 32),
        .header_bg = RGB565(14, 24, 60),
        .footer_bg = RGB565(12, 20, 50),
        .panel     = RGB565(20, 32, 72),
        .panel_sel = RGB565(16, 52, 96),
        .border    = RGB565(45, 75, 130),
        .accent    = COLOR_CYAN,
        .glow      = COLOR_WHITE,
        .text      = COLOR_WHITE,
        .subtext   = COLOR_LIGHT_GRAY
    },
    [THEME_OCEAN_BLUE] = {
        .name      = "Ocean Blue",
        .bg        = RGB565(6, 26, 48),
        .header_bg = RGB565(10, 48, 86),
        .footer_bg = RGB565(8, 38, 70),
        .panel     = RGB565(14, 58, 96),
        .panel_sel = RGB565(20, 88, 136),
        .border    = RGB565(40, 110, 160),
        .accent    = RGB565(80, 230, 255),
        .glow      = COLOR_YELLOW,
        .text      = COLOR_WHITE,
        .subtext   = RGB565(170, 215, 240)
    },
    [THEME_FOREST_GREEN] = {
        .name      = "Forest Green",
        .bg        = RGB565(8, 28, 16),
        .header_bg = RGB565(16, 52, 28),
        .footer_bg = RGB565(12, 42, 22),
        .panel     = RGB565(22, 64, 34),
        .panel_sel = RGB565(30, 96, 48),
        .border    = RGB565(56, 128, 72),
        .accent    = RGB565(110, 255, 120),
        .glow      = COLOR_YELLOW,
        .text      = COLOR_WHITE,
        .subtext   = RGB565(180, 230, 190)
    },
    [THEME_CLASSIC_LIGHT] = {
        .name      = "Classic Light",
        .bg        = RGB565(224, 232, 244),
        .header_bg = RGB565(24, 58, 116),
        .footer_bg = RGB565(36, 72, 132),
        .panel     = RGB565(245, 248, 255),
        .panel_sel = RGB565(190, 224, 255),
        .border    = RGB565(120, 148, 188),
        .accent    = RGB565(0, 102, 204),
        .glow      = RGB565(0, 64, 160),
        .text      = RGB565(16, 24, 48),
        .subtext   = RGB565(70, 88, 120)
    }
};

void Settings_Init(void)
{
    Settings_ResetHighScores();
    Settings_ResetDefaults();
}

void Settings_ResetDefaults(void)
{
    g_settings.sound_enabled    = true;
    g_settings.buzzer_active_dc = false;
    g_settings.pot_enabled      = true;
    g_settings.led_fx_enabled   = true;
    g_settings.difficulty       = 1U;
    g_settings.theme            = THEME_DARK_NEON;
    g_settings.anim_speed       = 1U;
    g_settings.key_repeat_speed = 1U;
    g_settings.rotation         = 1U;
    Settings_ApplyHardware();
}

void Settings_ResetHighScores(void)
{
    g_settings.racing_high_score = 0U;
    g_settings.snake_high_score  = 0U;
    g_settings.brick_high_score  = 0U;
    g_settings.space_high_score  = 0U;
    g_settings.flappy_high_score = 0U;
    g_settings.memory_high_score = 0U;
    g_settings.reaction_best_ms  = 0U;
}

const ThemePalette_t *Settings_GetTheme(void)
{
    uint8_t idx = (uint8_t)g_settings.theme;
    if (idx >= THEME_COUNT) {
        idx = 0U;
    }
    return &s_themes[idx];
}

void Settings_ApplyHardware(void)
{
    Buzzer_SetEnabled(g_settings.sound_enabled);
    Buzzer_SetActiveMode(g_settings.buzzer_active_dc);
    LED_SetEffectsEnabled(g_settings.led_fx_enabled);

    static const uint16_t rep_delays[3] = { 550U, 420U, 280U };
    static const uint16_t rep_rates[3]  = { 210U, 140U, 85U  };
    uint8_t ridx = (g_settings.key_repeat_speed < 3U) ? g_settings.key_repeat_speed : 1U;
    Keypad_SetRepeatTiming(rep_delays[ridx], rep_rates[ridx]);
}
