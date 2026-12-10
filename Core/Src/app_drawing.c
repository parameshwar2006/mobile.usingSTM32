/**
  ******************************************************************************
  * @file    app_drawing.c
  * @brief   Compact 4-bit Indexed-Color Drawing Pad (Persists in RAM, 5.88 KB).
  ******************************************************************************
  */

#include "app_drawing.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include <stdio.h>
#include <string.h>

#define CANVAS_W   140
#define CANVAS_H   84
#define CANVAS_X0  10
#define CANVAS_Y0  28
#define CANVAS_BYTES ((CANVAS_W * CANVAS_H) / 2)

typedef enum {
    TOOL_PEN = 0,
    TOOL_LINE,
    TOOL_RECT,
    TOOL_CIRCLE,
    TOOL_ERASE,
    TOOL_COUNT
} DrawTool_t;

static const uint16_t s_palette[8] = {
    COLOR_BLACK, COLOR_WHITE, COLOR_RED, COLOR_GREEN,
    COLOR_CYAN,  COLOR_YELLOW, COLOR_MAGENTA, COLOR_ORANGE
};

/* Compact 4-bit nibble canvas in static SRAM (~5.8 KB, no 40 KB framebuffer) */
static uint8_t    s_canvas[CANVAS_BYTES];
static int16_t    s_cx = 70, s_cy = 42;
static int16_t    s_prev_cx = 70, s_prev_cy = 42;
static int16_t    s_anc_x = 0, s_anc_y = 0;
static bool       s_anchor_set = false;
static uint8_t    s_color_idx  = 4U; /* Cyan */
static uint8_t    s_brush_sz   = 2U; /* 1..3 */
static DrawTool_t s_tool       = TOOL_PEN;
static bool       s_pen_down   = false;
static bool       s_full_redraw = true;
static bool       s_hud_dirty   = true;

static void set_canvas_px(int16_t x, int16_t y, uint8_t col_idx)
{
    if (x < 0 || y < 0 || x >= CANVAS_W || y >= CANVAS_H) { return; }
    uint32_t idx = (uint32_t)y * CANVAS_W + (uint32_t)x;
    uint32_t b   = idx >> 1U;
    if ((idx & 1U) == 0U) {
        s_canvas[b] = (uint8_t)((s_canvas[b] & 0x0FU) | ((col_idx & 0x0FU) << 4U));
    } else {
        s_canvas[b] = (uint8_t)((s_canvas[b] & 0xF0U) | (col_idx & 0x0FU));
    }
    ST7735_DrawPixel((int16_t)(CANVAS_X0 + x), (int16_t)(CANVAS_Y0 + y), s_palette[col_idx & 0x07U]);
}

static uint8_t get_canvas_px(int16_t x, int16_t y)
{
    if (x < 0 || y < 0 || x >= CANVAS_W || y >= CANVAS_H) { return 0U; }
    uint32_t idx = (uint32_t)y * CANVAS_W + (uint32_t)x;
    uint32_t b   = idx >> 1U;
    return ((idx & 1U) == 0U) ? (uint8_t)((s_canvas[b] >> 4U) & 0x07U) : (uint8_t)(s_canvas[b] & 0x07U);
}

static void stamp_brush(int16_t x, int16_t y, uint8_t col_idx)
{
    int16_t half = (int16_t)(s_brush_sz - 1U);
    for (int16_t dy = -half; dy <= half; dy++) {
        for (int16_t dx = -half; dx <= half; dx++) {
            set_canvas_px((int16_t)(x + dx), (int16_t)(y + dy), col_idx);
        }
    }
}

static void draw_canvas_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c)
{
    int16_t dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t dy = -((y1 > y0) ? (y1 - y0) : (y0 - y1));
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = dx + dy;
    for (;;) {
        stamp_brush(x0, y0, c);
        if (x0 == x1 && y0 == y1) { break; }
        int16_t e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

static void draw_canvas_rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c)
{
    if (x0 > x1) { int16_t t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { int16_t t = y0; y0 = y1; y1 = t; }
    for (int16_t x = x0; x <= x1; x++) { set_canvas_px(x, y0, c); set_canvas_px(x, y1, c); }
    for (int16_t y = y0; y <= y1; y++) { set_canvas_px(x0, y, c); set_canvas_px(x1, y, c); }
}

static void draw_canvas_circle(int16_t x0, int16_t y0, int16_t r, uint8_t c)
{
    int16_t f = 1 - r, ddF_x = 1, ddF_y = -2 * r, x = 0, y = r;
    set_canvas_px(x0, y0 + r, c); set_canvas_px(x0, y0 - r, c);
    set_canvas_px(x0 + r, y0, c); set_canvas_px(x0 - r, y0, c);
    while (x < y) {
        if (f >= 0) { y--; ddF_y += 2; f += ddF_y; }
        x++; ddF_x += 2; f += ddF_x;
        set_canvas_px(x0 + x, y0 + y, c); set_canvas_px(x0 - x, y0 + y, c);
        set_canvas_px(x0 + x, y0 - y, c); set_canvas_px(x0 - x, y0 - y, c);
        set_canvas_px(x0 + y, y0 + x, c); set_canvas_px(x0 - y, y0 + x, c);
        set_canvas_px(x0 + y, y0 - x, c); set_canvas_px(x0 - y, y0 - x, c);
    }
}

static void restore_cursor_bg(int16_t cx, int16_t cy)
{
    for (int16_t dy = -2; dy <= 2; dy++) {
        for (int16_t dx = -2; dx <= 2; dx++) {
            int16_t px = (int16_t)(cx + dx), py = (int16_t)(cy + dy);
            if (px >= 0 && py >= 0 && px < CANVAS_W && py < CANVAS_H) {
                ST7735_DrawPixel((int16_t)(CANVAS_X0 + px), (int16_t)(CANVAS_Y0 + py),
                                 s_palette[get_canvas_px(px, py)]);
            }
        }
    }
}

static void redraw_saved_canvas(void)
{
    for (int16_t y = 0; y < CANVAS_H; y++) {
        for (int16_t x = 0; x < CANVAS_W; x++) {
            ST7735_DrawPixel((int16_t)(CANVAS_X0 + x), (int16_t)(CANVAS_Y0 + y),
                             s_palette[get_canvas_px(x, y)]);
        }
    }
}

void AppDrawing_Init(void)
{
    memset(s_canvas, 0, sizeof(s_canvas));
}

void AppDrawing_Enter(void)
{
    s_anchor_set  = false;
    s_pen_down    = false;
    s_full_redraw = true;
    s_hud_dirty   = true;
}

void AppDrawing_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }

    /* Keypad shortcuts: 1=Tool, 3=Color, 7=Size, 9=Clear, 5=Pen/Stamp */
    if (evt->raw_key == '1') {
        s_tool = (DrawTool_t)((s_tool + 1) % TOOL_COUNT);
        s_anchor_set = false;
        s_hud_dirty  = true;
        Buzzer_PlayClick();
        return;
    } else if (evt->raw_key == '3') {
        s_color_idx = (uint8_t)(1U + ((s_color_idx) % 7U));
        s_hud_dirty = true;
        Buzzer_PlayClick();
        return;
    } else if (evt->raw_key == '7') {
        s_brush_sz  = (uint8_t)((s_brush_sz % 3U) + 1U);
        s_hud_dirty = true;
        Buzzer_PlayClick();
        return;
    } else if (evt->raw_key == '9' || evt->type == INPUT_PAUSE) {
        memset(s_canvas, 0, sizeof(s_canvas));
        ST7735_FillRect(CANVAS_X0, CANVAS_Y0, CANVAS_W, CANVAS_H, COLOR_BLACK);
        s_anchor_set = false;
        Buzzer_PlaySelect();
        return;
    }

    int16_t step = 3;
    switch (evt->type) {
        case INPUT_UP:    s_cy = (s_cy > step) ? (int16_t)(s_cy - step) : 0; break;
        case INPUT_DOWN:  s_cy = (s_cy + step < CANVAS_H) ? (int16_t)(s_cy + step) : (CANVAS_H - 1); break;
        case INPUT_LEFT:  s_cx = (s_cx > step) ? (int16_t)(s_cx - step) : 0; break;
        case INPUT_RIGHT: s_cx = (s_cx + step < CANVAS_W) ? (int16_t)(s_cx + step) : (CANVAS_W - 1); break;
        case INPUT_SELECT:
            if (s_tool == TOOL_PEN || s_tool == TOOL_ERASE) {
                s_pen_down = !s_pen_down;
                if (s_pen_down) {
                    stamp_brush(s_cx, s_cy, (s_tool == TOOL_ERASE) ? 0U : s_color_idx);
                }
            } else {
                if (!s_anchor_set) {
                    s_anc_x = s_cx; s_anc_y = s_cy;
                    s_anchor_set = true;
                } else {
                    if (s_tool == TOOL_LINE) {
                        draw_canvas_line(s_anc_x, s_anc_y, s_cx, s_cy, s_color_idx);
                    } else if (s_tool == TOOL_RECT) {
                        draw_canvas_rect(s_anc_x, s_anc_y, s_cx, s_cy, s_color_idx);
                    } else if (s_tool == TOOL_CIRCLE) {
                        int16_t dx = s_cx - s_anc_x, dy = s_cy - s_anc_y;
                        int16_t r = 1;
                        while (r * r < (dx * dx + dy * dy) && r < 40) { r++; }
                        draw_canvas_circle(s_anc_x, s_anc_y, r, s_color_idx);
                    }
                    s_anchor_set = false;
                }
            }
            s_hud_dirty = true;
            Buzzer_PlayClick();
            return;
        case INPUT_ACTION: /* Key D cycles tool too */
            s_tool = (DrawTool_t)((s_tool + 1) % TOOL_COUNT);
            s_anchor_set = false;
            s_hud_dirty  = true;
            Buzzer_PlayClick();
            return;
        case INPUT_BACK:
            AppManager_ReturnHome();
            return;
        default:
            return;
    }

    if (s_pen_down && (s_tool == TOOL_PEN || s_tool == TOOL_ERASE)) {
        draw_canvas_line(s_prev_cx, s_prev_cy, s_cx, s_cy, (s_tool == TOOL_ERASE) ? 0U : s_color_idx);
    }
}

void AppDrawing_Update(void) {}

void AppDrawing_Render(void)
{
    const ThemePalette_t *th = Settings_GetTheme();
    if (s_full_redraw) {
        ST7735_FillScreen(th->bg);
        GFX_DrawAppTitleBar("DRAWING PAD");
        ST7735_DrawRect(CANVAS_X0 - 1, CANVAS_Y0 - 1, CANVAS_W + 2, CANVAS_H + 2, th->accent);
        redraw_saved_canvas();
        GFX_DrawFooterBar("1:TL 3:CL 7:SZ", "9:CLR 5:DRAW");
        s_full_redraw = false;
        s_hud_dirty   = true;
    }

    if (s_hud_dirty) {
        static const char * const tnames[TOOL_COUNT] = { "PEN ", "LINE", "RECT", "CIRC", "ERAS" };
        char buf[28];
        snprintf(buf, sizeof(buf), "%s SZ:%u %s", tnames[s_tool], s_brush_sz,
                 s_pen_down ? "DN" : (s_anchor_set ? "P2" : "UP"));
        ST7735_DrawString(10, 16, buf, th->text, th->bg, 1U);
        ST7735_FillRect(132, 16, 18, 9, s_palette[s_color_idx]);
        ST7735_DrawRect(132, 16, 18, 9, COLOR_WHITE);
        s_hud_dirty = false;
    }

    if (s_prev_cx != s_cx || s_prev_cy != s_cy) {
        restore_cursor_bg(s_prev_cx, s_prev_cy);
        s_prev_cx = s_cx;
        s_prev_cy = s_cy;
    }
    /* Crosshair cursor */
    ST7735_DrawPixel((int16_t)(CANVAS_X0 + s_cx), (int16_t)(CANVAS_Y0 + s_cy), COLOR_YELLOW);
    ST7735_DrawPixel((int16_t)(CANVAS_X0 + s_cx + 1), (int16_t)(CANVAS_Y0 + s_cy), COLOR_WHITE);
    ST7735_DrawPixel((int16_t)(CANVAS_X0 + s_cx - 1), (int16_t)(CANVAS_Y0 + s_cy), COLOR_WHITE);
    ST7735_DrawPixel((int16_t)(CANVAS_X0 + s_cx), (int16_t)(CANVAS_Y0 + s_cy + 1), COLOR_WHITE);
    ST7735_DrawPixel((int16_t)(CANVAS_X0 + s_cx), (int16_t)(CANVAS_Y0 + s_cy - 1), COLOR_WHITE);
}

void AppDrawing_Exit(void) {}
