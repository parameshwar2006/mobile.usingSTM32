/**
  ******************************************************************************
  * @file    app_snake.c
  * @brief   Classic Snake Game (20x13 Grid, Growth, High Score, Partial Redraw).
  ******************************************************************************
  */

#include "app_snake.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include <stdio.h>

#define GRID_W       20
#define GRID_H       13
#define CELL_PX      7
#define ORIGIN_X     10
#define ORIGIN_Y     23
#define MAX_SNAKE    (GRID_W * GRID_H)

typedef struct {
    int8_t x;
    int8_t y;
} Point2D_t;

static Point2D_t s_body[MAX_SNAKE];
static uint16_t  s_len;
static int8_t    s_dx;
static int8_t    s_dy;
static int8_t    s_next_dx;
static int8_t    s_next_dy;
static Point2D_t s_food;
static Point2D_t s_erased_tail;
static bool      s_tail_erased_needed;
static uint16_t  s_score;
static uint32_t  s_rng;
static uint32_t  s_last_step;
static bool      s_game_over;
static bool      s_over_drawn;
static bool      s_full_redraw;

static uint32_t next_rng(void)
{
    s_rng = s_rng * 1664525UL + 1013904223UL;
    return s_rng;
}

static bool point_on_snake(int8_t x, int8_t y)
{
    for (uint16_t i = 0U; i < s_len; i++) {
        if (s_body[i].x == x && s_body[i].y == y) {
            return true;
        }
    }
    return false;
}

static void spawn_food(void)
{
    for (uint16_t tries = 0U; tries < 256U; tries++) {
        int8_t fx = (int8_t)(next_rng() % GRID_W);
        int8_t fy = (int8_t)(next_rng() % GRID_H);
        if (!point_on_snake(fx, fy)) {
            s_food.x = fx;
            s_food.y = fy;
            return;
        }
    }
    s_food.x = 0;
    s_food.y = 0;
}

void AppSnake_Init(void) {}

void AppSnake_Enter(void)
{
    s_rng = HAL_GetTick() ^ 0x55AA3311UL;
    s_len = 4U;
    for (uint16_t i = 0U; i < s_len; i++) {
        s_body[i].x = (int8_t)(8 - (int8_t)i);
        s_body[i].y = 6;
    }
    s_dx = 1; s_dy = 0;
    s_next_dx = 1; s_next_dy = 0;
    s_score = 0U;
    s_tail_erased_needed = false;
    s_game_over   = false;
    s_over_drawn  = false;
    s_full_redraw = true;
    s_last_step   = HAL_GetTick();
    spawn_food();
}

void AppSnake_HandleInput(const InputEvent_t *evt)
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
            AppSnake_Enter();
        } else if (evt->type == INPUT_BACK) {
            AppManager_ReturnHome();
        }
        return;
    }

    switch (evt->type) {
        case INPUT_UP:
            if (s_dy != 1) { s_next_dx = 0; s_next_dy = -1; }
            break;
        case INPUT_DOWN:
            if (s_dy != -1) { s_next_dx = 0; s_next_dy = 1; }
            break;
        case INPUT_LEFT:
            if (s_dx != 1) { s_next_dx = -1; s_next_dy = 0; }
            break;
        case INPUT_RIGHT:
            if (s_dx != -1) { s_next_dx = 1; s_next_dy = 0; }
            break;
        case INPUT_SELECT:
            /* Rotate 90 degrees clockwise for 1-button / touch play */
            s_next_dx = (int8_t)(-s_dy);
            s_next_dy = s_dx;
            break;
        case INPUT_BACK:
            AppManager_ReturnHome();
            break;
        default:
            break;
    }
}

void AppSnake_Update(void)
{
    if (s_game_over) {
        return;
    }

    uint32_t interval = 170U - (uint32_t)g_settings.difficulty * 35U;
    uint32_t speed_up = s_score / 2U;
    if (speed_up > 50U) { speed_up = 50U; }
    if (interval > speed_up + 65U) { interval -= speed_up; } else { interval = 65U; }

    uint32_t now = HAL_GetTick();
    if ((now - s_last_step) < interval) {
        return;
    }
    s_last_step = now;

    s_dx = s_next_dx;
    s_dy = s_next_dy;

    int8_t nx = (int8_t)(s_body[0].x + s_dx);
    int8_t ny = (int8_t)(s_body[0].y + s_dy);

    if (nx < 0 || nx >= GRID_W || ny < 0 || ny >= GRID_H || point_on_snake(nx, ny)) {
        s_game_over  = true;
        s_over_drawn = false;
        Buzzer_PlayError();
        LED_Set(LED_ID_RED, true);
        LED_Set(LED_ID_BLUE, false);
        return;
    }

    bool ate = (nx == s_food.x && ny == s_food.y);
    s_erased_tail = s_body[s_len - 1U];
    s_tail_erased_needed = !ate;

    if (ate && s_len < MAX_SNAKE) {
        s_len++;
    }
    for (uint16_t i = s_len - 1U; i > 0U; i--) {
        s_body[i] = s_body[i - 1U];
    }
    s_body[0].x = nx;
    s_body[0].y = ny;

    if (ate) {
        s_score += 10U;
        if (s_score > g_settings.snake_high_score) {
            g_settings.snake_high_score = s_score;
        }
        Buzzer_PlayTone(1350U, 35U);
        LED_Pulse(LED_ID_GREEN, 60U);
        spawn_food();
    }
}

static void draw_cell(int8_t gx, int8_t gy, uint16_t color)
{
    ST7735_FillRect((int16_t)(ORIGIN_X + gx * CELL_PX + 1),
                    (int16_t)(ORIGIN_Y + gy * CELL_PX + 1),
                    CELL_PX - 1, CELL_PX - 1, color);
}

void AppSnake_Render(void)
{
    char hud[30];
    if (s_full_redraw) {
        ST7735_FillScreen(COLOR_DARK_NAVY);
        GFX_DrawAppTitleBar("SNAKE GAME");
        ST7735_DrawRect(ORIGIN_X - 1, ORIGIN_Y - 1, GRID_W * CELL_PX + 2, GRID_H * CELL_PX + 2, COLOR_CYAN);
        ST7735_FillRect(ORIGIN_X, ORIGIN_Y, GRID_W * CELL_PX, GRID_H * CELL_PX, COLOR_BLACK);
        for (uint16_t i = 0U; i < s_len; i++) {
            draw_cell(s_body[i].x, s_body[i].y, (i == 0U) ? COLOR_LIME : COLOR_GREEN);
        }
        draw_cell(s_food.x, s_food.y, COLOR_RED);
        GFX_DrawFooterBar("2/4/6/8:MOVE", "C:PAUSE");
        s_full_redraw = false;
    }

    if (s_game_over) {
        if (!s_over_drawn) {
            GFX_DrawPanel(24, 34, 112, 66, COLOR_NAVY, COLOR_RED);
            ST7735_DrawString(48, 42, "GAME OVER", COLOR_RED, COLOR_NAVY, 1U);
            snprintf(hud, sizeof(hud), "SCORE: %u", s_score);
            ST7735_DrawString(40, 56, hud, COLOR_WHITE, COLOR_NAVY, 1U);
            snprintf(hud, sizeof(hud), "BEST : %u", g_settings.snake_high_score);
            ST7735_DrawString(40, 68, hud, COLOR_YELLOW, COLOR_NAVY, 1U);
            ST7735_DrawString(32, 84, "5:RETRY B:HOME", COLOR_CYAN, COLOR_NAVY, 1U);
            s_over_drawn = true;
        }
        return;
    }

    if (s_tail_erased_needed) {
        draw_cell(s_erased_tail.x, s_erased_tail.y, COLOR_BLACK);
        s_tail_erased_needed = false;
    }
    if (s_len > 1U) {
        draw_cell(s_body[1].x, s_body[1].y, COLOR_GREEN);
    }
    draw_cell(s_body[0].x, s_body[0].y, COLOR_LIME);
    draw_cell(s_food.x, s_food.y, COLOR_RED);

    snprintf(hud, sizeof(hud), "SCR:%-4u HI:%-4u", s_score, g_settings.snake_high_score);
    ST7735_DrawString(10, 15, hud, COLOR_YELLOW, COLOR_DARK_NAVY, 1U);
}

void AppSnake_Exit(void)
{
    LED_RestoreDefault(false);
}
