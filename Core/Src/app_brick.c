/**
  ******************************************************************************
  * @file    app_brick.c
  * @brief   Multi-Level Brick Breaker Game (4x8 Bricks, Lives, LED/Buzzer FX).
  ******************************************************************************
  */

#include "app_brick.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include <stdio.h>

#define BRICK_ROWS   4U
#define BRICK_COLS   8U
#define BRICK_W      18
#define BRICK_H      7
#define BRICK_TOP    25
#define BRICK_LEFT   8
#define PADDLE_Y     109
#define PADDLE_W     30
#define PADDLE_H     4

static uint8_t  s_bricks[BRICK_ROWS][BRICK_COLS];
static int16_t  s_pad_x, s_prev_pad_x;
static int16_t  s_bx, s_by, s_prev_bx, s_prev_by;
static int16_t  s_vx, s_vy;
static uint16_t s_score;
static uint8_t  s_lives;
static uint8_t  s_level;
static uint16_t s_bricks_left;
static uint32_t s_last_tick;
static uint8_t  s_last_pot;
static bool     s_game_over;
static bool     s_over_drawn;
static bool     s_full_redraw;

static const uint16_t s_row_colors[BRICK_ROWS] = {
    COLOR_RED, COLOR_ORANGE, COLOR_YELLOW, COLOR_GREEN
};

static void load_level(uint8_t lvl)
{
    s_bricks_left = BRICK_ROWS * BRICK_COLS;
    for (uint8_t r = 0U; r < BRICK_ROWS; r++) {
        for (uint8_t c = 0U; c < BRICK_COLS; c++) {
            s_bricks[r][c] = 1U;
        }
    }
    s_pad_x = 65;
    s_bx    = 80;
    s_by    = 96;
    int16_t spd = (int16_t)(2 + (lvl > 2U ? 2 : lvl) + g_settings.difficulty);
    s_vx = spd;
    s_vy = -spd;
    s_full_redraw = true;
}

void AppBrick_Init(void) {}

void AppBrick_Enter(void)
{
    s_score = 0U;
    s_lives = 3U;
    s_level = 1U;
    s_game_over  = false;
    s_over_drawn = false;
    load_level(s_level);
    s_prev_pad_x = s_pad_x;
    s_prev_bx    = s_bx;
    s_prev_by    = s_by;
    s_last_tick  = HAL_GetTick();
    s_last_pot   = (uint8_t)Pot_ReadPercent();
}

void AppBrick_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) {
        return;
    }
    if (evt->type == INPUT_PAUSE) {
        s_full_redraw = true;
        return;
    }
    if (s_game_over) {
        if (evt->type == INPUT_SELECT) {
            Buzzer_PlaySelect();
            AppBrick_Enter();
        } else if (evt->type == INPUT_BACK) {
            AppManager_ReturnHome();
        }
        return;
    }
    if (evt->type == INPUT_BACK) {
        AppManager_ReturnHome();
    }
}

void AppBrick_Update(void)
{
    if (s_game_over) {
        return;
    }
    uint32_t now = HAL_GetTick();
    if ((now - s_last_tick) < 25U) {
        return;
    }
    s_last_tick = now;

    uint8_t pot = 0U;
    if (Pot_PollChanged(&s_last_pot, 2U, &pot)) {
        s_pad_x = (int16_t)(2 + ((int16_t)pot * (156 - PADDLE_W)) / 100);
    }
    if (InputManager_IsLeftHeld() || InputManager_IsUpHeld())    { s_pad_x -= 5; }
    if (InputManager_IsRightHeld() || InputManager_IsDownHeld()) { s_pad_x += 5; }
    if (s_pad_x < 2) { s_pad_x = 2; }
    if (s_pad_x > 158 - PADDLE_W) { s_pad_x = 158 - PADDLE_W; }

    s_bx += s_vx;
    s_by += s_vy;

    if (s_bx <= 3)   { s_bx = 3;   s_vx = -s_vx; Buzzer_PlayTone(800U, 12U); }
    if (s_bx >= 156) { s_bx = 156; s_vx = -s_vx; Buzzer_PlayTone(800U, 12U); }
    if (s_by <= 24)  { s_by = 24;  s_vy = -s_vy; Buzzer_PlayTone(950U, 12U); }

    /* Paddle collision */
    if (s_vy > 0 && s_by >= PADDLE_Y - 2 && s_by <= PADDLE_Y + 3) {
        if (s_bx >= s_pad_x - 2 && s_bx <= s_pad_x + PADDLE_W + 2) {
            s_by = PADDLE_Y - 3;
            s_vy = -s_vy;
            int16_t offset = (int16_t)(s_bx - (s_pad_x + PADDLE_W / 2));
            s_vx = (offset / 4);
            if (s_vx == 0) { s_vx = 1; }
            Buzzer_PlayTone(1300U, 20U);
        }
    }

    /* Brick collision */
    for (uint8_t r = 0U; r < BRICK_ROWS; r++) {
        for (uint8_t c = 0U; c < BRICK_COLS; c++) {
            if (!s_bricks[r][c]) { continue; }
            int16_t x0 = (int16_t)(BRICK_LEFT + c * BRICK_W);
            int16_t y0 = (int16_t)(BRICK_TOP + r * BRICK_H);
            if (s_bx + 2 >= x0 && s_bx - 2 <= x0 + BRICK_W - 2 &&
                s_by + 2 >= y0 && s_by - 2 <= y0 + BRICK_H - 2) {
                s_bricks[r][c] = 0U;
                ST7735_FillRect(x0, y0, BRICK_W - 1, BRICK_H - 1, COLOR_BLACK);
                s_vy = -s_vy;
                s_bricks_left--;
                s_score += (uint16_t)((BRICK_ROWS - r) * 10U);
                if (s_score > g_settings.brick_high_score) {
                    g_settings.brick_high_score = s_score;
                }
                Buzzer_PlayTone((uint16_t)(1000U + (BRICK_ROWS - r) * 250U), 25U);
                LED_Pulse(LED_ID_GREEN, 50U);
                goto brick_done;
            }
        }
    }
brick_done:

    if (s_bricks_left == 0U) {
        s_level++;
        Buzzer_PlaySuccess();
        load_level(s_level);
        return;
    }

    if (s_by > 114) {
        if (s_lives > 1U) {
            s_lives--;
            Buzzer_PlayTone(300U, 100U);
            LED_Pulse(LED_ID_RED, 100U);
            s_bx = (int16_t)(s_pad_x + PADDLE_W / 2);
            s_by = 98;
            s_vy = -((s_vy < 0) ? -s_vy : s_vy);
        } else {
            s_lives      = 0U;
            s_game_over  = true;
            s_over_drawn = false;
            Buzzer_PlayError();
            LED_Set(LED_ID_RED, true);
        }
    }
}

void AppBrick_Render(void)
{
    char buf[30];
    if (s_full_redraw) {
        ST7735_FillScreen(COLOR_BLACK);
        GFX_DrawAppTitleBar("BRICK BREAKER");
        ST7735_DrawHLine(0, 23, 160, COLOR_CYAN);
        for (uint8_t r = 0U; r < BRICK_ROWS; r++) {
            for (uint8_t c = 0U; c < BRICK_COLS; c++) {
                if (s_bricks[r][c]) {
                    ST7735_FillRect((int16_t)(BRICK_LEFT + c * BRICK_W),
                                    (int16_t)(BRICK_TOP + r * BRICK_H),
                                    BRICK_W - 1, BRICK_H - 1, s_row_colors[r]);
                }
            }
        }
        GFX_DrawFooterBar("4/6/TCH:MOVE", "C:PAUSE");
        s_full_redraw = false;
    }

    if (s_game_over) {
        if (!s_over_drawn) {
            GFX_DrawPanel(24, 38, 112, 60, COLOR_NAVY, COLOR_RED);
            ST7735_DrawString(48, 46, "GAME OVER", COLOR_RED, COLOR_NAVY, 1U);
            snprintf(buf, sizeof(buf), "SCORE: %u", s_score);
            ST7735_DrawString(42, 60, buf, COLOR_WHITE, COLOR_NAVY, 1U);
            ST7735_DrawString(32, 78, "5:RETRY B:HOME", COLOR_CYAN, COLOR_NAVY, 1U);
            s_over_drawn = true;
        }
        return;
    }

    ST7735_FillRect(s_prev_bx - 2, s_prev_by - 2, 4, 4, COLOR_BLACK);
    if (s_prev_pad_x != s_pad_x) {
        ST7735_FillRect(s_prev_pad_x, PADDLE_Y, PADDLE_W, PADDLE_H, COLOR_BLACK);
    }

    ST7735_FillRect(s_pad_x, PADDLE_Y, PADDLE_W, PADDLE_H, COLOR_CYAN);
    ST7735_FillRect(s_bx - 2, s_by - 2, 4, 4, COLOR_WHITE);

    s_prev_pad_x = s_pad_x;
    s_prev_bx    = s_bx;
    s_prev_by    = s_by;

    snprintf(buf, sizeof(buf), "S:%-4u L:%u LV:%u", s_score, s_lives, s_level);
    ST7735_DrawString(6, 15, buf, COLOR_YELLOW, COLOR_BLACK, 1U);
}

void AppBrick_Exit(void)
{
    LED_RestoreDefault(false);
}
