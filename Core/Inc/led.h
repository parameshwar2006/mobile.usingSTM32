/**
  ******************************************************************************
  * @file    led.h
  * @brief   Centralized Non-Blocking 4-LED Manager (Red, Green, Blue, Yellow).
  ******************************************************************************
  */

#ifndef INC_LED_H_
#define INC_LED_H_

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    LED_ID_RED = 0,
    LED_ID_GREEN,
    LED_ID_BLUE,
    LED_ID_YELLOW,
    LED_COUNT
} LedId_t;

typedef enum {
    LED_MODE_MANUAL = 0,
    LED_MODE_BLINK,
    LED_MODE_RUNNING,
    LED_MODE_ALTERNATING,
    LED_MODE_SEQUENTIAL,
    LED_MODE_BREATHING,
    LED_MODE_MUSIC_SYNC
} LedEffectMode_t;

void LED_Init(void);
void LED_Set(LedId_t id, bool on);
void LED_Toggle(LedId_t id);
bool LED_GetState(LedId_t id);
void LED_SetRGB(bool r, bool g, bool b);
bool LED_GetRGB(uint8_t channel); /* 0=R, 1=G, 2=B */
void LED_AllOff(void);
void LED_AllOn(void);
void LED_Pulse(LedId_t id, uint16_t duration_ms);
void LED_StartBlink(LedId_t id, uint16_t period_ms);
void LED_StartRunning(uint16_t step_ms);
void LED_StartAlternating(uint16_t step_ms);
void LED_StartSequential(uint16_t step_ms);
void LED_StartBreathing(uint16_t step_ms);
void LED_SetMusicSync(uint8_t beat_step);
void LED_SetEffectsEnabled(bool enabled);
bool LED_IsEffectsEnabled(void);
void LED_SetAppOverride(bool override_active);
void LED_RestoreDefault(bool app_running);
void LED_RunBootAnimation(void);
void LED_Update(void);

#endif /* INC_LED_H_ */
