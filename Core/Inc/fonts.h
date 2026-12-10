/**
  ******************************************************************************
  * @file    fonts.h
  * @brief   Lightweight Flash-resident bitmap fonts for ST7735 TFT display.
  ******************************************************************************
  */

#ifndef INC_FONTS_H_
#define INC_FONTS_H_

#include <stdint.h>

typedef struct {
    uint8_t width;
    uint8_t height;
    const uint8_t *data; /* Column-major or row-major packed glyph data */
} FontDef_t;

extern const FontDef_t Font_5x7;
extern const FontDef_t Font_7x10;

#endif /* INC_FONTS_H_ */
