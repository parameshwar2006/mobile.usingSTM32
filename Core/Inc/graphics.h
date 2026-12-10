/**
  ******************************************************************************
  * @file    graphics.h
  * @brief   Themed OS GUI Primitives & 18 Vector App Icons (160x128 RGB565).
  ******************************************************************************
  */

#ifndef INC_GRAPHICS_H_
#define INC_GRAPHICS_H_

#include <stdint.h>
#include <stdbool.h>

void GFX_DrawStatusBar(const char *title, bool sound_on, uint32_t uptime_sec);
void GFX_DrawAppTitleBar(const char *title);
void GFX_DrawFooterBar(const char *left_text, const char *right_text);
void GFX_DrawPanel(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t fill, uint16_t border);
void GFX_DrawRoundedTile(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t fill, uint16_t border, uint16_t outer_bg);
void GFX_DrawProgressBar(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t percent, uint16_t fg, uint16_t bg);
void GFX_DrawGradientBanner(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c_top, uint16_t c_bot);
void GFX_DrawAppIcon(int16_t x, int16_t y, uint8_t app_index, bool selected);

#endif /* INC_GRAPHICS_H_ */
