/**
  ******************************************************************************
  * @file    touch.h
  * @brief   TTP223 Dual Capacitive Touch Sensor Driver (Non-Blocking).
  ******************************************************************************
  */

#ifndef INC_TOUCH_H_
#define INC_TOUCH_H_

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

#define TOUCH_SENSOR_COUNT     1U
#define TOUCH_DEBOUNCE_MS      25U
#define TOUCH_LONG_PRESS_MS    600U
#define TOUCH_QUEUE_SIZE       8U

typedef enum {
    TOUCH_ID_1 = 0,
    TOUCH_ID_2 = 1
} TouchId_t;

typedef enum {
    TOUCH_EVT_NONE = 0,
    TOUCH_EVT_SHORT_PRESS,
    TOUCH_EVT_LONG_PRESS,
    TOUCH_EVT_RELEASE
} TouchEventType_t;

typedef struct {
    TouchId_t        id;
    TouchEventType_t type;
    uint32_t         duration_ms;
} TouchEvent_t;

void Touch_Init(void);
void Touch_SetActiveHigh(bool active_high);
bool Touch_GetActiveHigh(void);
void Touch_SetThresholds(uint32_t debounce_ms, uint32_t long_ms);
void Touch_Update(void);
bool Touch_GetEvent(TouchEvent_t *evt);
bool Touch_IsTouched(TouchId_t id);

#endif /* INC_TOUCH_H_ */
