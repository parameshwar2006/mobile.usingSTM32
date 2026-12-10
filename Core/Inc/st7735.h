/**
  ******************************************************************************
  * @file    st7735.h
  * @brief   ST7735 / ST7735S 1.8" 128x160 SPI TFT LCD Driver (RGB565).
  ******************************************************************************
  */

#ifndef INC_ST7735_H_
#define INC_ST7735_H_

#include "main.h"
#include "fonts.h"
#include <stdint.h>
#include <stdbool.h>

/* Default Landscape logical dimensions (rotation = 1 or 3) */
#define ST7735_PHYS_WIDTH    128U
#define ST7735_PHYS_HEIGHT   160U

/* RGB565 Colour Palette */
#define COLOR_BLACK          0x0000U
#define COLOR_WHITE          0xFFFFU
#define COLOR_RED            0xF800U
#define COLOR_GREEN          0x07E0U
#define COLOR_BLUE           0x001FU
#define COLOR_CYAN           0x07FFU
#define COLOR_MAGENTA        0xF81FU
#define COLOR_YELLOW         0xFFE0U
#define COLOR_ORANGE         0xFD20U
#define COLOR_PURPLE         0x780FU
#define COLOR_PINK           0xF81FU
#define COLOR_NAVY           0x0828U
#define COLOR_DARK_NAVY      0x0044U
#define COLOR_PANEL          0x10A6U
#define COLOR_BORDER         0x296DU
#define COLOR_GRAY           0x8410U
#define COLOR_DARK_GRAY      0x4208U
#define COLOR_LIGHT_GRAY     0xC618U
#define COLOR_LIME           0x87E0U

#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8U) << 8) | (((g) & 0xFCU) << 3) | (((b) & 0xF8U) >> 3)))

void     ST7735_Init(SPI_HandleTypeDef *hspi);
bool     ST7735_IsInitialized(void);
void     ST7735_SetRotation(uint8_t rotation);
uint8_t  ST7735_GetRotation(void);
void     ST7735_SetOffsets(uint8_t x_offset, uint8_t y_offset);
uint16_t ST7735_GetWidth(void);
uint16_t ST7735_GetHeight(void);

void     ST7735_DrawPixel(int16_t x, int16_t y, uint16_t color);
void     ST7735_FillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void     ST7735_FillScreen(uint16_t color);
void     ST7735_DrawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void     ST7735_DrawHLine(int16_t x, int16_t y, int16_t w, uint16_t color);
void     ST7735_DrawVLine(int16_t x, int16_t y, int16_t h, uint16_t color);
void     ST7735_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void     ST7735_DrawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
void     ST7735_FillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
void     ST7735_DrawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color);
void     ST7735_FillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color);

void     ST7735_DrawChar(int16_t x, int16_t y, char ch, uint16_t fg, uint16_t bg, uint8_t size);
void     ST7735_DrawString(int16_t x, int16_t y, const char *str, uint16_t fg, uint16_t bg, uint8_t size);
void     ST7735_DrawBitmap(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *rgb565_data);
void     ST7735_DrawMonoBitmap(int16_t x, int16_t y, int16_t w, int16_t h, const uint8_t *bits, uint16_t fg, uint16_t bg);

void     ST7735_RunStartupSelfTest(void);

#endif /* INC_ST7735_H_ */
