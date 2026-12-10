/**
  ******************************************************************************
  * @file    input_manager.c
  * @brief   Unified Input Queue Combining Matrix Keypad, TTP223 Touch, and Buttons.
  ******************************************************************************
  */

#include "input_manager.h"
#include "keypad.h"
#include "touch.h"
#include "buttons.h"
#include "led.h"

static InputEvent_t   s_queue[INPUT_QUEUE_SIZE];
static uint8_t        s_head = 0U;
static uint8_t        s_tail = 0U;
static InputContext_t s_ctx  = INPUT_CTX_MENU;

static void push_input(InputEventType_t type, InputSource_t src, char raw_key, bool rep, bool lng)
{
    if (type == INPUT_NONE) {
        return;
    }
    uint8_t next = (uint8_t)((s_head + 1U) % INPUT_QUEUE_SIZE);
    if (next == s_tail) {
        s_tail = (uint8_t)((s_tail + 1U) % INPUT_QUEUE_SIZE);
    }
    s_queue[s_head].type      = type;
    s_queue[s_head].source    = src;
    s_queue[s_head].raw_key   = raw_key;
    s_queue[s_head].is_repeat = rep;
    s_queue[s_head].is_long   = lng;
    s_head = next;

    LED_Pulse(LED_ID_YELLOW, 35U);
}

static InputEventType_t map_keypad_char(char ch)
{
    if (s_ctx == INPUT_CTX_NUMERIC) {
        if ((ch >= '0' && ch <= '9') || ch == '*' || ch == '#') {
            return INPUT_NUMERIC;
        }
        return INPUT_NONE;
    }

    switch (ch) {
        case '2': return INPUT_UP;
        case '8': return INPUT_DOWN;
        case '4': return INPUT_LEFT;
        case '6': return INPUT_RIGHT;
        case '5': return INPUT_SELECT;
        case '#': return INPUT_SELECT;
        case '*': return INPUT_BACK;
        case '0': return (s_ctx == INPUT_CTX_GAME) ? INPUT_PAUSE : INPUT_ACTION;
        default:  return INPUT_NUMERIC;
    }
}

void InputManager_Init(void)
{
    s_head = 0U;
    s_tail = 0U;
    s_ctx  = INPUT_CTX_MENU;
}

void InputManager_ClearQueue(void)
{
    s_head = 0U;
    s_tail = 0U;
}

void InputManager_SetContext(InputContext_t ctx)
{
    s_ctx = ctx;
}

InputContext_t InputManager_GetContext(void)
{
    return s_ctx;
}

uint8_t InputManager_GetQueueCount(void)
{
    return (uint8_t)((s_head + INPUT_QUEUE_SIZE - s_tail) % INPUT_QUEUE_SIZE);
}

void InputManager_Update(void)
{
    Keypad_Update();
    Touch_Update();
    Buttons_Update();

    KeypadEvent_t ke;
    while (Keypad_GetEvent(&ke)) {
        if (ke.type == KEYPAD_EVT_PRESS || ke.type == KEYPAD_EVT_REPEAT || ke.type == KEYPAD_EVT_LONG_PRESS) {
            bool rep = (ke.type == KEYPAD_EVT_REPEAT);
            bool lng = (ke.type == KEYPAD_EVT_LONG_PRESS);
            /* In numeric mode, suppress repeat on non-navigation keys to prevent double digits */
            if (s_ctx == INPUT_CTX_NUMERIC && rep) {
                continue;
            }
            if (lng && ke.key == '*') {
                push_input(INPUT_HOME, INPUT_SRC_KEYPAD, ke.key, false, true);
            } else if (lng && (ke.key == '0' || ke.key == '#')) {
                push_input(INPUT_ACTION, INPUT_SRC_KEYPAD, ke.key, false, true);
            } else if (!lng) {
                InputEventType_t mapped = map_keypad_char(ke.key);
                push_input(mapped, INPUT_SRC_KEYPAD, ke.key, rep, false);
            }
        }
    }

    TouchEvent_t te;
    while (Touch_GetEvent(&te)) {
        if (te.id == TOUCH_ID_1) {
            if (te.type == TOUCH_EVT_SHORT_PRESS) {
                push_input(INPUT_SELECT, INPUT_SRC_TOUCH, '\0', false, false);
            } else if (te.type == TOUCH_EVT_LONG_PRESS) {
                push_input(INPUT_HOME, INPUT_SRC_TOUCH, '\0', false, true);
            }
        }
    }

    ButtonEvent_t be;
    while (Buttons_GetEvent(&be)) {
        if (be.type == BTN_EVT_PRESS || be.type == BTN_EVT_REPEAT || be.type == BTN_EVT_LONG_PRESS) {
            bool rep = (be.type == BTN_EVT_REPEAT);
            bool lng = (be.type == BTN_EVT_LONG_PRESS);
            if (lng && be.id == BTN_ID_BACK) {
                push_input(INPUT_HOME, INPUT_SRC_BUTTON, '\0', false, true);
            } else if (lng && be.id == BTN_ID_SELECT) {
                InputEventType_t ev = (s_ctx == INPUT_CTX_GAME) ? INPUT_PAUSE : INPUT_ACTION;
                push_input(ev, INPUT_SRC_BUTTON, '\0', false, true);
            } else if (!lng) {
                InputEventType_t ev = INPUT_NONE;
                switch (be.id) {
                    case BTN_ID_UP:     ev = INPUT_UP;     break;
                    case BTN_ID_DOWN:   ev = INPUT_DOWN;   break;
                    case BTN_ID_SELECT: ev = INPUT_SELECT; break;
                    case BTN_ID_BACK:   ev = INPUT_BACK;   break;
                    default: break;
                }
                push_input(ev, INPUT_SRC_BUTTON, '\0', rep, false);
            }
        }
    }
}

bool InputManager_GetEvent(InputEvent_t *evt)
{
    if (evt == NULL || s_head == s_tail) {
        return false;
    }
    *evt = s_queue[s_tail];
    s_tail = (uint8_t)((s_tail + 1U) % INPUT_QUEUE_SIZE);
    return true;
}

bool InputManager_IsUpHeld(void)
{
    return Keypad_IsPressed('2') || Buttons_IsPressed(BTN_ID_UP);
}

bool InputManager_IsDownHeld(void)
{
    return Keypad_IsPressed('8') || Buttons_IsPressed(BTN_ID_DOWN);
}

bool InputManager_IsLeftHeld(void)
{
    return Keypad_IsPressed('4');
}

bool InputManager_IsRightHeld(void)
{
    return Keypad_IsPressed('6');
}

bool InputManager_IsActionHeld(void)
{
    return Keypad_IsPressed('5') || Keypad_IsPressed('#') ||
           Buttons_IsPressed(BTN_ID_SELECT) || Touch_IsTouched(TOUCH_ID_1);
}
