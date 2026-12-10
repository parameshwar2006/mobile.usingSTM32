/**
  ******************************************************************************
  * @file    app_manager.h
  * @brief   Finite-State Machine & 18-App Lifecycle Dispatcher (V2.0).
  ******************************************************************************
  */

#ifndef INC_APP_MANAGER_H_
#define INC_APP_MANAGER_H_

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    SYSTEM_BOOT = 0,
    SYSTEM_STANDBY,
    SYSTEM_HOME,
    SYSTEM_APP_RUNNING,
    SYSTEM_APP_PAUSED,
    SYSTEM_SETTINGS,
    SYSTEM_ERROR
} SystemState_t;

typedef struct {
    uint8_t     id;
    const char *name;
    void (*init)(void);
    void (*enter)(void);
    void (*update)(void);
    void (*render)(void);
    void (*handle_input)(void *evt);
    void (*exit)(void);
    bool supports_pause;
    bool is_settings_app;
    uint8_t input_context;
} AppDescriptor_t;

void          AppManager_Init(void);
void          AppManager_ProcessInput(void);
void          AppManager_Update(void);
void          AppManager_Render(void);
void          AppManager_LaunchApp(uint8_t app_index);
void          AppManager_ReturnHome(void);
SystemState_t AppManager_GetState(void);
void          AppManager_SetState(SystemState_t state);
const char   *AppManager_GetActiveAppName(void);

#endif /* INC_APP_MANAGER_H_ */
