#ifndef INC_APP_CALCULATOR_H_
#define INC_APP_CALCULATOR_H_
#include "input_manager.h"
void AppCalculator_Init(void);
void AppCalculator_Enter(void);
void AppCalculator_HandleInput(const InputEvent_t *evt);
void AppCalculator_Update(void);
void AppCalculator_Render(void);
void AppCalculator_Exit(void);
#endif
