#ifndef INC_APP_STOPWATCH_H_
#define INC_APP_STOPWATCH_H_
#include "input_manager.h"
void AppStopwatch_Init(void);
void AppStopwatch_Enter(void);
void AppStopwatch_HandleInput(const InputEvent_t *evt);
void AppStopwatch_Update(void);
void AppStopwatch_Render(void);
void AppStopwatch_Exit(void);
#endif
