/**
  ******************************************************************************
  * @file    keypad.h
  * @brief   Non-blocking 4x3 Matrix Keypad Driver with Open-Drain Scanning & Diagnostics.
  ******************************************************************************
  */

#ifndef INC_KEYPAD_H_
#define INC_KEYPAD_H_

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

#define KEYPAD_ROWS               4U
#define KEYPAD_COLS               3U
#define KEYPAD_KEY_COUNT          (KEYPAD_ROWS * KEYPAD_COLS)
#define KEYPAD_DEBOUNCE_MS        12U
#define KEYPAD_LONG_PRESS_MS      650U
#define KEYPAD_REPEAT_DELAY_MS    420U
#define KEYPAD_REPEAT_RATE_MS     140U
#define KEYPAD_EVENT_QUEUE_SIZE   16U

typedef enum {
    KEYPAD_EVT_NONE = 0,
    KEYPAD_EVT_PRESS,
    KEYPAD_EVT_REPEAT,
    KEYPAD_EVT_LONG_PRESS,
    KEYPAD_EVT_RELEASE
} KeypadEventType_t;

typedef struct {
    KeypadEventType_t type;
    char              key;
    uint8_t           row;       /* 0..3 */
    uint8_t           col;       /* 0..3 */
    uint32_t          duration_ms;
} KeypadEvent_t;

typedef struct {
    char     last_key;
    uint8_t  last_row;          /* 0..3, 0xFF if none */
    uint8_t  last_col;          /* 0..3, 0xFF if none */
    uint8_t  raw_row_mask;      /* Bits 0..3: current row output states */
    uint8_t  raw_col_mask;      /* Bits 0..3: resting column GPIO states (1=HIGH pull-up) */
    uint32_t press_count;
    uint32_t last_duration_ms;
    bool     currently_pressed;
    bool     multi_key_detected;
    uint16_t tested_keys_mask;  /* Bit (row*4 + col) set when key has been pressed */
    uint8_t  tested_keys_total; /* 0..16 */
} KeypadDiag_t;

void    Keypad_Init(void);
void    Keypad_SetRepeatTiming(uint16_t delay_ms, uint16_t rate_ms);
void    Keypad_Update(void);
bool    Keypad_GetEvent(KeypadEvent_t *evt);
char    Keypad_GetKey(void);
bool    Keypad_IsPressed(char key);
void    Keypad_GetDiag(KeypadDiag_t *diag);
void    Keypad_ResetDiag(void);
void    Keypad_Test(void); /* Standalone interactive diagnostic screen + USART2 output */

#endif /* INC_KEYPAD_H_ */
