/**
  ******************************************************************************
  * @file    app_manager.c
  * @brief   Unified Application Manager & Cooperative Scheduler for 18 Apps.
  ******************************************************************************
  */

#include "app_manager.h"
#include "input_manager.h"
#include "menu.h"
#include "settings.h"
#include "st7735.h"
#include "graphics.h"
#include "buzzer.h"
#include "led.h"

#include "app_racing.h"
#include "app_snake.h"
#include "app_brick.h"
#include "app_pong.h"
#include "app_space.h"
#include "app_flappy.h"
#include "app_calculator.h"
#include "app_clock.h"
#include "app_stopwatch.h"
#include "app_timer.h"
#include "app_music.h"
#include "app_drawing.h"
#include "app_tictactoe.h"
#include "app_memory.h"
#include "app_reaction.h"
#include "app_led.h"
#include "app_monitor.h"
#include "app_settings.h"

static void w_racing(void *e)    { AppRacing_HandleInput((const InputEvent_t *)e); }
static void w_snake(void *e)     { AppSnake_HandleInput((const InputEvent_t *)e); }
static void w_brick(void *e)     { AppBrick_HandleInput((const InputEvent_t *)e); }
static void w_pong(void *e)      { AppPong_HandleInput((const InputEvent_t *)e); }
static void w_space(void *e)     { AppSpace_HandleInput((const InputEvent_t *)e); }
static void w_flappy(void *e)    { AppFlappy_HandleInput((const InputEvent_t *)e); }
static void w_calc(void *e)      { AppCalculator_HandleInput((const InputEvent_t *)e); }
static void w_clock(void *e)     { AppClock_HandleInput((const InputEvent_t *)e); }
static void w_stopw(void *e)     { AppStopwatch_HandleInput((const InputEvent_t *)e); }
static void w_timer(void *e)     { AppTimer_HandleInput((const InputEvent_t *)e); }
static void w_music(void *e)     { AppMusic_HandleInput((const InputEvent_t *)e); }
static void w_draw(void *e)      { AppDrawing_HandleInput((const InputEvent_t *)e); }
static void w_ttt(void *e)       { AppTicTacToe_HandleInput((const InputEvent_t *)e); }
static void w_mem(void *e)       { AppMemory_HandleInput((const InputEvent_t *)e); }
static void w_react(void *e)     { AppReaction_HandleInput((const InputEvent_t *)e); }
static void w_led(void *e)       { AppLED_HandleInput((const InputEvent_t *)e); }
static void w_mon(void *e)       { AppMonitor_HandleInput((const InputEvent_t *)e); }
static void w_set(void *e)       { AppSettings_HandleInput((const InputEvent_t *)e); }

static const AppDescriptor_t s_registry[MENU_APP_COUNT] = {
    {  0, "Turbo Racing 3D",  AppRacing_Init,     AppRacing_Enter,     AppRacing_Update,     AppRacing_Render,     w_racing, AppRacing_Exit,     true,  false, INPUT_CTX_GAME    },
    {  1, "Snake",            AppSnake_Init,      AppSnake_Enter,      AppSnake_Update,      AppSnake_Render,      w_snake,  AppSnake_Exit,      true,  false, INPUT_CTX_GAME    },
    {  2, "Brick Breaker",    AppBrick_Init,      AppBrick_Enter,      AppBrick_Update,      AppBrick_Render,      w_brick,  AppBrick_Exit,      true,  false, INPUT_CTX_GAME    },
    {  3, "Pong",             AppPong_Init,       AppPong_Enter,       AppPong_Update,       AppPong_Render,       w_pong,   AppPong_Exit,       true,  false, INPUT_CTX_GAME    },
    {  4, "Space Explorer",   AppSpace_Init,      AppSpace_Enter,      AppSpace_Update,      AppSpace_Render,      w_space,  AppSpace_Exit,      true,  false, INPUT_CTX_GAME    },
    {  5, "Flappy Wing",      AppFlappy_Init,     AppFlappy_Enter,     AppFlappy_Update,     AppFlappy_Render,     w_flappy, AppFlappy_Exit,     true,  false, INPUT_CTX_GAME    },
    {  6, "Calculator",       AppCalculator_Init, AppCalculator_Enter, AppCalculator_Update, AppCalculator_Render, w_calc,   AppCalculator_Exit, false, false, INPUT_CTX_NUMERIC },
    {  7, "Digital Clock",    AppClock_Init,      AppClock_Enter,      AppClock_Update,      AppClock_Render,      w_clock,  AppClock_Exit,      false, false, INPUT_CTX_MENU    },
    {  8, "Stopwatch",        AppStopwatch_Init,  AppStopwatch_Enter,  AppStopwatch_Update,  AppStopwatch_Render,  w_stopw,  AppStopwatch_Exit,  false, false, INPUT_CTX_MENU    },
    {  9, "Countdown Timer",  AppTimer_Init,      AppTimer_Enter,      AppTimer_Update,      AppTimer_Render,      w_timer,  AppTimer_Exit,      false, false, INPUT_CTX_MENU    },
    { 10, "Music Player",     AppMusic_Init,      AppMusic_Enter,      AppMusic_Update,      AppMusic_Render,      w_music,  AppMusic_Exit,      false, false, INPUT_CTX_MENU    },
    { 11, "Drawing Pad",      AppDrawing_Init,    AppDrawing_Enter,    AppDrawing_Update,    AppDrawing_Render,    w_draw,   AppDrawing_Exit,    false, false, INPUT_CTX_GAME    },
    { 12, "Tic-Tac-Toe",      AppTicTacToe_Init,  AppTicTacToe_Enter,  AppTicTacToe_Update,  AppTicTacToe_Render,  w_ttt,    AppTicTacToe_Exit,  false, false, INPUT_CTX_GAME    },
    { 13, "Memory Challenge", AppMemory_Init,     AppMemory_Enter,     AppMemory_Update,     AppMemory_Render,     w_mem,    AppMemory_Exit,     false, false, INPUT_CTX_GAME    },
    { 14, "Reaction Tester",  AppReaction_Init,   AppReaction_Enter,   AppReaction_Update,   AppReaction_Render,   w_react,  AppReaction_Exit,   false, false, INPUT_CTX_GAME    },
    { 15, "LED Controller",   AppLED_Init,        AppLED_Enter,        AppLED_Update,        AppLED_Render,        w_led,    AppLED_Exit,        false, false, INPUT_CTX_MENU    },
    { 16, "Hardware Monitor", AppMonitor_Init,    AppMonitor_Enter,    AppMonitor_Update,    AppMonitor_Render,    w_mon,    AppMonitor_Exit,    false, false, INPUT_CTX_MENU    },
    { 17, "System Settings",  AppSettings_Init,   AppSettings_Enter,   AppSettings_Update,   AppSettings_Render,   w_set,    AppSettings_Exit,   false, true,  INPUT_CTX_MENU    }
};

static SystemState_t s_state       = SYSTEM_BOOT;
static uint8_t       s_active_app  = 0U;
static uint8_t       s_pause_sel   = 0U;
static bool          s_pause_dirty = true;
static uint32_t      s_last_render = 0U;

static void draw_pause_overlay(void)
{
    const ThemePalette_t *th = Settings_GetTheme();
    static const char *opts[3] = { "RESUME", "RESTART", "HOME" };
    GFX_DrawPanel(30, 26, 100, 74, th->header_bg, th->accent);
    ST7735_DrawString(58, 32, "PAUSED", COLOR_YELLOW, th->header_bg, 1U);
    for (uint8_t i = 0U; i < 3U; i++) {
        uint16_t bg = (i == s_pause_sel) ? th->accent : th->panel;
        uint16_t fg = (i == s_pause_sel) ? COLOR_BLACK : th->text;
        ST7735_FillRect(42, (int16_t)(46 + i * 17), 76, 14, bg);
        ST7735_DrawString(52, (int16_t)(49 + i * 17), opts[i], fg, bg, 1U);
    }
    s_pause_dirty = false;
}

void AppManager_Init(void)
{
    for (uint8_t i = 0U; i < MENU_APP_COUNT; i++) {
        if (s_registry[i].init != NULL) {
            s_registry[i].init();
        }
    }
    Menu_Init();
    if (!ST7735_IsInitialized()) {
        s_state = SYSTEM_ERROR;
        LED_StartBlink(LED_ID_RED, 400U);
        return;
    }
    s_state = SYSTEM_STANDBY;
    InputManager_SetContext(INPUT_CTX_MENU);
    Menu_HomeScreenRequestRedraw();
    LED_RestoreDefault(false);
}

void AppManager_LaunchApp(uint8_t app_index)
{
    if (app_index >= MENU_APP_COUNT) { return; }
    s_active_app = app_index;
    s_state = s_registry[app_index].is_settings_app ? SYSTEM_SETTINGS : SYSTEM_APP_RUNNING;
    InputManager_ClearQueue();
    InputManager_SetContext((InputContext_t)s_registry[app_index].input_context);
    LED_RestoreDefault(true);

    if (s_registry[app_index].enter != NULL) {
        s_registry[app_index].enter();
    }
}

void AppManager_ReturnHome(void)
{
    if (s_state == SYSTEM_APP_RUNNING || s_state == SYSTEM_APP_PAUSED || s_state == SYSTEM_SETTINGS) {
        if (s_registry[s_active_app].exit != NULL) {
            s_registry[s_active_app].exit();
        }
    }
    Buzzer_Stop();
    s_state = SYSTEM_HOME;
    InputManager_ClearQueue();
    InputManager_SetContext(INPUT_CTX_MENU);
    Menu_RequestFullRedraw();
    LED_RestoreDefault(false);
}

SystemState_t AppManager_GetState(void) { return s_state; }
void AppManager_SetState(SystemState_t state) { s_state = state; }

const char *AppManager_GetActiveAppName(void)
{
    if (s_state == SYSTEM_STANDBY) { return "Mobile Home"; }
    if (s_state == SYSTEM_HOME)    { return "App Menu"; }
    if (s_active_app < MENU_APP_COUNT) { return s_registry[s_active_app].name; }
    return "System";
}

void AppManager_ProcessInput(void)
{
    InputEvent_t evt;
    while (InputManager_GetEvent(&evt)) {
        if (s_state == SYSTEM_STANDBY) {
            if (evt.type == INPUT_SELECT) {
                Buzzer_PlaySelect();
                s_state = SYSTEM_HOME;
                Menu_RequestFullRedraw();
                return;
            } else if (evt.type == INPUT_ACTION) {
                Buzzer_PlaySelect();
                AppManager_LaunchApp(17U); /* System Settings */
                return;
            } else if (evt.type == INPUT_BACK) {
                Buzzer_PlaySelect();
                AppManager_LaunchApp(7U); /* Digital Clock */
                return;
            } else if (evt.type == INPUT_NUMERIC) {
                if (evt.raw_key == '1')      { AppManager_LaunchApp(7U);  return; } /* Clock */
                else if (evt.raw_key == '2') { AppManager_LaunchApp(6U);  return; } /* Calc */
                else if (evt.raw_key == '3') { AppManager_LaunchApp(10U); return; } /* Music */
                else if (evt.raw_key == '4') { AppManager_LaunchApp(0U);  return; } /* Racing */
            }
        } else if (s_state == SYSTEM_HOME) {
            if (evt.type == INPUT_HOME || (evt.type == INPUT_BACK && evt.source == INPUT_SRC_KEYPAD)) {
                Buzzer_PlayClick();
                s_state = SYSTEM_STANDBY;
                Menu_HomeScreenRequestRedraw();
                return;
            }
            int8_t launched = Menu_ProcessInput(&evt);
            if (launched >= 0) {
                AppManager_LaunchApp((uint8_t)launched);
                return;
            }
        } else if (s_state == SYSTEM_APP_PAUSED) {
            if (evt.type == INPUT_UP) {
                s_pause_sel = (s_pause_sel == 0U) ? 2U : (uint8_t)(s_pause_sel - 1U);
                s_pause_dirty = true;
                Buzzer_PlayClick();
            } else if (evt.type == INPUT_DOWN) {
                s_pause_sel = (uint8_t)((s_pause_sel + 1U) % 3U);
                s_pause_dirty = true;
                Buzzer_PlayClick();
            } else if (evt.type == INPUT_PAUSE || evt.type == INPUT_BACK) {
                Buzzer_PlayClick();
                s_state = SYSTEM_APP_RUNNING;
                InputEvent_t resume_evt = { INPUT_PAUSE, INPUT_SRC_BUTTON, '\0', false, false };
                s_registry[s_active_app].handle_input(&resume_evt);
            } else if (evt.type == INPUT_HOME) {
                Buzzer_PlayClick();
                AppManager_ReturnHome();
                return;
            } else if (evt.type == INPUT_SELECT) {
                Buzzer_PlaySelect();
                if (s_pause_sel == 0U) {
                    s_state = SYSTEM_APP_RUNNING;
                    InputEvent_t resume_evt = { INPUT_PAUSE, INPUT_SRC_BUTTON, '\0', false, false };
                    s_registry[s_active_app].handle_input(&resume_evt);
                } else if (s_pause_sel == 1U) {
                    AppManager_LaunchApp(s_active_app);
                    return;
                } else {
                    AppManager_ReturnHome();
                    return;
                }
            }
        } else if (s_state == SYSTEM_APP_RUNNING || s_state == SYSTEM_SETTINGS) {
            if (evt.type == INPUT_HOME) {
                Buzzer_PlayClick();
                AppManager_ReturnHome();
                return;
            }
            if (evt.type == INPUT_PAUSE && s_registry[s_active_app].supports_pause) {
                Buzzer_PlayClick();
                s_state       = SYSTEM_APP_PAUSED;
                s_pause_sel   = 0U;
                s_pause_dirty = true;
                return;
            }
            if (s_registry[s_active_app].handle_input != NULL) {
                s_registry[s_active_app].handle_input(&evt);
            }
        }
    }
}

void AppManager_Update(void)
{
    /* Keep background clock & countdown timer accurate regardless of active app */
    AppClock_BackgroundTick();
    AppTimer_BackgroundTick();

    if (s_state == SYSTEM_HOME) {
        Menu_Update();
    } else if (s_state == SYSTEM_APP_RUNNING || s_state == SYSTEM_SETTINGS) {
        if (s_registry[s_active_app].update != NULL) {
            s_registry[s_active_app].update();
        }
    }
}

void AppManager_Render(void)
{
    uint32_t pace_ms = (g_settings.anim_speed == 0U) ? 20U : ((g_settings.anim_speed == 2U) ? 35U : 25U);
    uint32_t now = HAL_GetTick();
    if ((now - s_last_render) < pace_ms) {
        return;
    }
    s_last_render = now;

    if (s_state == SYSTEM_STANDBY) {
        Menu_HomeScreenRender();
    } else if (s_state == SYSTEM_HOME) {
        Menu_Render();
    } else if (s_state == SYSTEM_APP_PAUSED) {
        if (s_pause_dirty) {
            draw_pause_overlay();
        }
    } else if (s_state == SYSTEM_APP_RUNNING || s_state == SYSTEM_SETTINGS) {
        if (s_registry[s_active_app].render != NULL) {
            s_registry[s_active_app].render();
        }
    } else if (s_state == SYSTEM_ERROR) {
        ST7735_FillScreen(COLOR_RED);
        ST7735_DrawString(20, 56, "SYSTEM ERROR", COLOR_WHITE, COLOR_RED, 2U);
    }
}
