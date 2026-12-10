/**
  ******************************************************************************
  * @file    app_space.c
  * @brief   Space Explorer Arcade Game (Starfield, Asteroids, Energy, Shield).
  ******************************************************************************
  */

#include "app_space.h"
#include "app_manager.h"
#include "keypad.h"
#include "buttons.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include <stdio.h>

#define MAX_STARS     16U
#define MAX_ROCKS     6U
#define MAX_ORBS      3U
#define PLAY_TOP      24
#define PLAY_BOT      115

typedef struct { int16_t x, y, spd; } Star_t;
typedef struct { bool active; int16_t x, y, r, spd, prev_x, prev_y; } Rock_t;
typedef struct { bool active; int16_t x, y, spd, prev_x, prev_y; bool shield_orb; } Orb_t;

static int16_t  s_ship_x, s_ship_y, s_prev_sx, s_prev_sy;
static uint8_t  s_lives;
static uint16_t s_score;
static uint16_t s_shield_ticks;
static uint32_t s_rng;
static uint32_t s_last_tick;
static uint8_t  s_last_pot;
static bool     s_game_over;
static bool     s_over_drawn;
static bool     s_full_redraw;

static Star_t s_stars[MAX_STARS];
static Rock_t s_rocks[MAX_ROCKS];
static Orb_t  s_orbs[MAX_ORBS];

static uint32_t next_rng(void)
{
    s_rng = s_rng * 1664525UL + 1013904223UL;
    return s_rng;
}

static void spawn_rock(uint8_t i, int16_t start_y)
{
    s_rocks[i].active = true;
    s_rocks[i].x      = (int16_t)(12 + (next_rng() % 136U));
    s_rocks[i].y      = start_y;
    s_rocks[i].prev_x = s_rocks[i].x;
    s_rocks[i].prev_y = s_rocks[i].y;
    s_rocks[i].r      = (int16_t)(4 + (next_rng() % 4U));
    s_rocks[i].spd    = (int16_t)(2 + g_settings.difficulty + (s_score / 250U));
    if (s_rocks[i].spd > 6) { s_rocks[i].spd = 6; }
}

static void spawn_orb(uint8_t i)
{
    s_orbs[i].active     = true;
    s_orbs[i].x          = (int16_t)(12 + (next_rng() % 136U));
    s_orbs[i].y          = PLAY_TOP + 2;
    s_orbs[i].prev_x     = s_orbs[i].x;
    s_orbs[i].prev_y     = s_orbs[i].y;
    s_orbs[i].spd        = 2;
    s_orbs[i].shield_orb = ((next_rng() % 5U) == 0U);
}

void AppSpace_Init(void) {}

void AppSpace_Enter(void)
{
    s_rng          = HAL_GetTick() ^ 0x42429999UL;
    s_ship_x       = 80;
    s_ship_y       = 104;
    s_prev_sx      = s_ship_x;
    s_prev_sy      = s_ship_y;
    s_lives        = 3U;
    s_score        = 0U;
    s_shield_ticks = 40U;
    s_game_over    = false;
    s_over_drawn   = false;
    s_full_redraw  = true;
    s_last_tick    = HAL_GetTick();
    s_last_pot     = (uint8_t)Pot_ReadPercent();

    for (uint8_t i = 0U; i < MAX_STARS; i++) {
        s_stars[i].x   = (int16_t)(next_rng() % 160U);
        s_stars[i].y   = (int16_t)(PLAY_TOP + (next_rng() % (PLAY_BOT - PLAY_TOP)));
        s_stars[i].spd = (int16_t)(1 + (i % 3U));
    }
    for (uint8_t i = 0U; i < MAX_ROCKS; i++) {
        spawn_rock(i, (int16_t)(PLAY_TOP - (int16_t)(i * 18)));
    }
    for (uint8_t i = 0U; i < MAX_ORBS; i++) {
        spawn_orb(i);
        s_orbs[i].y -= (int16_t)(i * 30);
    }
}

void AppSpace_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }
    if (evt->type == INPUT_PAUSE) {
        s_full_redraw = true;
        return;
    }
    if (s_game_over) {
        if (evt->type == INPUT_SELECT) {
            Buzzer_PlaySelect();
            AppSpace_Enter();
        } else if (evt->type == INPUT_BACK) {
            AppManager_ReturnHome();
        }
        return;
    }
    if (evt->type == INPUT_BACK) {
        AppManager_ReturnHome();
    }
}

void AppSpace_Update(void)
{
    if (s_game_over) { return; }
    uint32_t now = HAL_GetTick();
    if ((now - s_last_tick) < 30U) { return; }
    s_last_tick = now;

    uint8_t pot = 0U;
    if (Pot_PollChanged(&s_last_pot, 2U, &pot)) {
        s_ship_x = (int16_t)(12 + ((int16_t)pot * 136) / 100);
    }
    if (InputManager_IsLeftHeld() || Buttons_IsPressed(BTN_ID_UP))    { s_ship_x -= 4; }
    if (InputManager_IsRightHeld() || Buttons_IsPressed(BTN_ID_DOWN)) { s_ship_x += 4; }
    if (Keypad_IsPressed('2'))    { s_ship_y -= 3; }
    if (Keypad_IsPressed('8'))    { s_ship_y += 3; }

    if (s_ship_x < 10)  { s_ship_x = 10; }
    if (s_ship_x > 150) { s_ship_x = 150; }
    if (s_ship_y < PLAY_TOP + 10) { s_ship_y = PLAY_TOP + 10; }
    if (s_ship_y > PLAY_BOT - 8)  { s_ship_y = PLAY_BOT - 8; }

    if (s_shield_ticks > 0U) { s_shield_ticks--; }

    for (uint8_t i = 0U; i < MAX_STARS; i++) {
        ST7735_DrawPixel(s_stars[i].x, s_stars[i].y, COLOR_BLACK);
        s_stars[i].y += s_stars[i].spd;
        if (s_stars[i].y >= PLAY_BOT) {
            s_stars[i].y = PLAY_TOP;
            s_stars[i].x = (int16_t)(next_rng() % 160U);
        }
    }

    for (uint8_t i = 0U; i < MAX_ROCKS; i++) {
        s_rocks[i].prev_x = s_rocks[i].x;
        s_rocks[i].prev_y = s_rocks[i].y;
        s_rocks[i].y += s_rocks[i].spd;
        if (s_rocks[i].y > PLAY_BOT - 4) {
            s_score += 5U;
            if (s_score > g_settings.space_high_score) { g_settings.space_high_score = s_score; }
            ST7735_FillCircle(s_rocks[i].prev_x, s_rocks[i].prev_y, s_rocks[i].r + 1, COLOR_BLACK);
            spawn_rock(i, PLAY_TOP);
            continue;
        }
        int16_t dx = s_rocks[i].x - s_ship_x;
        int16_t dy = s_rocks[i].y - s_ship_y;
        int16_t hit_r = s_rocks[i].r + 6;
        if ((dx * dx + dy * dy) < (hit_r * hit_r)) {
            ST7735_FillCircle(s_rocks[i].prev_x, s_rocks[i].prev_y, s_rocks[i].r + 1, COLOR_BLACK);
            spawn_rock(i, PLAY_TOP);
            if (s_shield_ticks == 0U) {
                if (s_lives > 1U) {
                    s_lives--;
                    s_shield_ticks = 45U;
                    Buzzer_PlayTone(260U, 90U);
                    LED_Pulse(LED_ID_RED, 120U);
                } else {
                    s_lives      = 0U;
                    s_game_over  = true;
                    s_over_drawn = false;
                    Buzzer_PlayError();
                    LED_Set(LED_ID_RED, true);
                    return;
                }
            }
        }
    }

    for (uint8_t i = 0U; i < MAX_ORBS; i++) {
        s_orbs[i].prev_x = s_orbs[i].x;
        s_orbs[i].prev_y = s_orbs[i].y;
        s_orbs[i].y += s_orbs[i].spd;
        if (s_orbs[i].y > PLAY_BOT - 3) {
            ST7735_FillCircle(s_orbs[i].prev_x, s_orbs[i].prev_y, 4, COLOR_BLACK);
            spawn_orb(i);
            continue;
        }
        int16_t dx = s_orbs[i].x - s_ship_x;
        int16_t dy = s_orbs[i].y - s_ship_y;
        if ((dx * dx + dy * dy) < 100) {
            if (s_orbs[i].shield_orb) {
                s_shield_ticks = 120U;
                Buzzer_PlayMelody(4U);
            } else {
                s_score += 25U;
                Buzzer_PlayTone(1500U, 30U);
            }
            if (s_score > g_settings.space_high_score) { g_settings.space_high_score = s_score; }
            LED_Pulse(LED_ID_GREEN, 60U);
            ST7735_FillCircle(s_orbs[i].prev_x, s_orbs[i].prev_y, 4, COLOR_BLACK);
            spawn_orb(i);
        }
    }
}

void AppSpace_Render(void)
{
    char buf[30];
    if (s_full_redraw) {
        ST7735_FillScreen(COLOR_BLACK);
        GFX_DrawAppTitleBar("SPACE EXPLORER");
        ST7735_DrawHLine(0, PLAY_TOP - 1, 160, COLOR_CYAN);
        GFX_DrawFooterBar("2/4/6/8:FLY", "C:PAUSE");
        s_full_redraw = false;
    }

    if (s_game_over) {
        if (!s_over_drawn) {
            GFX_DrawPanel(20, 34, 120, 64, COLOR_NAVY, COLOR_RED);
            ST7735_DrawString(38, 42, "SHIP DESTROYED", COLOR_RED, COLOR_NAVY, 1U);
            snprintf(buf, sizeof(buf), "SCORE: %u", s_score);
            ST7735_DrawString(42, 56, buf, COLOR_WHITE, COLOR_NAVY, 1U);
            snprintf(buf, sizeof(buf), "BEST : %u", g_settings.space_high_score);
            ST7735_DrawString(42, 68, buf, COLOR_YELLOW, COLOR_NAVY, 1U);
            ST7735_DrawString(30, 84, "5:RETRY  B:HOME", COLOR_CYAN, COLOR_NAVY, 1U);
            s_over_drawn = true;
        }
        return;
    }

    for (uint8_t i = 0U; i < MAX_STARS; i++) {
        ST7735_DrawPixel(s_stars[i].x, s_stars[i].y, COLOR_LIGHT_GRAY);
    }

    for (uint8_t i = 0U; i < MAX_ROCKS; i++) {
        if (s_rocks[i].prev_y >= PLAY_TOP) {
            ST7735_FillCircle(s_rocks[i].prev_x, s_rocks[i].prev_y, s_rocks[i].r + 1, COLOR_BLACK);
        }
        if (s_rocks[i].y >= PLAY_TOP + s_rocks[i].r) {
            ST7735_FillCircle(s_rocks[i].x, s_rocks[i].y, s_rocks[i].r, COLOR_GRAY);
            ST7735_DrawCircle(s_rocks[i].x, s_rocks[i].y, s_rocks[i].r, COLOR_ORANGE);
        }
    }

    for (uint8_t i = 0U; i < MAX_ORBS; i++) {
        if (s_orbs[i].prev_y >= PLAY_TOP) {
            ST7735_FillCircle(s_orbs[i].prev_x, s_orbs[i].prev_y, 4, COLOR_BLACK);
        }
        if (s_orbs[i].y >= PLAY_TOP + 3) {
            ST7735_FillCircle(s_orbs[i].x, s_orbs[i].y, 3, s_orbs[i].shield_orb ? COLOR_CYAN : COLOR_GREEN);
        }
    }

    /* Erase old ship and draw new ship */
    ST7735_FillRect(s_prev_sx - 9, s_prev_sy - 9, 19, 19, COLOR_BLACK);
    ST7735_FillTriangle(s_ship_x, s_ship_y - 7, s_ship_x - 6, s_ship_y + 5, s_ship_x + 6, s_ship_y + 5, COLOR_CYAN);
    ST7735_FillRect(s_ship_x - 2, s_ship_y + 5, 4, 3, COLOR_ORANGE);
    if (s_shield_ticks > 0U) {
        ST7735_DrawCircle(s_ship_x, s_ship_y, 8, COLOR_YELLOW);
    }
    s_prev_sx = s_ship_x;
    s_prev_sy = s_ship_y;

    snprintf(buf, sizeof(buf), "S:%-4u L:%u SHD:%s", s_score, s_lives, (s_shield_ticks > 0U) ? "ON " : "OFF");
    ST7735_DrawString(4, 15, buf, COLOR_YELLOW, COLOR_BLACK, 1U);
}

void AppSpace_Exit(void)
{
    LED_RestoreDefault(false);
}
