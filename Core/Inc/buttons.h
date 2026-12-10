/**
  ******************************************************************************
  * @file    buttons.h
  * @brief   Four External Push-Button Driver (PB8, PC6, PB9, PC5).
  ******************************************************************************
  */

#ifndef INC_BUTTONS_H_
#define INC_BUTTONS_H_

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

#define BTN_COUNT            4U
#define BTN_DEBOUNCE_MS      20U
#define BTN_LONG_PRESS_MS    550U
#define BTN_REPEAT_DELAY_MS  350U
#define BTN_REPEAT_RATE_MS   120U
#define BTN_QUEUE_SIZE       16U

typedef enum {
    BTN_ID_UP = 0,
    BTN_ID_DOWN,
    BTN_ID_SELECT,
    BTN_ID_BACK
} ButtonId_t;

typedef enum {
    BTN_EVT_NONE = 0,
    BTN_EVT_PRESS,
    BTN_EVT_REPEAT,
    BTN_EVT_LONG_PRESS,
    BTN_EVT_RELEASE
} ButtonEventType_t;

typedef struct {
    ButtonId_t        id;
    ButtonEventType_t type;
    uint32_t          duration_ms;
} ButtonEvent_t;

void Buttons_Init(void);
void Buttons_Update(void);
bool Buttons_GetEvent(ButtonEvent_t *evt);
bool Buttons_IsPressed(ButtonId_t id);
bool Buttons_IsActiveLow(ButtonId_t id);

#endif /* INC_BUTTONS_H_ */
