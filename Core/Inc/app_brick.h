#ifndef INC_APP_BRICK_H_
#define INC_APP_BRICK_H_
#include "input_manager.h"
void AppBrick_Init(void);
void AppBrick_Enter(void);
void AppBrick_HandleInput(const InputEvent_t *evt);
void AppBrick_Update(void);
void AppBrick_Render(void);
void AppBrick_Exit(void);
#endif
