#ifndef INC_APP_PONG_H_
#define INC_APP_PONG_H_
#include "input_manager.h"
void AppPong_Init(void);
void AppPong_Enter(void);
void AppPong_HandleInput(const InputEvent_t *evt);
void AppPong_Update(void);
void AppPong_Render(void);
void AppPong_Exit(void);
#endif
