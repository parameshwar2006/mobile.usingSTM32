/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : STM32 SMART PLAY OS V2.0 - Main Entry Point & Cooperative Loop.
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */
#include "st7735.h"
#include "keypad.h"
#include "touch.h"
#include "buttons.h"
#include "buzzer.h"
#include "led.h"
#include "settings.h"
#include "input_manager.h"
#include "menu.h"
#include "app_manager.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef  hadc1;
RTC_HandleTypeDef  hrtc;
SPI_HandleTypeDef  hspi1;
TIM_HandleTypeDef  htim3;
UART_HandleTypeDef huart2;

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_TIM3_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_RTC_Init(void);

/* USER CODE BEGIN 0 */
void UART_Log(const char *fmt, ...)
{
    char buf[128];
    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (len > 0) {
        if (len > (int)sizeof(buf)) {
            len = (int)sizeof(buf);
        }
        HAL_UART_Transmit(&huart2, (uint8_t *)buf, (uint16_t)len, 50U);
    }
}

static uint32_t read_adc_channel(uint32_t channel)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel      = channel;
    sConfig.Rank         = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_84CYCLES;
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK) {
        return 0U;
    }

    uint32_t sum = 0U;
    for (uint8_t i = 0U; i < 4U; i++) {
        if (HAL_ADC_Start(&hadc1) != HAL_OK) {
            return 0U;
        }
        if (HAL_ADC_PollForConversion(&hadc1, 10U) != HAL_OK) {
            HAL_ADC_Stop(&hadc1);
            return 0U;
        }
        sum += HAL_ADC_GetValue(&hadc1);
        HAL_ADC_Stop(&hadc1);
    }
    return ((sum >> 2U) * 100U) / 4095U;
}

uint32_t Pot_ReadPercent(void)
{
    return read_adc_channel(ADC_CHANNEL_0);
}

uint32_t Light_ReadPercent(void)
{
    return read_adc_channel(ADC_CHANNEL_9);
}

bool Pot_PollChanged(uint8_t *last_pct, uint8_t threshold, uint8_t *out_pct)
{
    if (!g_settings.pot_enabled || last_pct == NULL) {
        return false;
    }
    uint8_t cur = (uint8_t)Pot_ReadPercent();
    uint8_t diff = (cur > *last_pct) ? (uint8_t)(cur - *last_pct) : (uint8_t)(*last_pct - cur);
    if (diff >= threshold) {
        *last_pct = cur;
        if (out_pct != NULL) {
            *out_pct = cur;
        }
        return true;
    }
    return false;
}
/* USER CODE END 0 */

int main(void)
{
    /* 1. HAL & System Clock Initialization (84 MHz HSI PLL) */
    HAL_Init();
    SystemClock_Config();

    /* 2. Peripheral Initialization */
    MX_GPIO_Init();
    MX_SPI1_Init();
    MX_TIM3_Init();
    MX_USART2_UART_Init();
    MX_ADC1_Init();
    MX_RTC_Init();

    /* USER CODE BEGIN 2 */
    UART_Log("\r\n========================================\r\n");
    UART_Log("STM32 SMART PLAY OS V2.0 @ %lu Hz\r\n", (unsigned long)HAL_RCC_GetSysClockFreq());

    /* 3. TFT Reset & ST7735 Initialization (must succeed before UI) */
    ST7735_Init(&hspi1);
    if (!ST7735_IsInitialized()) {
        Error_Handler();
    }
    /* Increase SPI1 clock from /16 (5.25 MHz) to /8 (10.5 MHz) after safe init */
    __HAL_SPI_DISABLE(&hspi1);
    MODIFY_REG(hspi1.Instance->CR1, SPI_CR1_BR_Msk, SPI_BAUDRATEPRESCALER_8);
    __HAL_SPI_ENABLE(&hspi1);

    /* 4. Input, Output & Settings Initialization (InputManager active immediately) */
    Keypad_Init();
    Buttons_Init();
    Touch_Init();
    LED_Init();
    Buzzer_Init(&htim3, 0U);
    Settings_Init();
    InputManager_Init();

    UART_Log("Buttons mode: B1=%s B2=%s B3=%s B4=%s\r\n",
             Buttons_IsActiveLow(BTN_ID_UP) ? "AL" : "AH",
             Buttons_IsActiveLow(BTN_ID_DOWN) ? "AL" : "AH",
             Buttons_IsActiveLow(BTN_ID_SELECT) ? "AL" : "AH",
             Buttons_IsActiveLow(BTN_ID_BACK) ? "AL" : "AH");

    /* 5. Animated V2.0 Startup Sequence (~2.3s, non-blocking input/LED/buzzer) */
    Menu_ShowBootScreen();

    /* 6. Enter 18-App Graphical OS Home Screen */
    AppManager_Init();
    UART_Log("Boot complete. Entering SMART PLAY OS V2.0 loop.\r\n");
    /* USER CODE END 2 */

    while (1)
    {
        /* USER CODE BEGIN 3 */
        InputManager_Update();
        Buzzer_Update();
        LED_Update();
        AppManager_ProcessInput();
        AppManager_Update();
        AppManager_Render();
        /* USER CODE END 3 */
    }
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

    RCC_OscInitStruct.OscillatorType      = RCC_OSCILLATORTYPE_HSI | RCC_OSCILLATORTYPE_LSI;
    RCC_OscInitStruct.HSIState            = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.LSIState            = RCC_LSI_ON;
    RCC_OscInitStruct.PLL.PLLState        = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource       = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM            = 16;
    RCC_OscInitStruct.PLL.PLLN            = 336;
    RCC_OscInitStruct.PLL.PLLP            = RCC_PLLP_DIV4;
    RCC_OscInitStruct.PLL.PLLQ            = 7;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                       RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_ADC1_Init(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    hadc1.Instance                   = ADC1;
    hadc1.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution            = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode          = DISABLE;
    hadc1.Init.ContinuousConvMode    = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion       = 1;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
    if (HAL_ADC_Init(&hadc1) != HAL_OK) {
        Error_Handler();
    }

    sConfig.Channel      = ADC_CHANNEL_0;
    sConfig.Rank         = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_84CYCLES;
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_RTC_Init(void)
{
    hrtc.Instance            = RTC;
    hrtc.Init.HourFormat     = RTC_HOURFORMAT_24;
    hrtc.Init.AsynchPrediv   = 127;
    hrtc.Init.SynchPrediv    = 255;
    hrtc.Init.OutPut         = RTC_OUTPUT_DISABLE;
    hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
    hrtc.Init.OutPutType     = RTC_OUTPUT_TYPE_OPENDRAIN;
    if (HAL_RTC_Init(&hrtc) != HAL_OK) {
        /* Fallback to software tick clock in app_clock.c if LSI/RTC fails */
    }
}

static void MX_SPI1_Init(void)
{
    /* Transmit-only 1-line master; CS is PB6 on the carrier board */
    hspi1.Instance               = SPI1;
    hspi1.Init.Mode              = SPI_MODE_MASTER;
    hspi1.Init.Direction         = SPI_DIRECTION_1LINE;
    hspi1.Init.DataSize          = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity       = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase          = SPI_PHASE_1EDGE;
    hspi1.Init.NSS               = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
    hspi1.Init.FirstBit          = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode            = SPI_TIMODE_DISABLE;
    hspi1.Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE;
    hspi1.Init.CRCPolynomial     = 10;
    if (HAL_SPI_Init(&hspi1) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_TIM3_Init(void)
{
    htim3.Instance               = TIM3;
    htim3.Init.Prescaler         = 83;
    htim3.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim3.Init.Period            = 499;
    htim3.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    if (HAL_TIM_Base_Init(&htim3) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_USART2_UART_Init(void)
{
    huart2.Instance          = USART2;
    huart2.Init.BaudRate     = 115200;
    huart2.Init.WordLength   = UART_WORDLENGTH_8B;
    huart2.Init.StopBits     = UART_STOPBITS_1;
    huart2.Init.Parity       = UART_PARITY_NONE;
    huart2.Init.Mode         = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart2) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    /* Keep Carrier Board Relays safely OFF (PD2=Relay1, PB12=Relay2) */
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_WritePin(RELAY_1_GPIO_Port, RELAY_1_Pin, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin = RELAY_1_Pin;
    HAL_GPIO_Init(RELAY_1_GPIO_Port, &GPIO_InitStruct);
    HAL_GPIO_WritePin(RELAY_2_GPIO_Port, RELAY_2_Pin, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin = RELAY_2_Pin;
    HAL_GPIO_Init(RELAY_2_GPIO_Port, &GPIO_InitStruct);

    /* RGB LED: PC3=R, PC0=G, PC2=B (Off initially) */
    HAL_GPIO_WritePin(GPIOC, RGB_R_Pin | RGB_G_Pin | RGB_B_Pin, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin = RGB_R_Pin | RGB_G_Pin | RGB_B_Pin;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* TFT Control Pins: PA9=D/C (Low), PB6=CS (High), PC7=RST (High) */
    HAL_GPIO_WritePin(TFT_DC_GPIO_Port, TFT_DC_Pin, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin   = TFT_DC_Pin;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(TFT_DC_GPIO_Port, &GPIO_InitStruct);

    HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_SET);
    GPIO_InitStruct.Pin   = TFT_CS_Pin;
    HAL_GPIO_Init(TFT_CS_GPIO_Port, &GPIO_InitStruct);

    HAL_GPIO_WritePin(TFT_RST_GPIO_Port, TFT_RST_Pin, GPIO_PIN_SET);
    GPIO_InitStruct.Pin   = TFT_RST_Pin;
    HAL_GPIO_Init(TFT_RST_GPIO_Port, &GPIO_InitStruct);

    /* Buzzer Output: PA4 (Off initially) */
    HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin   = BUZZER_Pin;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(BUZZER_GPIO_Port, &GPIO_InitStruct);

    /* LEDs: LED1=PC1, LED2=PB0, LED3=PB10, LED4=PA1 (Off initially) */
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin = LED_RED_Pin;
    HAL_GPIO_Init(LED_RED_GPIO_Port, &GPIO_InitStruct);

    HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin | LED_BLUE_Pin, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin = LED_GREEN_Pin | LED_BLUE_Pin;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    HAL_GPIO_WritePin(LED_YELLOW_GPIO_Port, LED_YELLOW_Pin, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin = LED_YELLOW_Pin;
    HAL_GPIO_Init(LED_YELLOW_GPIO_Port, &GPIO_InitStruct);

    /* Keypad Rows: PA10, PB15, PB14, PB13 Open-Drain Output, initialized HIGH (Hi-Z) */
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_WritePin(KEY_R1_GPIO_Port, KEY_R1_Pin, GPIO_PIN_SET);
    GPIO_InitStruct.Pin = KEY_R1_Pin;
    HAL_GPIO_Init(KEY_R1_GPIO_Port, &GPIO_InitStruct);

    HAL_GPIO_WritePin(GPIOB, KEY_R2_Pin | KEY_R3_Pin | KEY_R4_Pin, GPIO_PIN_SET);
    GPIO_InitStruct.Pin = KEY_R2_Pin | KEY_R3_Pin | KEY_R4_Pin;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* Keypad Columns: PB3, PC4, PB5 Input Pull-Up */
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Pin  = KEY_C1_Pin | KEY_C3_Pin;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    GPIO_InitStruct.Pin  = KEY_C2_Pin;
    HAL_GPIO_Init(KEY_C2_GPIO_Port, &GPIO_InitStruct);

    /* Touch Sensor: PC8 Input NoPull */
    GPIO_InitStruct.Pin  = TOUCH_1_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(TOUCH_1_GPIO_Port, &GPIO_InitStruct);

    /* Push Buttons: PB8, PB9, PC6, PC5 Input Pull-Up (auto-calibrated in Buttons_Init) */
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Pin  = BTN_UP_Pin | BTN_SELECT_Pin;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    GPIO_InitStruct.Pin  = BTN_DOWN_Pin | BTN_BACK_Pin;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {
        HAL_GPIO_TogglePin(LED_RED_GPIO_Port, LED_RED_Pin);
        for (volatile uint32_t i = 0U; i < 400000U; i++) {
            __NOP();
        }
    }
}
