/**
  ******************************************************************************
  * @file    app_reaction.c
  * @brief   Reaction Time Tester (Random Delay, False-Start Guard, Avg & Best ms).
  ******************************************************************************
  */

#include "app_reaction.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include <stdio.h>

#define REACT_ATTEMPTS 5U

typedef enum {
    RSTATE_READY = 0,
    RSTATE_WAIT,
    RSTATE_GO,
    RSTATE_RESULT,
    RSTATE_FALSE,
    RSTATE_SUMMARY
} ReactState_t;

static ReactState_t s_rstate;
static uint32_t     s_wait_target;
static uint32_t     s_go_tick;
static uint32_t     s_times[REACT_ATTEMPTS];
static uint8_t      s_attempt;
static uint32_t     s_last_ms;
static bool         s_dirty;
static bool         s_full_redraw;

static void start_wait(void)
{
    uint32_t r = (HAL_GetTick() * 1103515245UL + 12345UL) % 3000U;
    s_wait_target = HAL_GetTick() + 1400U + r;
    s_rstate      = RSTATE_WAIT;
    s_dirty       = true;
    LED_AllOff();
    LED_Set(LED_ID_YELLOW, true);
}

void AppReaction_Init(void) {}

void AppReaction_Enter(void)
{
    s_rstate      = RSTATE_READY;
    s_attempt     = 0U;
    s_last_ms     = 0U;
    s_dirty       = true;
    s_full_redraw = true;
    for (uint8_t i = 0U; i < REACT_ATTEMPTS; i++) { s_times[i] = 0U; }
    LED_AllOff();
}

void AppReaction_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) {
        return;
    }
    if (evt->type == INPUT_BACK) {
        AppManager_ReturnHome();
        return;
    }

    if (s_rstate == RSTATE_READY) {
        start_wait();
    } else if (s_rstate == RSTATE_WAIT) {
        s_rstate = RSTATE_FALSE;
        s_dirty  = true;
        Buzzer_PlayError();
        LED_AllOff();
        LED_Set(LED_ID_RED, true);
    } else if (s_rstate == RSTATE_GO) {
        s_last_ms = HAL_GetTick() - s_go_tick;
        s_times[s_attempt++] = s_last_ms;
        if (g_settings.reaction_best_ms == 0U || s_last_ms < g_settings.reaction_best_ms) {
            g_settings.reaction_best_ms = s_last_ms;
        }
        Buzzer_PlaySuccess();
        LED_AllOff();
        LED_Set(LED_ID_BLUE, true);
        s_rstate = (s_attempt >= REACT_ATTEMPTS) ? RSTATE_SUMMARY : RSTATE_RESULT;
        s_dirty  = true;
    } else if (s_rstate == RSTATE_RESULT || s_rstate == RSTATE_FALSE) {
        start_wait();
    } else if (s_rstate == RSTATE_SUMMARY) {
        AppReaction_Enter();
    }
}

void AppReaction_Update(void)
{
    if (s_rstate == RSTATE_WAIT) {
        uint32_t now = HAL_GetTick();
        if ((int32_t)(now - s_wait_target) >= 0) {
            s_rstate  = RSTATE_GO;
            s_go_tick = now;
            s_dirty   = true;
            LED_AllOff();
            LED_Set(LED_ID_GREEN, true);
            Buzzer_PlayTone(2000U, 80U);
        }
    }
}

void AppReaction_Render(void)
{
    if (!s_dirty && !s_full_redraw) {
        return;
    }
    if (s_full_redraw) {
        ST7735_FillScreen(COLOR_DARK_NAVY);
        GFX_DrawAppTitleBar("REACTION TEST");
        GFX_DrawFooterBar("ANY KEY/TCH:ACT", "B:HOME");
        s_full_redraw = false;
    }

    char buf[28];
    switch (s_rstate) {
        case RSTATE_READY:
            GFX_DrawPanel(10, 22, 140, 86, COLOR_PANEL, COLOR_CYAN);
            ST7735_DrawString(24, 34, "REACTION TESTER", COLOR_CYAN, COLOR_PANEL, 1U);
            ST7735_DrawString(20, 52, "5 rounds. Wait for", COLOR_WHITE, COLOR_PANEL, 1U);
            ST7735_DrawString(20, 64, "GREEN + BEEP, then", COLOR_GREEN, COLOR_PANEL, 1U);
            ST7735_DrawString(20, 76, "press ANY button!", COLOR_WHITE, COLOR_PANEL, 1U);
            ST7735_DrawString(26, 92, "PRESS TO START", COLOR_YELLOW, COLOR_PANEL, 1U);
            break;

        case RSTATE_WAIT:
            GFX_DrawPanel(10, 22, 140, 86, COLOR_NAVY, COLOR_YELLOW);
            ST7735_DrawString(34, 48, "WAIT FOR GO...", COLOR_YELLOW, COLOR_NAVY, 1U);
            snprintf(buf, sizeof(buf), "ROUND %u / %u", s_attempt + 1U, REACT_ATTEMPTS);
            ST7735_DrawString(44, 70, buf, COLOR_LIGHT_GRAY, COLOR_NAVY, 1U);
            break;

        case RSTATE_GO:
            GFX_DrawPanel(10, 22, 140, 86, COLOR_GREEN, COLOR_WHITE);
            ST7735_DrawString(48, 52, "GO NOW!", COLOR_BLACK, COLOR_GREEN, 2U);
            break;

        case RSTATE_FALSE:
            GFX_DrawPanel(10, 22, 140, 86, COLOR_RED, COLOR_WHITE);
            ST7735_DrawString(28, 44, "FALSE START!", COLOR_WHITE, COLOR_RED, 1U);
            ST7735_DrawString(24, 68, "PRESS TO RETRY", COLOR_YELLOW, COLOR_RED, 1U);
            break;

        case RSTATE_RESULT:
            GFX_DrawPanel(10, 22, 140, 86, COLOR_PANEL, COLOR_CYAN);
            snprintf(buf, sizeof(buf), "%lu ms", (unsigned long)s_last_ms);
            ST7735_DrawString(44, 40, buf, COLOR_CYAN, COLOR_PANEL, 2U);
            snprintf(buf, sizeof(buf), "BEST: %lu ms", (unsigned long)g_settings.reaction_best_ms);
            ST7735_DrawString(34, 66, buf, COLOR_YELLOW, COLOR_PANEL, 1U);
            ST7735_DrawString(28, 86, "PRESS FOR NEXT", COLOR_WHITE, COLOR_PANEL, 1U);
            break;

        case RSTATE_SUMMARY: {
            uint32_t sum = 0U, best = s_times[0];
            for (uint8_t i = 0U; i < REACT_ATTEMPTS; i++) {
                sum += s_times[i];
                if (s_times[i] < best) { best = s_times[i]; }
            }
            uint32_t avg = sum / REACT_ATTEMPTS;
            GFX_DrawPanel(10, 22, 140, 86, COLOR_NAVY, COLOR_GREEN);
            ST7735_DrawString(34, 30, "TEST COMPLETE", COLOR_GREEN, COLOR_NAVY, 1U);
            snprintf(buf, sizeof(buf), "AVG : %lu ms", (unsigned long)avg);
            ST7735_DrawString(30, 48, buf, COLOR_WHITE, COLOR_NAVY, 1U);
            snprintf(buf, sizeof(buf), "BEST: %lu ms", (unsigned long)best);
            ST7735_DrawString(30, 62, buf, COLOR_CYAN, COLOR_NAVY, 1U);
            snprintf(buf, sizeof(buf), "REC : %lu ms", (unsigned long)g_settings.reaction_best_ms);
            ST7735_DrawString(30, 76, buf, COLOR_YELLOW, COLOR_NAVY, 1U);
            ST7735_DrawString(26, 92, "PRESS TO RESTART", COLOR_LIGHT_GRAY, COLOR_NAVY, 1U);
            break;
        }
    }
    s_dirty = false;
}

void AppReaction_Exit(void)
{
    Buzzer_Stop();
    LED_RestoreDefault(false);
}
