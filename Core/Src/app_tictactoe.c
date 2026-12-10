/**
  ******************************************************************************
  * @file    app_tictactoe.c
  * @brief   Tic-Tac-Toe (1P vs CPU & 2P Mode, Keypad 1-9 + Cursor Control).
  ******************************************************************************
  */

#include "app_tictactoe.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "buzzer.h"
#include "led.h"
#include <stdio.h>

static uint8_t s_board[9];      /* 0 = empty, 1 = X, 2 = O */
static uint8_t s_turn;          /* 1 or 2 */
static uint8_t s_winner;        /* 0 = playing, 1 = X, 2 = O, 3 = draw */
static bool    s_two_player;
static uint8_t s_cursor;        /* 0..8 for button/touch play */
static uint8_t s_score_x, s_score_o, s_draws;
static bool    s_dirty;
static bool    s_full_redraw;

static const uint8_t s_win_lines[8][3] = {
    {0,1,2}, {3,4,5}, {6,7,8},
    {0,3,6}, {1,4,7}, {2,5,8},
    {0,4,8}, {2,4,6}
};

static uint8_t check_winner(void)
{
    for (uint8_t i = 0U; i < 8U; i++) {
        uint8_t a = s_board[s_win_lines[i][0]];
        if (a != 0U && a == s_board[s_win_lines[i][1]] && a == s_board[s_win_lines[i][2]]) {
            return a;
        }
    }
    for (uint8_t i = 0U; i < 9U; i++) {
        if (s_board[i] == 0U) { return 0U; }
    }
    return 3U; /* Draw */
}

static void reset_round(void)
{
    for (uint8_t i = 0U; i < 9U; i++) { s_board[i] = 0U; }
    s_turn   = 1U;
    s_winner = 0U;
    s_cursor = 4U;
    s_dirty  = true;
}

static void ai_move(void)
{
    /* 1. Win if possible, 2. Block X if needed */
    for (uint8_t target = 2U; target >= 1U; target--) {
        for (uint8_t i = 0U; i < 9U; i++) {
            if (s_board[i] == 0U) {
                s_board[i] = target;
                if (check_winner() == target) {
                    s_board[i] = 2U;
                    return;
                }
                s_board[i] = 0U;
            }
        }
    }
    /* 3. Center, 4. Corner, 5. Any */
    static const uint8_t pref[9] = { 4, 0, 2, 6, 8, 1, 3, 5, 7 };
    for (uint8_t i = 0U; i < 9U; i++) {
        if (s_board[pref[i]] == 0U) {
            s_board[pref[i]] = 2U;
            return;
        }
    }
}

static void place_move(uint8_t cell)
{
    if (cell >= 9U || s_board[cell] != 0U || s_winner != 0U) {
        return;
    }
    s_board[cell] = s_turn;
    Buzzer_PlayClick();
    s_winner = check_winner();

    if (s_winner == 0U) {
        if (!s_two_player && s_turn == 1U) {
            ai_move();
            s_winner = check_winner();
            s_turn = 1U;
        } else {
            s_turn = (s_turn == 1U) ? 2U : 1U;
        }
    }

    if (s_winner == 1U) {
        s_score_x++;
        Buzzer_PlaySuccess();
        LED_Pulse(LED_ID_GREEN, 200U);
    } else if (s_winner == 2U) {
        s_score_o++;
        if (s_two_player) { Buzzer_PlaySuccess(); } else { Buzzer_PlayError(); }
    } else if (s_winner == 3U) {
        s_draws++;
        Buzzer_PlayTone(700U, 80U);
    }
    s_dirty = true;
}

void AppTicTacToe_Init(void) {}

void AppTicTacToe_Enter(void)
{
    s_two_player  = false;
    s_score_x     = 0U;
    s_score_o     = 0U;
    s_draws       = 0U;
    s_full_redraw = true;
    reset_round();
}

void AppTicTacToe_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) {
        return;
    }
    if (evt->raw_key >= '1' && evt->raw_key <= '9') {
        if (s_winner != 0U) {
            reset_round();
        } else {
            place_move((uint8_t)(evt->raw_key - '1'));
        }
        return;
    }

    switch (evt->type) {
        case INPUT_ACTION: /* Key D toggles 1P/2P */
            s_two_player = !s_two_player;
            Buzzer_PlaySelect();
            reset_round();
            break;
        case INPUT_UP:
            if (s_cursor >= 3U) { s_cursor -= 3U; s_dirty = true; }
            break;
        case INPUT_DOWN:
            if (s_cursor < 6U) { s_cursor += 3U; s_dirty = true; }
            break;
        case INPUT_LEFT:
            if (s_cursor > 0U) { s_cursor--; s_dirty = true; }
            break;
        case INPUT_RIGHT:
            if (s_cursor < 8U) { s_cursor++; s_dirty = true; }
            break;
        case INPUT_SELECT:
            if (s_winner != 0U) {
                Buzzer_PlaySelect();
                reset_round();
            } else {
                place_move(s_cursor);
            }
            break;
        case INPUT_BACK:
            AppManager_ReturnHome();
            break;
        default:
            break;
    }
}

void AppTicTacToe_Update(void) {}

void AppTicTacToe_Render(void)
{
    if (!s_dirty && !s_full_redraw) {
        return;
    }
    if (s_full_redraw) {
        ST7735_FillScreen(COLOR_DARK_NAVY);
        GFX_DrawAppTitleBar("TIC-TAC-TOE");
        GFX_DrawFooterBar("1-9:MARK D:1P/2P", "5:SEL B:BK");
        s_full_redraw = false;
    }

    /* 3x3 board at x=8..92, y=22..106 (each cell 28x28) */
    const int16_t bx0 = 8, by0 = 22, cs = 28;
    ST7735_FillRect(bx0, by0, cs * 3, cs * 3, COLOR_PANEL);
    for (uint8_t i = 0U; i < 9U; i++) {
        int16_t cx = (int16_t)(bx0 + (i % 3U) * cs);
        int16_t cy = (int16_t)(by0 + (i / 3U) * cs);
        ST7735_DrawRect(cx, cy, cs, cs, (i == s_cursor && s_winner == 0U) ? COLOR_CYAN : COLOR_BORDER);
        if (s_board[i] == 1U) {
            ST7735_DrawLine(cx + 6, cy + 6, cx + cs - 7, cy + cs - 7, COLOR_CYAN);
            ST7735_DrawLine(cx + cs - 7, cy + 6, cx + 6, cy + cs - 7, COLOR_CYAN);
        } else if (s_board[i] == 2U) {
            ST7735_DrawCircle(cx + cs / 2, cy + cs / 2, 8, COLOR_YELLOW);
        } else {
            ST7735_DrawChar(cx + 11, cy + 10, (char)('1' + i), COLOR_DARK_GRAY, COLOR_PANEL, 1U);
        }
    }

    /* Right info panel */
    char buf[16];
    ST7735_FillRect(96, 20, 62, 90, COLOR_DARK_NAVY);
    ST7735_DrawString(98, 22, s_two_player ? "MODE:2P" : "MODE:1P", COLOR_YELLOW, COLOR_DARK_NAVY, 1U);
    snprintf(buf, sizeof(buf), "X WIN:%u", s_score_x);
    ST7735_DrawString(98, 36, buf, COLOR_CYAN, COLOR_DARK_NAVY, 1U);
    snprintf(buf, sizeof(buf), "O WIN:%u", s_score_o);
    ST7735_DrawString(98, 48, buf, COLOR_YELLOW, COLOR_DARK_NAVY, 1U);
    snprintf(buf, sizeof(buf), "DRAW :%u", s_draws);
    ST7735_DrawString(98, 60, buf, COLOR_LIGHT_GRAY, COLOR_DARK_NAVY, 1U);

    if (s_winner == 1U) {
        ST7735_DrawString(98, 78, "X WINS!", COLOR_GREEN, COLOR_DARK_NAVY, 1U);
        ST7735_DrawString(98, 90, "5:AGAIN", COLOR_WHITE, COLOR_DARK_NAVY, 1U);
    } else if (s_winner == 2U) {
        ST7735_DrawString(98, 78, "O WINS!", COLOR_ORANGE, COLOR_DARK_NAVY, 1U);
        ST7735_DrawString(98, 90, "5:AGAIN", COLOR_WHITE, COLOR_DARK_NAVY, 1U);
    } else if (s_winner == 3U) {
        ST7735_DrawString(98, 78, "DRAW!", COLOR_WHITE, COLOR_DARK_NAVY, 1U);
        ST7735_DrawString(98, 90, "5:AGAIN", COLOR_WHITE, COLOR_DARK_NAVY, 1U);
    } else {
        ST7735_DrawString(98, 78, (s_turn == 1U) ? "TURN: X" : "TURN: O", COLOR_WHITE, COLOR_DARK_NAVY, 1U);
    }

    s_dirty = false;
}

void AppTicTacToe_Exit(void) {}
