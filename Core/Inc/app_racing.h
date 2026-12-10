#ifndef INC_APP_RACING_H_
#define INC_APP_RACING_H_
#include "input_manager.h"
void AppRacing_Init(void);
void AppRacing_Enter(void);
void AppRacing_HandleInput(const InputEvent_t *evt);
void AppRacing_Update(void);
void AppRacing_Render(void);
void AppRacing_Exit(void);
#endif
