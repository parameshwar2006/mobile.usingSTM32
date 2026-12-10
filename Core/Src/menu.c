/**
  ******************************************************************************
  * @file    menu.c
  * @brief   3-Page (18 Apps) Graphical OS Menu & Animated V2.0 Startup Sequence.
  ******************************************************************************
  */

#include "menu.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "app_clock.h"
#include "buzzer.h"
#include "led.h"
#include "main.h"
#include <stdio.h>

#define GRID_COLS      3U
#define GRID_ROWS      2U
#define APPS_PER_PAGE  (GRID_COLS * GRID_ROWS)

static const char * const s_page_titles[MENU_PAGE_COUNT] = {
    "GAMING ZONE",
    "SMART APPS",
    "FUN & SYSTEM"
};

static const MenuAppInfo_t s_apps[MENU_APP_COUNT] = {
    /* Page 1: GAMING ZONE */
    { "RACING", "Turbo Racing 3D"  },
    { "SNAKE",  "Snake Arcade"     },
    { "BRICKS", "Brick Breaker"    },
    { "PONG",   "Pong Classic"     },
    { "SPACE",  "Space Explorer"   },
    { "FLAPPY", "Flappy Wing"      },
    /* Page 2: SMART APPLICATIONS */
    { "CALC",   "Calculator"       },
    { "CLOCK",  "Digital Clock"    },
    { "STOPW",  "Stopwatch"        },
    { "TIMER",  "Countdown Timer"  },
    { "MUSIC",  "Music Player"     },
    { "DRAW",   "Drawing Pad"      },
    /* Page 3: ENTERTAINMENT AND SYSTEM */
    { "TTT",    "Tic-Tac-Toe"      },
    { "MEMORY", "Memory Challenge" },
    { "REACT",  "Reaction Tester"  },
    { "LEDS",   "LED Controller"   },
    { "HW MON", "Hardware Monitor" },
    { "SETUP",  "System Settings"  }
};

static uint8_t  s_selected      = 0U;
static uint8_t  s_prev_selected = 0xFFU;
static uint8_t  s_prev_page     = 0xFFU;
static bool     s_full_redraw   = true;
static uint32_t s_last_sec      = 0xFFFFFFFFU;
static bool     s_last_sound    = true;
static uint8_t  s_last_pot      = 0U;
static uint32_t s_last_pot_ms   = 0U;
static bool     s_home_redraw   = true;
static uint8_t  s_home_last_s   = 0xFFU;

void Menu_HomeScreenRequestRedraw(void)
{
    s_home_redraw = true;
    s_home_last_s = 0xFFU;
}

void Menu_HomeScreenRender(void)
{
    const ThemePalette_t *th = Settings_GetTheme();
    uint8_t h = 0U, m = 0U, s = 0U;
    bool alarm_en = false;
    AppClock_GetTime(&h, &m, &s, &alarm_en);

    if (!s_home_redraw && s == s_home_last_s) {
        return;
    }
    s_home_last_s = s;

    if (s_home_redraw) {
        ST7735_FillScreen(th->bg);
        GFX_DrawStatusBar("F401RE MOBILE", g_settings.sound_enabled, HAL_GetTick() / 1000U);
        GFX_DrawPanel(8, 20, 144, 62, th->panel, th->accent);
        ST7735_DrawString(16, 88, "1:CLK 2:CALC 3:MUS", th->subtext, th->bg, 1U);
        GFX_DrawFooterBar("5/SEL:MENU", "0:SET *:CLK");
        s_home_redraw = false;
    }

    char tbuf[12];
    snprintf(tbuf, sizeof(tbuf), "%02u:%02u:%02u", (unsigned)h, (unsigned)m, (unsigned)s);
    ST7735_DrawString(32, 30, tbuf, th->accent, th->panel, 2U);

    char info[24];
    snprintf(info, sizeof(info), "RTC %s | POT:%3lu%%",
             alarm_en ? "ALM:ON " : "24H    ",
             (unsigned long)Pot_ReadPercent());
    ST7735_DrawString(16, 56, info, th->text, th->panel, 1U);
}

void Menu_ShowBootScreen(void)
{
    static const uint16_t anim_cols[4] = { COLOR_CYAN, COLOR_GREEN, COLOR_MAGENTA, COLOR_YELLOW };

    ST7735_FillScreen(COLOR_DARK_NAVY);
    ST7735_DrawRect(3, 3, 154, 122, COLOR_CYAN);
    ST7735_DrawRect(5, 5, 150, 118, COLOR_BLUE);

    ST7735_DrawString(34, 18, "STM32", COLOR_CYAN, COLOR_DARK_NAVY, 3U);
    ST7735_DrawString(18, 48, "SMART PLAY OS", COLOR_WHITE, COLOR_DARK_NAVY, 1U);
    ST7735_DrawString(34, 60, "VERSION 2.0", COLOR_YELLOW, COLOR_DARK_NAVY, 1U);

    Buzzer_PlayMelody(0U); /* Non-blocking startup melody */
    LED_StartRunning(110U);

    /* ~2.2 second non-blocking animation loop keeping input/buzzer/LED responsive */
    uint32_t start = HAL_GetTick();
    uint8_t last_pct = 0U;
    uint8_t step = 0U;
    while ((HAL_GetTick() - start) < 2200U) {
        InputManager_Update();
        Buzzer_Update();
        LED_Update();

        uint32_t elapsed = HAL_GetTick() - start;
        uint8_t pct = (uint8_t)((elapsed * 100U) / 2200U);
        if (pct > 100U) { pct = 100U; }

        if ((pct / 5U) != (last_pct / 5U) || pct == 0U) {
            last_pct = pct;
            uint16_t col = anim_cols[step & 0x03U];
            step++;
            ST7735_DrawRect(3, 3, 154, 122, col);
            GFX_DrawProgressBar(20, 80, 120, 10, pct, col, COLOR_PANEL);
            /* Animated corner equalizer dots */
            for (uint8_t d = 0U; d < 5U; d++) {
                uint16_t dc = ((step + d) & 1U) ? COLOR_CYAN : COLOR_BLUE;
                ST7735_FillCircle((int16_t)(56 + d * 12), 102, 2, dc);
            }
        }
    }
    GFX_DrawProgressBar(20, 80, 120, 10, 100U, COLOR_GREEN, COLOR_PANEL);
    ST7735_DrawString(38, 108, "Ready! Launch...", COLOR_GREEN, COLOR_DARK_NAVY, 1U);
    HAL_Delay(150);
}

void Menu_Init(void)
{
    s_selected      = 0U;
    s_prev_selected = 0xFFU;
    s_prev_page     = 0xFFU;
    s_full_redraw   = true;
    s_last_sec      = 0xFFFFFFFFU;
    s_last_sound    = g_settings.sound_enabled;
    s_last_pot      = (uint8_t)Pot_ReadPercent();
}

void Menu_RequestFullRedraw(void)
{
    s_full_redraw   = true;
    s_prev_selected = 0xFFU;
    s_prev_page     = 0xFFU;
    s_last_sec      = 0xFFFFFFFFU;
    s_last_pot      = (uint8_t)Pot_ReadPercent();
}

uint8_t Menu_GetSelectedIndex(void) { return s_selected; }

void Menu_SetSelectedIndex(uint8_t idx)
{
    if (idx < MENU_APP_COUNT) { s_selected = idx; }
}

int8_t Menu_ProcessInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return -1; }

    uint8_t page = s_selected / APPS_PER_PAGE;
    uint8_t pos  = s_selected % APPS_PER_PAGE;
    uint8_t row  = pos / GRID_COLS;
    uint8_t col  = pos % GRID_COLS;

    switch (evt->type) {
        case INPUT_RIGHT:
            s_selected = (uint8_t)((s_selected + 1U) % MENU_APP_COUNT);
            Buzzer_PlayClick();
            break;

        case INPUT_LEFT:
            s_selected = (s_selected == 0U) ? (MENU_APP_COUNT - 1U) : (uint8_t)(s_selected - 1U);
            Buzzer_PlayClick();
            break;

        case INPUT_DOWN:
            if (evt->source == INPUT_SRC_BUTTON) {
                s_selected = (uint8_t)((s_selected + 1U) % MENU_APP_COUNT);
            } else if (row == 0U) {
                s_selected += GRID_COLS;
            } else {
                uint8_t next_p = (uint8_t)((page + 1U) % MENU_PAGE_COUNT);
                s_selected = (uint8_t)(next_p * APPS_PER_PAGE + col);
            }
            Buzzer_PlayClick();
            break;

        case INPUT_UP:
            if (evt->source == INPUT_SRC_BUTTON) {
                s_selected = (s_selected == 0U) ? (MENU_APP_COUNT - 1U) : (uint8_t)(s_selected - 1U);
            } else if (row == 1U) {
                s_selected -= GRID_COLS;
            } else {
                uint8_t prev_p = (page == 0U) ? (MENU_PAGE_COUNT - 1U) : (uint8_t)(page - 1U);
                s_selected = (uint8_t)(prev_p * APPS_PER_PAGE + GRID_COLS + col);
            }
            Buzzer_PlayClick();
            break;

        case INPUT_BACK:
            if (evt->source == INPUT_SRC_BUTTON) {
                uint8_t next_p = (uint8_t)((page + 1U) % MENU_PAGE_COUNT);
                s_selected = (uint8_t)(next_p * APPS_PER_PAGE);
                Buzzer_PlayClick();
            }
            break;

        case INPUT_SELECT:
            Buzzer_PlaySelect();
            return (int8_t)s_selected;

        case INPUT_ACTION: /* Key D -> System Settings */
            s_selected = MENU_APP_COUNT - 1U;
            Buzzer_PlaySelect();
            return (int8_t)s_selected;

        case INPUT_NUMERIC:
            if (evt->raw_key >= '1' && evt->raw_key <= '6') {
                uint8_t target = (uint8_t)(page * APPS_PER_PAGE + (evt->raw_key - '1'));
                if (target < MENU_APP_COUNT) {
                    s_selected = target;
                    Buzzer_PlaySelect();
                    return (int8_t)s_selected;
                }
            }
            break;

        default:
            break;
    }
    return -1;
}

void Menu_Update(void)
{
    uint32_t now = HAL_GetTick();
    if ((now - s_last_pot_ms) < 50U) { return; }
    s_last_pot_ms = now;

    uint8_t pot = 0U;
    if (Pot_PollChanged(&s_last_pot, 6U, &pot)) {
        uint8_t idx = (uint8_t)((pot * (MENU_APP_COUNT - 1U) + 50U) / 100U);
        if (idx >= MENU_APP_COUNT) { idx = MENU_APP_COUNT - 1U; }
        if (idx != s_selected) {
            s_selected = idx;
            Buzzer_PlayClick();
        }
    }
}

static void draw_tile(uint8_t app_idx, uint8_t slot_on_page, bool selected)
{
    const ThemePalette_t *th = Settings_GetTheme();
    uint8_t col = slot_on_page % GRID_COLS;
    uint8_t row = slot_on_page / GRID_COLS;
    int16_t tx  = (int16_t)(6 + col * 51);
    int16_t ty  = (int16_t)(17 + row * 45);

    GFX_DrawAppIcon(tx, ty, app_idx, selected);

    const char *lbl = s_apps[app_idx].short_name;
    int16_t len = 0;
    while (lbl[len] != '\0') { len++; }
    int16_t lx = (int16_t)(tx + (46 - len * 6) / 2);
    uint16_t bg = selected ? th->panel_sel : th->panel;
    uint16_t fg = selected ? th->accent    : th->text;
    ST7735_DrawString(lx, ty + 32, lbl, fg, bg, 1U);
}

void Menu_Render(void)
{
    const ThemePalette_t *th = Settings_GetTheme();
    uint8_t page = s_selected / APPS_PER_PAGE;
    uint32_t now_sec = HAL_GetTick() / 1000U;

    if (s_full_redraw || page != s_prev_page) {
        ST7735_FillScreen(th->bg);
        GFX_DrawStatusBar(s_page_titles[page], g_settings.sound_enabled, now_sec);
        s_last_sec   = now_sec;
        s_last_sound = g_settings.sound_enabled;

        uint8_t start = (uint8_t)(page * APPS_PER_PAGE);
        for (uint8_t slot = 0U; slot < APPS_PER_PAGE; slot++) {
            uint8_t idx = (uint8_t)(start + slot);
            draw_tile(idx, slot, idx == s_selected);
        }

        /* 3 page dots centered at y=111 */
        for (uint8_t p = 0U; p < MENU_PAGE_COUNT; p++) {
            ST7735_FillCircle((int16_t)(68 + p * 12), 111, 2, (p == page) ? th->accent : th->border);
        }

        char hint[16];
        snprintf(hint, sizeof(hint), "P%u/3 5/S:GO", (unsigned)(page + 1U));
        GFX_DrawFooterBar(s_apps[s_selected].full_name, hint);

        s_prev_page     = page;
        s_prev_selected = s_selected;
        s_full_redraw   = false;
        return;
    }

    if (now_sec != s_last_sec || g_settings.sound_enabled != s_last_sound) {
        GFX_DrawStatusBar(s_page_titles[page], g_settings.sound_enabled, now_sec);
        s_last_sec   = now_sec;
        s_last_sound = g_settings.sound_enabled;
    }

    if (s_selected != s_prev_selected) {
        uint8_t start = (uint8_t)(page * APPS_PER_PAGE);
        if (s_prev_selected >= start && s_prev_selected < start + APPS_PER_PAGE) {
            draw_tile(s_prev_selected, (uint8_t)(s_prev_selected - start), false);
        }
        draw_tile(s_selected, (uint8_t)(s_selected - start), true);
        char hint[16];
        snprintf(hint, sizeof(hint), "P%u/3 5/S:GO", (unsigned)(page + 1U));
        GFX_DrawFooterBar(s_apps[s_selected].full_name, hint);
        s_prev_selected = s_selected;
    }
}
