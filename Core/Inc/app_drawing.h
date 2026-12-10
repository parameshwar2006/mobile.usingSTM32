#ifndef INC_APP_DRAWING_H_
#define INC_APP_DRAWING_H_
#include "input_manager.h"
void AppDrawing_Init(void);
void AppDrawing_Enter(void);
void AppDrawing_HandleInput(const InputEvent_t *evt);
void AppDrawing_Update(void);
void AppDrawing_Render(void);
void AppDrawing_Exit(void);
#endif
