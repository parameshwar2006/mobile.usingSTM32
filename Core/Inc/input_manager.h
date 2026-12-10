/**
  ******************************************************************************
  * @file    input_manager.h
  * @brief   Unified Non-Blocking Input Manager (Keypad + Touch + Push Buttons).
  ******************************************************************************
  */

#ifndef INC_INPUT_MANAGER_H_
#define INC_INPUT_MANAGER_H_

#include <stdint.h>
#include <stdbool.h>

#define INPUT_QUEUE_SIZE 24U

typedef enum {
    INPUT_NONE = 0,
    INPUT_UP,
    INPUT_DOWN,
    INPUT_LEFT,
    INPUT_RIGHT,
    INPUT_SELECT,
    INPUT_BACK,
    INPUT_HOME,
    INPUT_PAUSE,
    INPUT_ACTION,
    INPUT_NUMERIC
} InputEventType_t;

typedef enum {
    INPUT_SRC_NONE = 0,
    INPUT_SRC_KEYPAD,
    INPUT_SRC_TOUCH,
    INPUT_SRC_BUTTON
} InputSource_t;

typedef enum {
    INPUT_CTX_MENU = 0,
    INPUT_CTX_GAME,
    INPUT_CTX_NUMERIC
} InputContext_t;

typedef struct {
    InputEventType_t type;
    InputSource_t    source;
    char             raw_key;     /* Keypad ASCII char if from keypad, else '\0' */
    bool             is_repeat;
    bool             is_long;
} InputEvent_t;

void           InputManager_Init(void);
void           InputManager_Update(void);
bool           InputManager_GetEvent(InputEvent_t *evt);
void           InputManager_ClearQueue(void);
void           InputManager_SetContext(InputContext_t ctx);
InputContext_t InputManager_GetContext(void);
uint8_t        InputManager_GetQueueCount(void);

/* Real-time held states for smooth arcade gameplay */
bool InputManager_IsUpHeld(void);
bool InputManager_IsDownHeld(void);
bool InputManager_IsLeftHeld(void);
bool InputManager_IsRightHeld(void);
bool InputManager_IsActionHeld(void);

#endif /* INC_INPUT_MANAGER_H_ */
