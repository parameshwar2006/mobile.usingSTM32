/**
  ******************************************************************************
  * @file    app_flappy.c
  * @brief   Flappy Wing Arcade Game (Gravity, Obstacles, High Score, Pause).
  ******************************************************************************
  */

#include "app_flappy.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include <stdio.h>

#define SKY_TOP      23
#define GROUND_Y     110
#define PIPE_COUNT   3U
#define PIPE_W       14
#define BIRD_X       34

typedef struct {
    int16_t x, prev_x;
    int16_t gap_y;
    bool    scored;
} Pipe_t;

static int16_t  s_bird_y_q4; /* Fixed-point Q4 */
static int16_t  s_bird_vy_q4;
static int16_t  s_prev_by;
static Pipe_t   s_pipes[PIPE_COUNT];
static uint16_t s_score;
static uint32_t s_rng;
static uint32_t s_last_tick;
static bool     s_game_over;
static bool     s_over_drawn;
static bool     s_full_redraw;

static uint32_t next_rng(void)
{
    s_rng = s_rng * 1664525UL + 1013904223UL;
    return s_rng;
}

static void reset_pipe(uint8_t idx, int16_t x_pos)
{
    s_pipes[idx].x      = x_pos;
    s_pipes[idx].prev_x = x_pos;
    s_pipes[idx].gap_y  = (int16_t)(42 + (next_rng() % 42U));
    s_pipes[idx].scored = false;
}

void AppFlappy_Init(void) {}

void AppFlappy_Enter(void)
{
    s_rng         = HAL_GetTick() ^ 0x19283746UL;
    s_bird_y_q4   = (60 << 4);
    s_bird_vy_q4  = 0;
    s_prev_by     = 60;
    s_score       = 0U;
    s_game_over   = false;
    s_over_drawn  = false;
    s_full_redraw = true;
    s_last_tick   = HAL_GetTick();

    for (uint8_t i = 0U; i < PIPE_COUNT; i++) {
        reset_pipe(i, (int16_t)(110 + i * 56));
    }
}

static void flap_now(void)
{
    s_bird_vy_q4 = -36;
    Buzzer_PlayTone(1150U, 22U);
    LED_Pulse(LED_ID_YELLOW, 35U);
}

void AppFlappy_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }
    if (evt->type == INPUT_PAUSE) {
        s_full_redraw = true;
        return;
    }
    if (s_game_over) {
        if (evt->type == INPUT_SELECT) {
            Buzzer_PlaySelect();
            AppFlappy_Enter();
        } else if (evt->type == INPUT_BACK) {
            AppManager_ReturnHome();
        }
        return;
    }

    if (evt->type == INPUT_SELECT || evt->type == INPUT_UP ||
        evt->type == INPUT_LEFT || evt->type == INPUT_RIGHT || evt->type == INPUT_ACTION) {
        flap_now();
    } else if (evt->type == INPUT_BACK) {
        AppManager_ReturnHome();
    }
}

void AppFlappy_Update(void)
{
    if (s_game_over) { return; }
    uint32_t now = HAL_GetTick();
    if ((now - s_last_tick) < 30U) { return; }
    s_last_tick = now;

    s_bird_vy_q4 += 4;
    if (s_bird_vy_q4 > 48) { s_bird_vy_q4 = 48; }
    s_bird_y_q4 += s_bird_vy_q4;

    int16_t by = (int16_t)(s_bird_y_q4 >> 4);
    if (by < SKY_TOP + 5) { by = SKY_TOP + 5; s_bird_y_q4 = (by << 4); }
    if (by >= GROUND_Y - 5) {
        s_game_over  = true;
        s_over_drawn = false;
        Buzzer_PlayError();
        LED_Set(LED_ID_RED, true);
        return;
    }

    int16_t gap_half = (int16_t)(19 - g_settings.difficulty * 2);
    int16_t pipe_spd = (int16_t)(2 + (g_settings.difficulty > 1U ? 1 : 0));

    for (uint8_t i = 0U; i < PIPE_COUNT; i++) {
        s_pipes[i].prev_x = s_pipes[i].x;
        s_pipes[i].x -= pipe_spd;

        if (!s_pipes[i].scored && s_pipes[i].x + PIPE_W < BIRD_X) {
            s_pipes[i].scored = true;
            s_score++;
            if (s_score > g_settings.flappy_high_score) {
                g_settings.flappy_high_score = s_score;
            }
            Buzzer_PlayTone(1500U, 25U);
            LED_Pulse(LED_ID_GREEN, 50U);
        }

        if (BIRD_X + 4 >= s_pipes[i].x && BIRD_X - 4 <= s_pipes[i].x + PIPE_W) {
            if (by - 4 <= s_pipes[i].gap_y - gap_half || by + 4 >= s_pipes[i].gap_y + gap_half) {
                s_game_over  = true;
                s_over_drawn = false;
                Buzzer_PlayError();
                LED_Set(LED_ID_RED, true);
                return;
            }
        }

        if (s_pipes[i].x + PIPE_W < 0) {
            /* Clear leftover strip before respawn */
            ST7735_FillRect(0, SKY_TOP, PIPE_W + 4, GROUND_Y - SKY_TOP, RGB565(28, 120, 200));
            reset_pipe(i, 162);
        }
    }
}

void AppFlappy_Render(void)
{
    const uint16_t sky = RGB565(28, 120, 200);
    char buf[28];

    if (s_full_redraw) {
        ST7735_FillScreen(sky);
        GFX_DrawAppTitleBar("FLAPPY WING");
        ST7735_FillRect(0, 14, 160, SKY_TOP - 14, COLOR_NAVY);
        ST7735_FillRect(0, GROUND_Y, 160, 6, RGB565(96, 200, 48));
        GFX_DrawFooterBar("5/SEL/TCH:FLAP", "C:PAUSE");
        s_full_redraw = false;
    }

    if (s_game_over) {
        if (!s_over_drawn) {
            GFX_DrawPanel(22, 34, 116, 64, COLOR_NAVY, COLOR_RED);
            ST7735_DrawString(48, 42, "GAME OVER", COLOR_RED, COLOR_NAVY, 1U);
            snprintf(buf, sizeof(buf), "SCORE: %u", s_score);
            ST7735_DrawString(42, 56, buf, COLOR_WHITE, COLOR_NAVY, 1U);
            snprintf(buf, sizeof(buf), "BEST : %u", g_settings.flappy_high_score);
            ST7735_DrawString(42, 68, buf, COLOR_YELLOW, COLOR_NAVY, 1U);
            ST7735_DrawString(30, 84, "5:RETRY  B:HOME", COLOR_CYAN, COLOR_NAVY, 1U);
            s_over_drawn = true;
        }
        return;
    }

    int16_t gap_half = (int16_t)(19 - g_settings.difficulty * 2);
    for (uint8_t i = 0U; i < PIPE_COUNT; i++) {
        /* Erase trailing right strip of moved pipe */
        if (s_pipes[i].prev_x > s_pipes[i].x) {
            int16_t rx = (int16_t)(s_pipes[i].x + PIPE_W);
            int16_t rw = (int16_t)(s_pipes[i].prev_x - s_pipes[i].x);
            ST7735_FillRect(rx, SKY_TOP, rw, GROUND_Y - SKY_TOP, sky);
        }
        int16_t top_h = (int16_t)(s_pipes[i].gap_y - gap_half - SKY_TOP);
        int16_t bot_y = (int16_t)(s_pipes[i].gap_y + gap_half);
        int16_t bot_h = (int16_t)(GROUND_Y - bot_y);
        if (top_h > 0) {
            ST7735_FillRect(s_pipes[i].x, SKY_TOP, PIPE_W, top_h, COLOR_GREEN);
        }
        if (bot_h > 0) {
            ST7735_FillRect(s_pipes[i].x, bot_y, PIPE_W, bot_h, COLOR_GREEN);
        }
    }

    int16_t by = (int16_t)(s_bird_y_q4 >> 4);
    ST7735_FillRect(BIRD_X - 6, s_prev_by - 6, 14, 13, sky);
    ST7735_FillCircle(BIRD_X, by, 5, COLOR_YELLOW);
    ST7735_FillRect(BIRD_X + 4, by - 1, 4, 3, COLOR_ORANGE);
    ST7735_DrawPixel(BIRD_X + 2, by - 2, COLOR_BLACK);
    s_prev_by = by;

    snprintf(buf, sizeof(buf), "SCR:%-3u  HI:%-3u", s_score, g_settings.flappy_high_score);
    ST7735_DrawString(10, 15, buf, COLOR_YELLOW, COLOR_NAVY, 1U);
}

void AppFlappy_Exit(void)
{
    LED_RestoreDefault(false);
}
