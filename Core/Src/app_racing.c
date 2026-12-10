/**
  ******************************************************************************
  * @file    app_racing.c
  * @brief   Turbo Racing 3D (Curved Road, Mountains, Trees, Speedometer, Levels).
  ******************************************************************************
  */

#include "app_racing.h"
#include "app_manager.h"
#include "keypad.h"
#include "buttons.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include <stdio.h>

#define HORIZON_Y       32
#define ROAD_BOTTOM_Y   115
#define ROAD_HEIGHT     (ROAD_BOTTOM_Y - HORIZON_Y)
#define MAX_ENEMIES     3U

typedef struct {
    bool     active;
    int16_t  lane;
    int16_t  z_q8;
    uint16_t color;
} EnemyCar_t;

static int16_t    s_player_x;
static uint16_t   s_speed;
static uint16_t   s_score;
static uint8_t    s_level;
static int16_t    s_curve;
static int16_t    s_curve_target;
static uint32_t   s_curve_tick;
static uint32_t   s_stripe_phase;
static uint32_t   s_rng;
static uint32_t   s_last_tick;
static uint32_t   s_last_hum;
static uint8_t    s_last_pot;
static bool       s_game_over;
static bool       s_over_drawn;
static bool       s_full_redraw;
static EnemyCar_t s_enemies[MAX_ENEMIES];

static uint32_t next_rand(void)
{
    s_rng = s_rng * 1664525UL + 1013904223UL;
    return s_rng;
}

static int16_t road_center_at(int16_t y)
{
    int16_t dy = (int16_t)(ROAD_BOTTOM_Y - y);
    /* Quadratic perspective curve shift from bottom (0) to horizon (s_curve) */
    int32_t shift = ((int32_t)s_curve * dy * dy) / ((int32_t)ROAD_HEIGHT * ROAD_HEIGHT);
    return (int16_t)(80 + shift);
}

static void spawn_enemy(uint8_t idx, int16_t initial_z)
{
    static const uint16_t colors[4] = { COLOR_YELLOW, COLOR_CYAN, COLOR_GREEN, COLOR_MAGENTA };
    s_enemies[idx].active = true;
    s_enemies[idx].lane   = (int16_t)((next_rand() % 3U) - 1);
    s_enemies[idx].z_q8   = (int16_t)(initial_z << 8);
    s_enemies[idx].color  = colors[next_rand() % 4U];
}

void AppRacing_Init(void) {}

void AppRacing_Enter(void)
{
    s_rng          = HAL_GetTick() ^ 0xA55A1234UL;
    s_player_x     = 0;
    s_speed        = (uint16_t)(4U + g_settings.difficulty * 2U);
    s_score        = 0U;
    s_level        = 1U;
    s_curve        = 0;
    s_curve_target = 0;
    s_curve_tick   = HAL_GetTick();
    s_stripe_phase = 0U;
    s_last_tick    = HAL_GetTick();
    s_last_hum     = 0U;
    s_last_pot     = (uint8_t)Pot_ReadPercent();
    s_game_over    = false;
    s_over_drawn   = false;
    s_full_redraw  = true;

    for (uint8_t i = 0U; i < MAX_ENEMIES; i++) {
        spawn_enemy(i, (int16_t)(i * 28));
    }
}

void AppRacing_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }
    if (evt->type == INPUT_PAUSE) {
        s_full_redraw = true;
        return;
    }
    if (s_game_over) {
        if (evt->type == INPUT_SELECT) {
            Buzzer_PlaySelect();
            AppRacing_Enter();
        } else if (evt->type == INPUT_BACK) {
            AppManager_ReturnHome();
        }
        return;
    }
    if (evt->type == INPUT_BACK) {
        AppManager_ReturnHome();
    }
}

void AppRacing_Update(void)
{
    if (s_game_over) { return; }

    uint32_t now = HAL_GetTick();
    if ((now - s_last_tick) < 30U) { return; }
    s_last_tick = now;

    uint8_t pot = 0U;
    if (Pot_PollChanged(&s_last_pot, 2U, &pot)) {
        s_player_x = (int16_t)(-46 + ((int16_t)pot * 92) / 100);
    }
    if (InputManager_IsLeftHeld() || Buttons_IsPressed(BTN_ID_UP))    { s_player_x -= 4; }
    if (InputManager_IsRightHeld() || Buttons_IsPressed(BTN_ID_DOWN)) { s_player_x += 4; }

    /* Curve drift pushes car slightly */
    s_player_x -= (int16_t)(s_curve / 16);
    if (s_player_x < -46) { s_player_x = -46; }
    if (s_player_x > 46)  { s_player_x = 46; }

    if (Keypad_IsPressed('2')) {
        if (s_speed < 12U) { s_speed++; }
        LED_Pulse(LED_ID_GREEN, 50U);
    } else if (Keypad_IsPressed('8')) {
        if (s_speed > 2U) { s_speed--; }
        LED_Pulse(LED_ID_YELLOW, 50U);
    }

    /* Dynamic curved road sections */
    if ((now - s_curve_tick) >= 2400U) {
        s_curve_tick = now;
        int16_t c_opts[5] = { -22, -12, 0, 12, 22 };
        s_curve_target = c_opts[next_rand() % 5U];
    }
    if (s_curve < s_curve_target)      { s_curve++; }
    else if (s_curve > s_curve_target) { s_curve--; }

    s_stripe_phase += s_speed;
    s_score += (uint16_t)(s_speed / 2U);
    if (s_score > g_settings.racing_high_score) {
        g_settings.racing_high_score = s_score;
    }

    uint8_t new_lvl = (uint8_t)(1U + s_score / 500U);
    if (new_lvl > 9U) { new_lvl = 9U; }
    if (new_lvl > s_level) {
        s_level = new_lvl;
        Buzzer_PlayMelody(3U);
        LED_Pulse(LED_ID_GREEN, 180U);
    }

    /* Subtle non-blocking engine hum pulse every 140 ms when no melody active */
    if (!Buzzer_IsPlaying() && (now - s_last_hum) >= 140U) {
        s_last_hum = now;
        Buzzer_PlayTone((uint16_t)(110U + s_speed * 22U), 28U);
    }

    uint16_t level_boost = (uint16_t)(s_level - 1U);
    if (level_boost > 5U) { level_boost = 5U; }

    for (uint8_t i = 0U; i < MAX_ENEMIES; i++) {
        if (!s_enemies[i].active) { continue; }
        int16_t step = (int16_t)((s_speed + level_boost) * 30);
        s_enemies[i].z_q8 += step;

        int16_t ey = (int16_t)(HORIZON_Y + (s_enemies[i].z_q8 >> 8));
        if (ey >= 92 && ey <= 112) {
            int16_t half_road = (int16_t)(16 + ((ey - HORIZON_Y) * 44) / ROAD_HEIGHT);
            int16_t ex = (int16_t)(road_center_at(ey) + (s_enemies[i].lane * half_road * 56) / 100);
            int16_t px = (int16_t)(80 + s_player_x);
            int16_t dx = (ex > px) ? (ex - px) : (px - ex);
            if (dx < 15) {
                s_game_over  = true;
                s_over_drawn = false;
                Buzzer_PlayError();
                LED_Set(LED_ID_RED, true);
                LED_Set(LED_ID_BLUE, false);
                return;
            }
        }
        if (ey > ROAD_BOTTOM_Y) {
            spawn_enemy(i, 0);
        }
    }
}

static void draw_car(int16_t cx, int16_t cy, int16_t w, int16_t h, uint16_t body)
{
    int16_t x = (int16_t)(cx - w / 2);
    int16_t y = (int16_t)(cy - h / 2);
    ST7735_FillRect(x, y, w, h, body);
    ST7735_FillRect(x + 2, y + 2, (w > 4) ? (w - 4) : 1, (h > 6) ? (h / 3) : 2, COLOR_CYAN);
    ST7735_FillRect(x - 1, y + 1, 2, 3, COLOR_BLACK);
    ST7735_FillRect(x + w - 1, y + 1, 2, 3, COLOR_BLACK);
    ST7735_FillRect(x - 1, y + h - 4, 2, 3, COLOR_BLACK);
    ST7735_FillRect(x + w - 1, y + h - 4, 2, 3, COLOR_BLACK);
}

void AppRacing_Render(void)
{
    if (s_full_redraw) {
        ST7735_FillScreen(COLOR_DARK_NAVY);
        GFX_DrawAppTitleBar("TURBO RACING 3D");
        GFX_DrawGradientBanner(0, 14, 160, HORIZON_Y - 14, RGB565(12, 36, 92), RGB565(40, 100, 170));
        ST7735_FillTriangle(6, HORIZON_Y, 34, 20, 62, HORIZON_Y, RGB565(36, 72, 68));
        ST7735_FillTriangle(74, HORIZON_Y, 108, 19, 144, HORIZON_Y, RGB565(48, 84, 78));
        GFX_DrawFooterBar("4/6:STR 2/8:SPD", "C:PAUSE");
        s_full_redraw = false;
    }

    if (s_game_over) {
        if (!s_over_drawn) {
            GFX_DrawPanel(18, 34, 124, 68, COLOR_NAVY, COLOR_RED);
            ST7735_DrawString(48, 41, "CRASHED!", COLOR_RED, COLOR_NAVY, 1U);
            char buf[24];
            snprintf(buf, sizeof(buf), "SCORE: %u (L%u)", s_score, s_level);
            ST7735_DrawString(28, 55, buf, COLOR_WHITE, COLOR_NAVY, 1U);
            snprintf(buf, sizeof(buf), "BEST : %u", g_settings.racing_high_score);
            ST7735_DrawString(28, 67, buf, COLOR_YELLOW, COLOR_NAVY, 1U);
            ST7735_DrawString(30, 84, "5:RETRY  B:HOME", COLOR_CYAN, COLOR_NAVY, 1U);
            s_over_drawn = true;
        }
        return;
    }

    for (int16_t y = HORIZON_Y; y < ROAD_BOTTOM_Y; y += 3) {
        int16_t dy = (int16_t)(y - HORIZON_Y);
        int16_t half_road = (int16_t)(16 + (dy * 44) / ROAD_HEIGHT);
        int16_t cx = road_center_at(y);
        int16_t left_edge  = (int16_t)(cx - half_road);
        int16_t right_edge = (int16_t)(cx + half_road);
        if (left_edge < 4) { left_edge = 4; }
        if (right_edge > 156) { right_edge = 156; }

        uint32_t band = ((uint32_t)(dy + (int16_t)(s_stripe_phase >> 1)) / 8U) & 1U;
        uint16_t grass = band ? RGB565(16, 120, 32) : RGB565(20, 148, 40);
        uint16_t curb  = band ? COLOR_RED : COLOR_WHITE;

        ST7735_FillRect(0, y, left_edge - 2, 3, grass);
        ST7735_FillRect(left_edge - 2, y, 2, 3, curb);
        ST7735_FillRect(left_edge, y, right_edge - left_edge, 3, COLOR_DARK_GRAY);
        ST7735_FillRect(right_edge, y, 2, 3, curb);
        ST7735_FillRect(right_edge + 2, y, 160 - (right_edge + 2), 3, grass);

        if (band) {
            ST7735_FillRect(cx - 1, y, 2, 3, COLOR_YELLOW);
        }
        /* Roadside scrolling pine trees */
        if (((dy + (int16_t)(s_stripe_phase >> 1)) % 24) < 3 && dy > 10) {
            if (left_edge > 14) {
                ST7735_FillRect(left_edge - 10, y - 3, 5, 6, RGB565(0, 72, 20));
            }
            if (right_edge < 144) {
                ST7735_FillRect(right_edge + 6, y - 3, 5, 6, RGB565(0, 72, 20));
            }
        }
    }

    for (uint8_t i = 0U; i < MAX_ENEMIES; i++) {
        if (!s_enemies[i].active) { continue; }
        int16_t ey = (int16_t)(HORIZON_Y + (s_enemies[i].z_q8 >> 8));
        if (ey < HORIZON_Y + 4 || ey > ROAD_BOTTOM_Y - 4) { continue; }
        int16_t dy = (int16_t)(ey - HORIZON_Y);
        int16_t half_road = (int16_t)(16 + (dy * 44) / ROAD_HEIGHT);
        int16_t ex = (int16_t)(road_center_at(ey) + (s_enemies[i].lane * half_road * 56) / 100);
        int16_t cw = (int16_t)(6 + (dy * 10) / ROAD_HEIGHT);
        int16_t ch = (int16_t)(6 + (dy * 12) / ROAD_HEIGHT);
        draw_car(ex, ey, cw, ch, s_enemies[i].color);
    }

    draw_car((int16_t)(80 + s_player_x), 103, 16, 18, COLOR_RED);

    /* HUD + Speedometer bar */
    char hud[28];
    snprintf(hud, sizeof(hud), "S:%-4u L%u %3ukm", s_score, s_level, s_speed * 18U);
    ST7735_DrawString(4, 15, hud, COLOR_WHITE, RGB565(12, 36, 92), 1U);
    GFX_DrawProgressBar(110, 16, 46, 6, (uint8_t)((s_speed * 100U) / 12U), COLOR_GREEN, COLOR_BLACK);
}

void AppRacing_Exit(void)
{
    Buzzer_Stop();
    LED_RestoreDefault(false);
}
