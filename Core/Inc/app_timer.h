#ifndef INC_APP_TIMER_H_
#define INC_APP_TIMER_H_
#include "input_manager.h"
void AppTimer_Init(void);
void AppTimer_Enter(void);
void AppTimer_BackgroundTick(void);
void AppTimer_HandleInput(const InputEvent_t *evt);
void AppTimer_Update(void);
void AppTimer_Render(void);
void AppTimer_Exit(void);
#endif
