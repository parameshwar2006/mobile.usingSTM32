#ifndef INC_APP_MEMORY_H_
#define INC_APP_MEMORY_H_
#include "input_manager.h"
void AppMemory_Init(void);
void AppMemory_Enter(void);
void AppMemory_HandleInput(const InputEvent_t *evt);
void AppMemory_Update(void);
void AppMemory_Render(void);
void AppMemory_Exit(void);
#endif
