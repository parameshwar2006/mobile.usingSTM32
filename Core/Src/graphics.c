/**
  ******************************************************************************
  * @file    graphics.c
  * @brief   Themed Embedded OS UI Renderer & 18 App Icons for SMART PLAY OS V2.0.
  ******************************************************************************
  */

#include "graphics.h"
#include "st7735.h"
#include "settings.h"
#include <stdio.h>

static uint16_t lerp_rgb565(uint16_t c1, uint16_t c2, uint8_t num, uint8_t den)
{
    if (den == 0U) { return c1; }
    int16_t r1 = (int16_t)((c1 >> 11) & 0x1FU), g1 = (int16_t)((c1 >> 5) & 0x3FU), b1 = (int16_t)(c1 & 0x1FU);
    int16_t r2 = (int16_t)((c2 >> 11) & 0x1FU), g2 = (int16_t)((c2 >> 5) & 0x3FU), b2 = (int16_t)(c2 & 0x1FU);
    uint16_t r = (uint16_t)(r1 + ((r2 - r1) * num) / den);
    uint16_t g = (uint16_t)(g1 + ((g2 - g1) * num) / den);
    uint16_t b = (uint16_t)(b1 + ((b2 - b1) * num) / den);
    return (uint16_t)((r << 11) | (g << 5) | b);
}

void GFX_DrawGradientBanner(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c_top, uint16_t c_bot)
{
    for (int16_t i = 0; i < h; i++) {
        uint16_t c = lerp_rgb565(c_top, c_bot, (uint8_t)i, (uint8_t)(h > 1 ? h - 1 : 1));
        ST7735_DrawHLine(x, y + i, w, c);
    }
}

void GFX_DrawStatusBar(const char *title, bool sound_on, uint32_t uptime_sec)
{
    const ThemePalette_t *th = Settings_GetTheme();
    char buf[16];
    uint32_t mins = (uptime_sec / 60U) % 100U;
    uint32_t secs = uptime_sec % 60U;

    GFX_DrawGradientBanner(0, 0, 160, 13, th->header_bg, th->panel);
    ST7735_DrawHLine(0, 13, 160, th->accent);
    ST7735_DrawString(4, 3, title, COLOR_WHITE, th->header_bg, 1U);
    ST7735_DrawString(100, 3, sound_on ? "SND" : "MUT", sound_on ? COLOR_GREEN : COLOR_RED, th->header_bg, 1U);
    snprintf(buf, sizeof(buf), "%02lu:%02lu", (unsigned long)mins, (unsigned long)secs);
    ST7735_DrawString(126, 3, buf, th->accent, th->header_bg, 1U);
}

void GFX_DrawAppTitleBar(const char *title)
{
    const ThemePalette_t *th = Settings_GetTheme();
    GFX_DrawGradientBanner(0, 0, 160, 13, th->header_bg, th->panel);
    ST7735_DrawHLine(0, 13, 160, th->accent);
    ST7735_DrawString(4, 3, title, th->accent, th->header_bg, 1U);
    ST7735_DrawString(114, 3, "A:HM B:BK", COLOR_LIGHT_GRAY, th->header_bg, 1U);
}

void GFX_DrawFooterBar(const char *left_text, const char *right_text)
{
    const ThemePalette_t *th = Settings_GetTheme();
    ST7735_FillRect(0, 117, 160, 11, th->footer_bg);
    ST7735_DrawHLine(0, 116, 160, th->border);
    if (left_text != NULL) {
        ST7735_DrawString(3, 119, left_text, COLOR_LIGHT_GRAY, th->footer_bg, 1U);
    }
    if (right_text != NULL) {
        ST7735_DrawString(102, 119, right_text, th->accent, th->footer_bg, 1U);
    }
}

void GFX_DrawPanel(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t fill, uint16_t border)
{
    ST7735_FillRect(x, y, w, h, fill);
    ST7735_DrawRect(x, y, w, h, border);
}

void GFX_DrawRoundedTile(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t fill, uint16_t border, uint16_t outer_bg)
{
    ST7735_FillRect(x, y, w, h, fill);
    ST7735_DrawRect(x, y, w, h, border);
    /* Clip 4 corners to create crisp rounded-box appearance */
    ST7735_DrawPixel(x, y, outer_bg);
    ST7735_DrawPixel(x + w - 1, y, outer_bg);
    ST7735_DrawPixel(x, y + h - 1, outer_bg);
    ST7735_DrawPixel(x + w - 1, y + h - 1, outer_bg);
    ST7735_DrawPixel(x + 1, y + 1, border);
    ST7735_DrawPixel(x + w - 2, y + 1, border);
    ST7735_DrawPixel(x + 1, y + h - 2, border);
    ST7735_DrawPixel(x + w - 2, y + h - 2, border);
}

void GFX_DrawProgressBar(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t percent, uint16_t fg, uint16_t bg)
{
    const ThemePalette_t *th = Settings_GetTheme();
    if (percent > 100U) { percent = 100U; }
    ST7735_DrawRect(x, y, w, h, th->accent);
    int16_t inner_w = (int16_t)(((int32_t)(w - 2) * percent) / 100);
    if (inner_w > 0) {
        ST7735_FillRect(x + 1, y + 1, inner_w, h - 2, fg);
    }
    if (inner_w < (w - 2)) {
        ST7735_FillRect(x + 1 + inner_w, y + 1, (w - 2) - inner_w, h - 2, bg);
    }
}

void GFX_DrawAppIcon(int16_t x, int16_t y, uint8_t app_index, bool selected)
{
    const ThemePalette_t *th = Settings_GetTheme();
    uint16_t bg     = selected ? th->panel_sel : th->panel;
    uint16_t border = selected ? th->accent    : th->border;

    GFX_DrawRoundedTile(x, y, 46, 42, bg, border, th->bg);
    if (selected) {
        /* Glow inner rim */
        ST7735_DrawRect(x + 1, y + 1, 44, 40, th->glow);
    }

    int16_t cx = x + 23;
    int16_t cy = y + 16;

    switch (app_index) {
        case 0: /* Turbo Racing 3D */
            ST7735_FillRect(cx - 5, cy - 9, 10, 18, COLOR_RED);
            ST7735_FillRect(cx - 3, cy - 5, 6, 5, COLOR_CYAN);
            ST7735_FillRect(cx - 7, cy - 7, 2, 5, COLOR_DARK_GRAY);
            ST7735_FillRect(cx + 5, cy - 7, 2, 5, COLOR_DARK_GRAY);
            ST7735_FillRect(cx - 7, cy + 2, 2, 5, COLOR_DARK_GRAY);
            ST7735_FillRect(cx + 5, cy + 2, 2, 5, COLOR_DARK_GRAY);
            break;

        case 1: /* Snake */
            ST7735_FillRect(cx - 10, cy + 2, 14, 5, COLOR_GREEN);
            ST7735_FillRect(cx - 1, cy - 6, 5, 13, COLOR_GREEN);
            ST7735_FillRect(cx + 4, cy - 6, 6, 5, COLOR_LIME);
            ST7735_FillCircle(cx - 8, cy - 5, 3, COLOR_RED);
            break;

        case 2: /* Brick Breaker */
            ST7735_FillRect(cx - 13, cy - 9, 8, 4, COLOR_RED);
            ST7735_FillRect(cx - 4,  cy - 9, 8, 4, COLOR_YELLOW);
            ST7735_FillRect(cx + 5,  cy - 9, 8, 4, COLOR_GREEN);
            ST7735_FillRect(cx - 13, cy - 4, 8, 4, COLOR_ORANGE);
            ST7735_FillRect(cx - 4,  cy - 4, 8, 4, COLOR_CYAN);
            ST7735_FillRect(cx + 5,  cy - 4, 8, 4, COLOR_MAGENTA);
            ST7735_FillCircle(cx + 2, cy + 3, 2, COLOR_WHITE);
            ST7735_FillRect(cx - 8, cy + 8, 16, 3, COLOR_CYAN);
            break;

        case 3: /* Pong */
            ST7735_FillRect(cx - 13, cy - 7, 3, 14, COLOR_CYAN);
            ST7735_FillRect(cx + 10, cy - 4, 3, 14, COLOR_ORANGE);
            ST7735_FillCircle(cx, cy - 1, 3, COLOR_WHITE);
            break;

        case 4: /* Space Explorer */
            ST7735_FillTriangle(cx, cy - 10, cx - 8, cy + 7, cx + 8, cy + 7, COLOR_CYAN);
            ST7735_FillTriangle(cx, cy - 5, cx - 3, cy + 4, cx + 3, cy + 4, COLOR_WHITE);
            ST7735_FillRect(cx - 3, cy + 7, 6, 3, COLOR_ORANGE);
            ST7735_DrawPixel(cx - 12, cy - 6, COLOR_YELLOW);
            ST7735_DrawPixel(cx + 11, cy - 3, COLOR_YELLOW);
            break;

        case 5: /* Flappy Wing */
            ST7735_FillCircle(cx - 1, cy, 7, COLOR_YELLOW);
            ST7735_FillCircle(cx + 2, cy - 2, 2, COLOR_WHITE);
            ST7735_DrawPixel(cx + 3, cy - 2, COLOR_BLACK);
            ST7735_FillRect(cx + 5, cy, 5, 3, COLOR_ORANGE);
            ST7735_FillRect(cx - 6, cy + 1, 6, 3, COLOR_WHITE);
            break;

        case 6: /* Calculator */
            ST7735_FillRect(cx - 9, cy - 10, 18, 20, COLOR_BLUE);
            ST7735_FillRect(cx - 7, cy - 8, 14, 5, COLOR_CYAN);
            ST7735_FillRect(cx - 7, cy - 1, 3, 3, COLOR_WHITE);
            ST7735_FillRect(cx - 2, cy - 1, 3, 3, COLOR_WHITE);
            ST7735_FillRect(cx + 3, cy - 1, 3, 3, COLOR_ORANGE);
            ST7735_FillRect(cx - 7, cy + 4, 3, 3, COLOR_WHITE);
            ST7735_FillRect(cx - 2, cy + 4, 3, 3, COLOR_WHITE);
            ST7735_FillRect(cx + 3, cy + 4, 3, 3, COLOR_GREEN);
            break;

        case 7: /* Digital Clock */
            ST7735_DrawCircle(cx, cy, 10, COLOR_CYAN);
            ST7735_DrawLine(cx, cy, cx, cy - 6, COLOR_WHITE);
            ST7735_DrawLine(cx, cy, cx + 5, cy + 2, COLOR_YELLOW);
            break;

        case 8: /* Stopwatch */
            ST7735_FillRect(cx - 2, cy - 11, 4, 2, COLOR_ORANGE);
            ST7735_DrawCircle(cx, cy, 9, COLOR_GREEN);
            ST7735_DrawLine(cx, cy, cx + 4, cy - 5, COLOR_RED);
            break;

        case 9: /* Countdown Timer */
            ST7735_FillTriangle(cx - 7, cy - 9, cx + 7, cy - 9, cx, cy, COLOR_ORANGE);
            ST7735_FillTriangle(cx, cy, cx - 7, cy + 9, cx + 7, cy + 9, COLOR_YELLOW);
            ST7735_DrawHLine(cx - 8, cy - 9, 16, COLOR_WHITE);
            ST7735_DrawHLine(cx - 8, cy + 9, 16, COLOR_WHITE);
            break;

        case 10: /* Music Player */
            ST7735_FillCircle(cx - 5, cy + 6, 3, COLOR_MAGENTA);
            ST7735_FillCircle(cx + 6, cy + 4, 3, COLOR_MAGENTA);
            ST7735_FillRect(cx - 3, cy - 8, 2, 14, COLOR_CYAN);
            ST7735_FillRect(cx + 8, cy - 10, 2, 14, COLOR_CYAN);
            ST7735_DrawLine(cx - 3, cy - 8, cx + 9, cy - 10, COLOR_CYAN);
            ST7735_DrawLine(cx - 3, cy - 7, cx + 9, cy - 9, COLOR_CYAN);
            break;

        case 11: /* Drawing Pad */
            ST7735_FillRect(cx - 10, cy - 8, 20, 16, COLOR_WHITE);
            ST7735_DrawLine(cx - 6, cy + 4, cx + 5, cy - 5, COLOR_RED);
            ST7735_DrawLine(cx - 5, cy + 4, cx + 6, cy - 5, COLOR_ORANGE);
            ST7735_FillCircle(cx - 6, cy - 4, 2, COLOR_BLUE);
            break;

        case 12: /* Tic-Tac-Toe */
            ST7735_DrawVLine(cx - 4, cy - 10, 20, COLOR_LIGHT_GRAY);
            ST7735_DrawVLine(cx + 4, cy - 10, 20, COLOR_LIGHT_GRAY);
            ST7735_DrawHLine(cx - 12, cy - 3, 24, COLOR_LIGHT_GRAY);
            ST7735_DrawHLine(cx - 12, cy + 4, 24, COLOR_LIGHT_GRAY);
            ST7735_DrawLine(cx - 10, cy - 9, cx - 6, cy - 5, COLOR_CYAN);
            ST7735_DrawLine(cx - 6, cy - 9, cx - 10, cy - 5, COLOR_CYAN);
            ST7735_DrawCircle(cx + 8, cy + 7, 2, COLOR_YELLOW);
            break;

        case 13: /* Memory Challenge */
            ST7735_FillRect(cx - 9, cy - 9, 8, 8, COLOR_RED);
            ST7735_FillRect(cx + 1, cy - 9, 8, 8, COLOR_GREEN);
            ST7735_FillRect(cx - 9, cy + 1, 8, 8, COLOR_BLUE);
            ST7735_FillRect(cx + 1, cy + 1, 8, 8, COLOR_YELLOW);
            break;

        case 14: /* Reaction Tester */
            ST7735_FillTriangle(cx + 3, cy - 10, cx - 7, cy + 1, cx + 1, cy + 1, COLOR_YELLOW);
            ST7735_FillTriangle(cx - 2, cy - 1, cx + 7, cy - 1, cx - 3, cy + 10, COLOR_ORANGE);
            break;

        case 15: /* LED Controller */
            ST7735_FillCircle(cx - 7, cy - 4, 3, COLOR_RED);
            ST7735_FillCircle(cx + 7, cy - 4, 3, COLOR_GREEN);
            ST7735_FillCircle(cx - 7, cy + 5, 3, COLOR_BLUE);
            ST7735_FillCircle(cx + 7, cy + 5, 3, COLOR_YELLOW);
            break;

        case 16: /* Hardware Monitor */
            ST7735_DrawRect(cx - 11, cy - 9, 22, 18, COLOR_CYAN);
            ST7735_DrawLine(cx - 9, cy + 2, cx - 4, cy - 4, COLOR_GREEN);
            ST7735_DrawLine(cx - 4, cy - 4, cx + 1, cy + 4, COLOR_GREEN);
            ST7735_DrawLine(cx + 1, cy + 4, cx + 8, cy - 6, COLOR_YELLOW);
            break;

        case 17: /* System Settings */
        default:
            ST7735_FillCircle(cx, cy, 7, COLOR_LIGHT_GRAY);
            ST7735_FillCircle(cx, cy, 3, bg);
            ST7735_FillRect(cx - 2, cy - 10, 4, 3, COLOR_LIGHT_GRAY);
            ST7735_FillRect(cx - 2, cy + 7,  4, 3, COLOR_LIGHT_GRAY);
            ST7735_FillRect(cx - 10, cy - 2, 3, 4, COLOR_LIGHT_GRAY);
            ST7735_FillRect(cx + 7,  cy - 2, 3, 4, COLOR_LIGHT_GRAY);
            break;
    }
}
