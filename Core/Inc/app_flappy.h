#ifndef INC_APP_FLAPPY_H_
#define INC_APP_FLAPPY_H_
#include "input_manager.h"
void AppFlappy_Init(void);
void AppFlappy_Enter(void);
void AppFlappy_HandleInput(const InputEvent_t *evt);
void AppFlappy_Update(void);
void AppFlappy_Render(void);
void AppFlappy_Exit(void);
#endif
