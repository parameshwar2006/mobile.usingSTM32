#ifndef INC_APP_MUSIC_H_
#define INC_APP_MUSIC_H_
#include "input_manager.h"
void AppMusic_Init(void);
void AppMusic_Enter(void);
void AppMusic_HandleInput(const InputEvent_t *evt);
void AppMusic_Update(void);
void AppMusic_Render(void);
void AppMusic_Exit(void);
#endif
