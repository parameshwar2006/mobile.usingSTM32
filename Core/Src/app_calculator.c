/**
  ******************************************************************************
  * @file    app_calculator.c
  * @brief   Scientific Calculator (+, -, *, /, %, x^2, sqrt, +/-, Decimals).
  ******************************************************************************
  */

#include "app_calculator.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define CALC_BUF_LEN   16U
#define CALC_OP_COUNT  12U

typedef enum {
    OP_NONE = 0,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_PCT
} CalcBinaryOp_t;

static const char * const s_ops[CALC_OP_COUNT] = {
    "+", "-", "*", "/", "%", "x^2", "sqrt", "+/-", ".", "BS", "C", "="
};

static char           s_entry[CALC_BUF_LEN];
static char           s_expr[40];
static char           s_err[24];
static double         s_accum;
static CalcBinaryOp_t s_pending_op;
static bool           s_new_entry;
static uint8_t        s_op_sel;
static bool           s_dirty;
static bool           s_full_redraw;

static void format_number(double val, char *out, size_t out_sz)
{
    if (isnan(val) || isinf(val) || val > 999999999.0 || val < -999999999.0) {
        snprintf(out, out_sz, "OVERFLOW");
        return;
    }
    bool neg = (val < 0.0);
    if (neg) { val = -val; }

    int64_t scaled = (int64_t)(val * 10000.0 + 0.5);
    int64_t whole  = scaled / 10000;
    int32_t frac   = (int32_t)(scaled % 10000);

    if (frac == 0) {
        snprintf(out, out_sz, "%s%ld", neg ? "-" : "", (long)whole);
    } else {
        char fbuf[8];
        snprintf(fbuf, sizeof(fbuf), "%04ld", (long)frac);
        int len = 3;
        while (len > 0 && fbuf[len] == '0') { fbuf[len--] = '\0'; }
        snprintf(out, out_sz, "%s%ld.%s", neg ? "-" : "", (long)whole, fbuf);
    }
}

static void reset_calc(void)
{
    strcpy(s_entry, "0");
    s_expr[0]    = '\0';
    s_err[0]     = '\0';
    s_accum      = 0.0;
    s_pending_op = OP_NONE;
    s_new_entry  = true;
    s_dirty      = true;
}

static void append_char(char c)
{
    s_err[0] = '\0';
    if (s_new_entry) {
        strcpy(s_entry, (c == '.') ? "0." : "");
        s_new_entry = false;
    }
    size_t len = strlen(s_entry);
    if (c == '.') {
        if (strchr(s_entry, '.') != NULL || len >= CALC_BUF_LEN - 2U) { return; }
    } else {
        if (strcmp(s_entry, "0") == 0) { len = 0U; s_entry[0] = '\0'; }
        if (len >= CALC_BUF_LEN - 2U) { return; }
    }
    s_entry[len]     = c;
    s_entry[len + 1] = '\0';
    s_dirty = true;
}

static void do_backspace(void)
{
    s_err[0] = '\0';
    size_t len = strlen(s_entry);
    if (len <= 1U || s_new_entry || (len == 2U && s_entry[0] == '-')) {
        strcpy(s_entry, "0");
        s_new_entry = true;
    } else {
        s_entry[len - 1U] = '\0';
    }
    s_dirty = true;
}

static void toggle_sign(void)
{
    s_err[0] = '\0';
    if (strcmp(s_entry, "0") == 0 || strcmp(s_entry, "0.") == 0) { return; }
    if (s_entry[0] == '-') {
        memmove(s_entry, s_entry + 1, strlen(s_entry));
    } else if (strlen(s_entry) < CALC_BUF_LEN - 2U) {
        memmove(s_entry + 1, s_entry, strlen(s_entry) + 1U);
        s_entry[0] = '-';
    }
    s_dirty = true;
}

static bool compute_pending(double rhs)
{
    double res = rhs;
    switch (s_pending_op) {
        case OP_ADD: res = s_accum + rhs; break;
        case OP_SUB: res = s_accum - rhs; break;
        case OP_MUL: res = s_accum * rhs; break;
        case OP_DIV:
            if (fabs(rhs) < 1e-12) {
                snprintf(s_err, sizeof(s_err), "ERR: DIV BY ZERO");
                Buzzer_PlayError();
                LED_Pulse(LED_ID_RED, 250U);
                return false;
            }
            res = s_accum / rhs;
            break;
        case OP_PCT:
            res = (s_accum * rhs) / 100.0;
            break;
        case OP_NONE:
        default:
            res = rhs;
            break;
    }
    s_accum = res;
    format_number(res, s_entry, sizeof(s_entry));
    return true;
}

static void execute_selected_op(uint8_t op_idx)
{
    double cur = strtod(s_entry, NULL);
    s_err[0] = '\0';

    if (op_idx <= 4U) {
        if (!s_new_entry && s_pending_op != OP_NONE) {
            if (!compute_pending(cur)) {
                s_pending_op = OP_NONE;
                s_new_entry  = true;
                s_dirty      = true;
                return;
            }
        } else {
            s_accum = cur;
        }
        s_pending_op = (CalcBinaryOp_t)(op_idx + 1U);
        char abuf[16];
        format_number(s_accum, abuf, sizeof(abuf));
        snprintf(s_expr, sizeof(s_expr), "%.14s %s", abuf, s_ops[op_idx]);
        s_new_entry = true;
        Buzzer_PlayClick();
    } else if (op_idx == 5U) {
        double res = cur * cur;
        snprintf(s_expr, sizeof(s_expr), "sqr(%.12s)", s_entry);
        format_number(res, s_entry, sizeof(s_entry));
        s_new_entry = true;
        Buzzer_PlaySelect();
    } else if (op_idx == 6U) {
        if (cur < 0.0) {
            snprintf(s_err, sizeof(s_err), "ERR: NEG SQRT");
            Buzzer_PlayError();
            LED_Pulse(LED_ID_RED, 250U);
        } else {
            double res = sqrt(cur);
            snprintf(s_expr, sizeof(s_expr), "sqrt(%.12s)", s_entry);
            format_number(res, s_entry, sizeof(s_entry));
            s_new_entry = true;
            Buzzer_PlaySelect();
        }
    } else if (op_idx == 7U) {
        toggle_sign();
        Buzzer_PlayClick();
    } else if (op_idx == 8U) {
        append_char('.');
        Buzzer_PlayClick();
    } else if (op_idx == 9U) {
        do_backspace();
        Buzzer_PlayClick();
    } else if (op_idx == 10U) {
        reset_calc();
        Buzzer_PlayClick();
    } else if (op_idx == 11U) {
        if (s_pending_op != OP_NONE) {
            char abuf[16];
            format_number(s_accum, abuf, sizeof(abuf));
            snprintf(s_expr, sizeof(s_expr), "%.10s %s %.10s =", abuf, s_ops[(uint8_t)s_pending_op - 1U], s_entry);
            compute_pending(cur);
            s_pending_op = OP_NONE;
            s_new_entry  = true;
            Buzzer_PlaySelect();
        }
    }
    s_dirty = true;
}

void AppCalculator_Init(void) {}

void AppCalculator_Enter(void)
{
    s_op_sel      = 0U;
    s_full_redraw = true;
    reset_calc();
}

void AppCalculator_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }

    if (evt->type == INPUT_NUMERIC) {
        char k = evt->raw_key;
        if (k >= '0' && k <= '9')      { append_char(k); Buzzer_PlayClick(); }
        else if (k == '*')             { append_char('.'); Buzzer_PlayClick(); }
        else if (k == '#')             { execute_selected_op(11U); }
        else if (k == 'A')             { AppManager_ReturnHome(); }
        else if (k == 'B')             { do_backspace(); Buzzer_PlayClick(); }
        else if (k == 'C')             { reset_calc(); Buzzer_PlayClick(); }
        else if (k == 'D')             { execute_selected_op(s_op_sel); }
        return;
    }

    switch (evt->type) {
        case INPUT_UP:
            s_op_sel = (s_op_sel == 0U) ? (CALC_OP_COUNT - 1U) : (uint8_t)(s_op_sel - 1U);
            s_dirty = true;
            Buzzer_PlayClick();
            break;
        case INPUT_DOWN:
        case INPUT_RIGHT:
            s_op_sel = (uint8_t)((s_op_sel + 1U) % CALC_OP_COUNT);
            s_dirty = true;
            Buzzer_PlayClick();
            break;
        case INPUT_SELECT:
            execute_selected_op(s_op_sel);
            break;
        case INPUT_BACK:
            AppManager_ReturnHome();
            break;
        default:
            break;
    }
}

void AppCalculator_Update(void) {}

void AppCalculator_Render(void)
{
    if (!s_dirty && !s_full_redraw) { return; }
    const ThemePalette_t *th = Settings_GetTheme();

    if (s_full_redraw) {
        ST7735_FillScreen(th->bg);
        GFX_DrawAppTitleBar("CALCULATOR");
        GFX_DrawFooterBar("0-9:NUM *:DEC #:=", "SEL:OP B4:HOME");
        s_full_redraw = false;
    }

    GFX_DrawPanel(6, 17, 148, 38, COLOR_BLACK, th->accent);
    ST7735_DrawString(10, 20, s_expr, COLOR_LIGHT_GRAY, COLOR_BLACK, 1U);
    if (s_err[0] != '\0') {
        ST7735_DrawString(10, 36, s_err, COLOR_RED, COLOR_BLACK, 1U);
    } else {
        ST7735_DrawString(10, 34, s_entry, COLOR_WHITE, COLOR_BLACK, 2U);
    }

    for (uint8_t i = 0U; i < CALC_OP_COUNT; i++) {
        uint8_t col = i % 4U;
        uint8_t row = i / 4U;
        int16_t bx = (int16_t)(6 + col * 38);
        int16_t by = (int16_t)(59 + row * 18);
        bool sel = (i == s_op_sel);
        uint16_t bg = sel ? th->accent : th->panel;
        uint16_t fg = sel ? COLOR_BLACK : th->text;
        ST7735_FillRect(bx, by, 35, 15, bg);
        ST7735_DrawRect(bx, by, 35, 15, sel ? th->glow : th->border);
        ST7735_DrawString(bx + 4, by + 4, s_ops[i], fg, bg, 1U);
    }

    s_dirty = false;
}

void AppCalculator_Exit(void) {}
