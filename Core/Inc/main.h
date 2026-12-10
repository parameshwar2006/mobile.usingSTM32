/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   Contains application-wide pin mappings and peripheral handles.
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

/* Exported variables --------------------------------------------------------*/
extern SPI_HandleTypeDef  hspi1;
extern TIM_HandleTypeDef  htim3;
extern UART_HandleTypeDef huart2;
extern ADC_HandleTypeDef  hadc1;
extern RTC_HandleTypeDef  hrtc;

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* Shared diagnostic UART printf helper & ADC readouts */
void UART_Log(const char *fmt, ...);
uint32_t Pot_ReadPercent(void);
uint32_t Light_ReadPercent(void);
bool Pot_PollChanged(uint8_t *last_pct, uint8_t threshold, uint8_t *out_pct);

/* Private defines (STM32F401RE Nucleo Carrier Board Pin Map) --------------*/
#define POT_ADC_Pin          GPIO_PIN_0
#define POT_ADC_GPIO_Port    GPIOA
#define LIGHT_ADC_Pin        GPIO_PIN_1
#define LIGHT_ADC_GPIO_Port  GPIOB

#define USART_TX_Pin         GPIO_PIN_2
#define USART_TX_GPIO_Port   GPIOA
#define USART_RX_Pin         GPIO_PIN_3
#define USART_RX_GPIO_Port   GPIOA

#define BUZZER_Pin           GPIO_PIN_4
#define BUZZER_GPIO_Port     GPIOA

#define TFT_SCK_Pin          GPIO_PIN_5
#define TFT_SCK_GPIO_Port    GPIOA
#define TFT_MOSI_Pin         GPIO_PIN_7
#define TFT_MOSI_GPIO_Port   GPIOA
#define TFT_DC_Pin           GPIO_PIN_9
#define TFT_DC_GPIO_Port     GPIOA
#define TFT_CS_Pin           GPIO_PIN_6
#define TFT_CS_GPIO_Port     GPIOB
#define TFT_RST_Pin          GPIO_PIN_7
#define TFT_RST_GPIO_Port    GPIOC

/* 4x3 Matrix Keypad Rows (Open-Drain Output) & Columns (Input Pull-Up) */
#define KEY_R1_Pin           GPIO_PIN_10
#define KEY_R1_GPIO_Port     GPIOA
#define KEY_R2_Pin           GPIO_PIN_15
#define KEY_R2_GPIO_Port     GPIOB
#define KEY_R3_Pin           GPIO_PIN_14
#define KEY_R3_GPIO_Port     GPIOB
#define KEY_R4_Pin           GPIO_PIN_13
#define KEY_R4_GPIO_Port     GPIOB

#define KEY_C1_Pin           GPIO_PIN_3
#define KEY_C1_GPIO_Port     GPIOB
#define KEY_C2_Pin           GPIO_PIN_4
#define KEY_C2_GPIO_Port     GPIOC
#define KEY_C3_Pin           GPIO_PIN_5
#define KEY_C3_GPIO_Port     GPIOB

/* Capacitive Touch Sensor (PC8) */
#define TOUCH_1_Pin          GPIO_PIN_8
#define TOUCH_1_GPIO_Port    GPIOC

/* Push Buttons (Carrier Board Buttons 1..4: PB8, PC6, PB9, PC5) */
#define BTN_UP_Pin           GPIO_PIN_8
#define BTN_UP_GPIO_Port     GPIOB
#define BTN_DOWN_Pin         GPIO_PIN_6
#define BTN_DOWN_GPIO_Port   GPIOC
#define BTN_SELECT_Pin       GPIO_PIN_9
#define BTN_SELECT_GPIO_Port GPIOB
#define BTN_BACK_Pin         GPIO_PIN_5
#define BTN_BACK_GPIO_Port   GPIOC

/* Status & Game Feedback LEDs (Carrier Board LED1..4: PC1, PB0, PB10, PA1) */
#define LED_RED_Pin          GPIO_PIN_1
#define LED_RED_GPIO_Port    GPIOC
#define LED_GREEN_Pin        GPIO_PIN_0
#define LED_GREEN_GPIO_Port  GPIOB
#define LED_BLUE_Pin         GPIO_PIN_10
#define LED_BLUE_GPIO_Port   GPIOB
#define LED_YELLOW_Pin       GPIO_PIN_1
#define LED_YELLOW_GPIO_Port GPIOA

/* Carrier Board RGB LED (PC3=R, PC0=G, PC2=B) & Safe Relay Pins (PD2, PB12) */
#define RGB_R_Pin            GPIO_PIN_3
#define RGB_R_GPIO_Port      GPIOC
#define RGB_G_Pin            GPIO_PIN_0
#define RGB_G_GPIO_Port      GPIOC
#define RGB_B_Pin            GPIO_PIN_2
#define RGB_B_GPIO_Port      GPIOC
#define RELAY_1_Pin          GPIO_PIN_2
#define RELAY_1_GPIO_Port    GPIOD
#define RELAY_2_Pin          GPIO_PIN_12
#define RELAY_2_GPIO_Port    GPIOB

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
