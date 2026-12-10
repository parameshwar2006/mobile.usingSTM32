#ifndef INC_APP_SPACE_H_
#define INC_APP_SPACE_H_
#include "input_manager.h"
void AppSpace_Init(void);
void AppSpace_Enter(void);
void AppSpace_HandleInput(const InputEvent_t *evt);
void AppSpace_Update(void);
void AppSpace_Render(void);
void AppSpace_Exit(void);
#endif
