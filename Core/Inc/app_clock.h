#ifndef INC_APP_CLOCK_H_
#define INC_APP_CLOCK_H_
#include "input_manager.h"
void AppClock_Init(void);
void AppClock_Enter(void);
void AppClock_BackgroundTick(void);
void AppClock_HandleInput(const InputEvent_t *evt);
void AppClock_Update(void);
void AppClock_Render(void);
void AppClock_Exit(void);
void AppClock_GetTime(uint8_t *h, uint8_t *m, uint8_t *s, bool *alarm_en);
#endif
