#ifndef INC_APP_TICTACTOE_H_
#define INC_APP_TICTACTOE_H_
#include "input_manager.h"
void AppTicTacToe_Init(void);
void AppTicTacToe_Enter(void);
void AppTicTacToe_HandleInput(const InputEvent_t *evt);
void AppTicTacToe_Update(void);
void AppTicTacToe_Render(void);
void AppTicTacToe_Exit(void);
#endif
