/**
  ******************************************************************************
  * @file    app_pong.c
  * @brief   Two-Paddle Pong Game with AI Opponent (First to 7 Points).
  ******************************************************************************
  */

#include "app_pong.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include <stdio.h>

#define FIELD_TOP     24
#define FIELD_BOTTOM  115
#define PADDLE_H      20
#define PADDLE_W      4
#define PLAYER_X      8
#define AI_X          148
#define WIN_SCORE     7U

static int16_t  s_p_y, s_prev_p_y;
static int16_t  s_ai_y, s_prev_ai_y;
static int16_t  s_bx, s_by, s_prev_bx, s_prev_by;
static int16_t  s_vx, s_vy;
static uint8_t  s_p_score, s_ai_score;
static uint32_t s_last_tick;
static uint8_t  s_last_pot;
static bool     s_game_over;
static bool     s_over_drawn;
static bool     s_full_redraw;

static void reset_ball(int8_t dir)
{
    s_bx = 80;
    s_by = (FIELD_TOP + FIELD_BOTTOM) / 2;
    s_vx = (int16_t)(dir * (3 + g_settings.difficulty));
    s_vy = ((HAL_GetTick() & 1U) ? 2 : -2);
}

void AppPong_Init(void) {}

void AppPong_Enter(void)
{
    s_p_y  = 60; s_prev_p_y  = 60;
    s_ai_y = 60; s_prev_ai_y = 60;
    s_p_score  = 0U;
    s_ai_score = 0U;
    reset_ball(1);
    s_prev_bx = s_bx;
    s_prev_by = s_by;
    s_game_over   = false;
    s_over_drawn  = false;
    s_full_redraw = true;
    s_last_tick   = HAL_GetTick();
    s_last_pot    = (uint8_t)Pot_ReadPercent();
}

void AppPong_HandleInput(const InputEvent_t *evt)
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
            AppPong_Enter();
        } else if (evt->type == INPUT_BACK) {
            AppManager_ReturnHome();
        }
        return;
    }
    if (evt->type == INPUT_BACK) {
        AppManager_ReturnHome();
    }
}

void AppPong_Update(void)
{
    if (s_game_over) {
        return;
    }
    uint32_t now = HAL_GetTick();
    if ((now - s_last_tick) < 25U) {
        return;
    }
    s_last_tick = now;

    /* Player paddle via keypad 2/8, buttons UP/DOWN, touch, or PA0 pot */
    uint8_t pot = 0U;
    if (Pot_PollChanged(&s_last_pot, 2U, &pot)) {
        s_p_y = (int16_t)(FIELD_TOP + 1 + ((int16_t)pot * (FIELD_BOTTOM - PADDLE_H - FIELD_TOP - 1)) / 100);
    }
    if (InputManager_IsUpHeld() || InputManager_IsLeftHeld()) {
        s_p_y -= 4;
    }
    if (InputManager_IsDownHeld() || InputManager_IsRightHeld()) {
        s_p_y += 4;
    }
    if (s_p_y < FIELD_TOP + 1) { s_p_y = FIELD_TOP + 1; }
    if (s_p_y > FIELD_BOTTOM - PADDLE_H) { s_p_y = FIELD_BOTTOM - PADDLE_H; }

    /* AI paddle tracking */
    int16_t ai_speed = (int16_t)(2 + g_settings.difficulty);
    int16_t ai_center = (int16_t)(s_ai_y + PADDLE_H / 2);
    if (s_by > ai_center + 3)      { s_ai_y += ai_speed; }
    else if (s_by < ai_center - 3) { s_ai_y -= ai_speed; }
    if (s_ai_y < FIELD_TOP + 1) { s_ai_y = FIELD_TOP + 1; }
    if (s_ai_y > FIELD_BOTTOM - PADDLE_H) { s_ai_y = FIELD_BOTTOM - PADDLE_H; }

    s_bx += s_vx;
    s_by += s_vy;

    if (s_by <= FIELD_TOP + 3) {
        s_by = FIELD_TOP + 3;
        s_vy = -s_vy;
        Buzzer_PlayTone(900U, 15U);
    } else if (s_by >= FIELD_BOTTOM - 3) {
        s_by = FIELD_BOTTOM - 3;
        s_vy = -s_vy;
        Buzzer_PlayTone(900U, 15U);
    }

    /* Player paddle collision */
    if (s_vx < 0 && s_bx <= PLAYER_X + PADDLE_W + 2 && s_bx >= PLAYER_X) {
        if (s_by >= s_p_y - 2 && s_by <= s_p_y + PADDLE_H + 2) {
            s_bx = PLAYER_X + PADDLE_W + 3;
            s_vx = -s_vx;
            int16_t hit = (int16_t)(s_by - (s_p_y + PADDLE_H / 2));
            s_vy = (hit / 3);
            if (s_vy == 0) { s_vy = 1; }
            Buzzer_PlayTone(1400U, 20U);
        }
    }

    /* AI paddle collision */
    if (s_vx > 0 && s_bx >= AI_X - 2 && s_bx <= AI_X + PADDLE_W) {
        if (s_by >= s_ai_y - 2 && s_by <= s_ai_y + PADDLE_H + 2) {
            s_bx = AI_X - 3;
            s_vx = -s_vx;
            int16_t hit = (int16_t)(s_by - (s_ai_y + PADDLE_H / 2));
            s_vy = (hit / 3);
            if (s_vy == 0) { s_vy = -1; }
            Buzzer_PlayTone(1100U, 20U);
        }
    }

    if (s_bx < 2) {
        s_ai_score++;
        Buzzer_PlayTone(400U, 80U);
        reset_ball(1);
    } else if (s_bx > 158) {
        s_p_score++;
        Buzzer_PlaySuccess();
        LED_Pulse(LED_ID_GREEN, 80U);
        reset_ball(-1);
    }

    if (s_p_score >= WIN_SCORE || s_ai_score >= WIN_SCORE) {
        s_game_over  = true;
        s_over_drawn = false;
        if (s_p_score >= WIN_SCORE) {
            Buzzer_PlaySuccess();
            LED_Set(LED_ID_GREEN, true);
        } else {
            Buzzer_PlayError();
            LED_Set(LED_ID_RED, true);
        }
    }
}

void AppPong_Render(void)
{
    char buf[28];
    if (s_full_redraw) {
        ST7735_FillScreen(COLOR_BLACK);
        GFX_DrawAppTitleBar("PONG GAME");
        ST7735_DrawHLine(0, FIELD_TOP - 1, 160, COLOR_CYAN);
        GFX_DrawFooterBar("2/8/TCH:PADDLE", "C:PAUSE");
        s_full_redraw = false;
    }

    if (s_game_over) {
        if (!s_over_drawn) {
            bool won = (s_p_score >= WIN_SCORE);
            GFX_DrawPanel(24, 36, 112, 62, COLOR_NAVY, won ? COLOR_GREEN : COLOR_RED);
            ST7735_DrawString(48, 44, won ? "YOU WIN!" : "CPU WINS!", won ? COLOR_GREEN : COLOR_RED, COLOR_NAVY, 1U);
            snprintf(buf, sizeof(buf), "FINAL %u - %u", s_p_score, s_ai_score);
            ST7735_DrawString(42, 60, buf, COLOR_WHITE, COLOR_NAVY, 1U);
            ST7735_DrawString(32, 78, "5:RETRY B:HOME", COLOR_CYAN, COLOR_NAVY, 1U);
            s_over_drawn = true;
        }
        return;
    }

    /* Erase old positions */
    ST7735_FillRect(s_prev_bx - 2, s_prev_by - 2, 5, 5, COLOR_BLACK);
    if (s_prev_p_y != s_p_y) {
        ST7735_FillRect(PLAYER_X, s_prev_p_y, PADDLE_W, PADDLE_H, COLOR_BLACK);
    }
    if (s_prev_ai_y != s_ai_y) {
        ST7735_FillRect(AI_X, s_prev_ai_y, PADDLE_W, PADDLE_H, COLOR_BLACK);
    }

    /* Center dashed net */
    for (int16_t y = FIELD_TOP + 2; y < FIELD_BOTTOM - 2; y += 8) {
        ST7735_FillRect(79, y, 2, 4, COLOR_DARK_GRAY);
    }

    /* Draw paddles and ball */
    ST7735_FillRect(PLAYER_X, s_p_y, PADDLE_W, PADDLE_H, COLOR_CYAN);
    ST7735_FillRect(AI_X, s_ai_y, PADDLE_W, PADDLE_H, COLOR_ORANGE);
    ST7735_FillRect(s_bx - 2, s_by - 2, 5, 5, COLOR_WHITE);

    s_prev_p_y  = s_p_y;
    s_prev_ai_y = s_ai_y;
    s_prev_bx   = s_bx;
    s_prev_by   = s_by;

    snprintf(buf, sizeof(buf), "YOU:%u       CPU:%u", s_p_score, s_ai_score);
    ST7735_DrawString(24, 15, buf, COLOR_YELLOW, COLOR_BLACK, 1U);
}

void AppPong_Exit(void)
{
    LED_RestoreDefault(false);
}
