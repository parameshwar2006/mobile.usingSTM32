/**
  ******************************************************************************
  * @file    app_monitor.c
  * @brief   Real-Time Hardware Monitor (Clock, Uptime, Keypad, Touch, Buttons, LEDs, ADC).
  ******************************************************************************
  */

#include "app_monitor.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "keypad.h"
#include "touch.h"
#include "buttons.h"
#include "buzzer.h"
#include "led.h"
#include "main.h"
#include <stdio.h>

static uint8_t  s_page       = 0U;
static uint32_t s_last_draw  = 0U;
static bool     s_full_redraw = true;

void AppMonitor_Init(void) {}

void AppMonitor_Enter(void)
{
    s_page        = 0U;
    s_last_draw   = 0U;
    s_full_redraw = true;
}

void AppMonitor_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }
    if (evt->type == INPUT_LEFT || evt->type == INPUT_RIGHT || evt->type == INPUT_SELECT) {
        s_page ^= 1U;
        s_full_redraw = true;
        Buzzer_PlayClick();
    } else if (evt->type == INPUT_ACTION) {
        Buzzer_PlaySelect();
        Keypad_Test();
        s_full_redraw = true;
    } else if (evt->type == INPUT_BACK) {
        AppManager_ReturnHome();
    }
}

void AppMonitor_Update(void) {}

void AppMonitor_Render(void)
{
    uint32_t now = HAL_GetTick();
    if (!s_full_redraw && (now - s_last_draw) < 120U) { return; }
    s_last_draw = now;

    const ThemePalette_t *th = Settings_GetTheme();
    if (s_full_redraw) {
        ST7735_FillScreen(th->bg);
        GFX_DrawAppTitleBar("HARDWARE MONITOR");
        GFX_DrawFooterBar("B3:PG HOLD:KTEST", "B4:HOME");
        s_full_redraw = false;
    }

    char buf[30];
    KeypadDiag_t kd;
    Keypad_GetDiag(&kd);

    if (s_page == 0U) {
        ST7735_DrawString(6, 17, "SYSTEM & INPUTS (P1/2)", th->accent, th->bg, 1U);

        snprintf(buf, sizeof(buf), "SYSCLK : %lu MHz    ", (unsigned long)(HAL_RCC_GetSysClockFreq() / 1000000U));
        ST7735_DrawString(6, 30, buf, th->text, th->bg, 1U);

        snprintf(buf, sizeof(buf), "UPTIME : %lu s      ", (unsigned long)(now / 1000U));
        ST7735_DrawString(6, 41, buf, th->text, th->bg, 1U);

        snprintf(buf, sizeof(buf), "KEY    : %c CNT:%-4lu", kd.last_key, (unsigned long)kd.press_count);
        ST7735_DrawString(6, 52, buf, COLOR_YELLOW, th->bg, 1U);

        snprintf(buf, sizeof(buf), "TOUCH  : PC8=%u       ", Touch_IsTouched(TOUCH_ID_1));
        ST7735_DrawString(6, 63, buf, COLOR_GREEN, th->bg, 1U);

        snprintf(buf, sizeof(buf), "BTNS   : 1:%u 2:%u 3:%u 4:%u",
                 Buttons_IsPressed(BTN_ID_UP), Buttons_IsPressed(BTN_ID_DOWN),
                 Buttons_IsPressed(BTN_ID_SELECT), Buttons_IsPressed(BTN_ID_BACK));
        ST7735_DrawString(6, 74, buf, th->accent, th->bg, 1U);

        snprintf(buf, sizeof(buf), "QUEUE  : %u/%u       ", InputManager_GetQueueCount(), INPUT_QUEUE_SIZE);
        ST7735_DrawString(6, 85, buf, th->subtext, th->bg, 1U);

        snprintf(buf, sizeof(buf), "APP    : %-16s", AppManager_GetActiveAppName());
        ST7735_DrawString(6, 96, buf, th->text, th->bg, 1U);
    } else {
        ST7735_DrawString(6, 17, "OUTPUTS & ADC (P2/2)  ", th->accent, th->bg, 1U);

        snprintf(buf, sizeof(buf), "LEDS:%u%u%u%u RGB:%u%u%u    ",
                 LED_GetState(LED_ID_RED), LED_GetState(LED_ID_GREEN),
                 LED_GetState(LED_ID_BLUE), LED_GetState(LED_ID_YELLOW),
                 LED_GetRGB(0U), LED_GetRGB(1U), LED_GetRGB(2U));
        ST7735_DrawString(6, 30, buf, th->text, th->bg, 1U);

        snprintf(buf, sizeof(buf), "BUZZER : %s (%s)    ",
                 Buzzer_IsEnabled() ? "EN " : "MUT",
                 Buzzer_IsPlaying() ? "PLAY" : "IDLE");
        ST7735_DrawString(6, 42, buf, COLOR_YELLOW, th->bg, 1U);

        uint32_t pot_pct   = Pot_ReadPercent();
        uint32_t light_pct = Light_ReadPercent();
        snprintf(buf, sizeof(buf), "POT PA0:%3lu%% LGT PB1:%3lu%%",
                 (unsigned long)pot_pct, (unsigned long)light_pct);
        ST7735_DrawString(6, 54, buf, COLOR_GREEN, th->bg, 1U);
        GFX_DrawProgressBar(6, 66, 148, 8, (uint8_t)pot_pct, COLOR_GREEN, COLOR_BLACK);
        GFX_DrawProgressBar(6, 76, 148, 8, (uint8_t)light_pct, COLOR_YELLOW, COLOR_BLACK);

        snprintf(buf, sizeof(buf), "COLS   : 0x%X (IDLE=7)", kd.raw_col_mask);
        ST7735_DrawString(6, 88, buf, th->accent, th->bg, 1U);

        ST7735_DrawString(6, 100, "UART2  : 115200 8N1 OK", th->subtext, th->bg, 1U);
    }
}

void AppMonitor_Exit(void) {}
