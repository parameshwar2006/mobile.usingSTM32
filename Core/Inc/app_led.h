#ifndef INC_APP_LED_H_
#define INC_APP_LED_H_
#include "input_manager.h"
void AppLED_Init(void);
void AppLED_Enter(void);
void AppLED_HandleInput(const InputEvent_t *evt);
void AppLED_Update(void);
void AppLED_Render(void);
void AppLED_Exit(void);
#endif
