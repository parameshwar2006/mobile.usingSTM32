#ifndef INC_APP_SNAKE_H_
#define INC_APP_SNAKE_H_
#include "input_manager.h"
void AppSnake_Init(void);
void AppSnake_Enter(void);
void AppSnake_HandleInput(const InputEvent_t *evt);
void AppSnake_Update(void);
void AppSnake_Render(void);
void AppSnake_Exit(void);
#endif
