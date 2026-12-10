#ifndef INC_APP_SETTINGS_H_
#define INC_APP_SETTINGS_H_
#include "input_manager.h"
void AppSettings_Init(void);
void AppSettings_Enter(void);
void AppSettings_HandleInput(const InputEvent_t *evt);
void AppSettings_Update(void);
void AppSettings_Render(void);
void AppSettings_Exit(void);
#endif
