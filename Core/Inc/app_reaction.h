#ifndef INC_APP_REACTION_H_
#define INC_APP_REACTION_H_
#include "input_manager.h"
void AppReaction_Init(void);
void AppReaction_Enter(void);
void AppReaction_HandleInput(const InputEvent_t *evt);
void AppReaction_Update(void);
void AppReaction_Render(void);
void AppReaction_Exit(void);
#endif
