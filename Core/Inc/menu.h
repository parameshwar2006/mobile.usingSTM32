/**
  ******************************************************************************
  * @file    menu.h
  * @brief   18-App 3-Page Home Screen & V2.0 Boot Screen for STM32 SMART PLAY OS.
  ******************************************************************************
  */

#ifndef INC_MENU_H_
#define INC_MENU_H_

#include "input_manager.h"
#include <stdint.h>
#include <stdbool.h>

#define MENU_APP_COUNT 18U
#define MENU_PAGE_COUNT 3U

typedef struct {
    const char *short_name;
    const char *full_name;
} MenuAppInfo_t;

void    Menu_ShowBootScreen(void);
void    Menu_HomeScreenRequestRedraw(void);
void    Menu_HomeScreenRender(void);
void    Menu_Init(void);
void    Menu_RequestFullRedraw(void);
int8_t  Menu_ProcessInput(const InputEvent_t *evt);
void    Menu_Update(void);
void    Menu_Render(void);
uint8_t Menu_GetSelectedIndex(void);
void    Menu_SetSelectedIndex(uint8_t idx);

#endif /* INC_MENU_H_ */
