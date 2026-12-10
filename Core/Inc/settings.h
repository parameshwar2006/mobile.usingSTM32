/**
  ******************************************************************************
  * @file    settings.h
  * @brief   System Settings, Themes (4 Palettes) & High Scores for SMART PLAY OS V2.0.
  ******************************************************************************
  */

#ifndef INC_SETTINGS_H_
#define INC_SETTINGS_H_

#include <stdint.h>
#include <stdbool.h>

#define OS_VERSION_STRING "V2.0"

typedef enum {
    THEME_DARK_NEON = 0,
    THEME_OCEAN_BLUE,
    THEME_FOREST_GREEN,
    THEME_CLASSIC_LIGHT,
    THEME_COUNT
} ThemeId_t;

typedef struct {
    const char *name;
    uint16_t bg;
    uint16_t header_bg;
    uint16_t footer_bg;
    uint16_t panel;
    uint16_t panel_sel;
    uint16_t border;
    uint16_t accent;
    uint16_t glow;
    uint16_t text;
    uint16_t subtext;
} ThemePalette_t;

typedef struct {
    bool      sound_enabled;
    bool      buzzer_active_dc; /* false = Tone (Passive), true = Loud DC (Active) */
    bool      pot_enabled;      /* true = PA0 potentiometer controls games/apps */
    bool      led_fx_enabled;
    uint8_t   difficulty;       /* 0 = Easy, 1 = Normal, 2 = Hard */
    ThemeId_t theme;
    uint8_t   anim_speed;       /* 0 = Fast, 1 = Normal, 2 = Smooth */
    uint8_t   key_repeat_speed; /* 0 = Slow, 1 = Normal, 2 = Fast */
    uint8_t   rotation;         /* 1 or 3 (Landscape 160x128) */

    uint16_t  racing_high_score;
    uint16_t  snake_high_score;
    uint16_t  brick_high_score;
    uint16_t  space_high_score;
    uint16_t  flappy_high_score;
    uint16_t  memory_high_score;
    uint32_t  reaction_best_ms;
} SystemSettings_t;

extern SystemSettings_t g_settings;

void                  Settings_Init(void);
void                  Settings_ResetDefaults(void);
void                  Settings_ResetHighScores(void);
const ThemePalette_t *Settings_GetTheme(void);
void                  Settings_ApplyHardware(void);

#endif /* INC_SETTINGS_H_ */
