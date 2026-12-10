#ifndef INC_APP_MONITOR_H_
#define INC_APP_MONITOR_H_
#include "input_manager.h"
void AppMonitor_Init(void);
void AppMonitor_Enter(void);
void AppMonitor_HandleInput(const InputEvent_t *evt);
void AppMonitor_Update(void);
void AppMonitor_Render(void);
void AppMonitor_Exit(void);
#endif
