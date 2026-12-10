/**
  ******************************************************************************
  * @file    st7735.c
  * @brief   ST7735 / ST7735S 1.8" 128x160 SPI TFT Driver (Transmit-Only Master).
  ******************************************************************************
  */

#include "st7735.h"
#include <stdlib.h>

/* ST7735 Command Set */
#define ST7735_NOP     0x00U
#define ST7735_SWRESET 0x01U
#define ST7735_SLPOUT  0x11U
#define ST7735_NORON   0x13U
#define ST7735_INVOFF  0x20U
#define ST7735_INVON   0x21U
#define ST7735_DISPOFF 0x28U
#define ST7735_DISPON  0x29U
#define ST7735_CASET   0x2AU
#define ST7735_RASET   0x2BU
#define ST7735_RAMWR   0x2CU
#define ST7735_MADCTL  0x36U
#define ST7735_COLMOD  0x3AU
#define ST7735_FRMCTR1 0xB1U
#define ST7735_FRMCTR2 0xB2U
#define ST7735_FRMCTR3 0xB3U
#define ST7735_INVCTR  0xB4U
#define ST7735_PWCTR1  0xC0U
#define ST7735_PWCTR2  0xC1U
#define ST7735_PWCTR3  0xC2U
#define ST7735_PWCTR4  0xC3U
#define ST7735_PWCTR5  0xC4U
#define ST7735_VMCTR1  0xC5U
#define ST7735_GMCTRP1 0xE0U
#define ST7735_GMCTRN1 0xE1U

#define MADCTL_MY      0x80U
#define MADCTL_MX      0x40U
#define MADCTL_MV      0x20U
#define MADCTL_RGB     0x00U
#define MADCTL_BGR     0x08U

#define LINE_BUF_PIXELS 160U

static SPI_HandleTypeDef *s_hspi = NULL;
static bool     s_initialized = false;
static uint8_t  s_rotation    = 1U; /* Default landscape 160x128 */
static uint16_t s_width       = 160U;
static uint16_t s_height      = 128U;
static uint8_t  s_x_offset    = 0U;
static uint8_t  s_y_offset    = 0U;

/* Shared 320-byte line buffer in SRAM to avoid allocating a 40 KB framebuffer */
static uint8_t  s_line_buf[LINE_BUF_PIXELS * 2U];

static inline void cs_low(void)  { TFT_CS_GPIO_Port->BSRR = ((uint32_t)TFT_CS_Pin << 16U); }
static inline void cs_high(void) { TFT_CS_GPIO_Port->BSRR = (uint32_t)TFT_CS_Pin; }
static inline void dc_cmd(void)  { TFT_DC_GPIO_Port->BSRR = ((uint32_t)TFT_DC_Pin << 16U); }
static inline void dc_data(void) { TFT_DC_GPIO_Port->BSRR = (uint32_t)TFT_DC_Pin; }

static inline void spi_tx_fast(const uint8_t *data, uint32_t len)
{
    SPI_TypeDef *spi = s_hspi->Instance;
    if ((spi->CR1 & (SPI_CR1_SPE | SPI_CR1_BIDIOE)) != (SPI_CR1_SPE | SPI_CR1_BIDIOE)) {
        spi->CR1 &= ~SPI_CR1_SPE;
        spi->CR1 |= SPI_CR1_BIDIOE;
        spi->CR1 |= SPI_CR1_SPE;
    }
    for (uint32_t i = 0U; i < len; i++) {
        while ((spi->SR & SPI_SR_TXE) == 0U) { }
        *(__IO uint8_t *)&spi->DR = data[i];
    }
    while ((spi->SR & SPI_SR_TXE) == 0U) { }
    while ((spi->SR & SPI_SR_BSY) != 0U) { }
}

static void write_cmd(uint8_t cmd)
{
    cs_low();
    dc_cmd();
    spi_tx_fast(&cmd, 1U);
    cs_high();
}

static void write_data(const uint8_t *data, uint16_t len)
{
    if (len == 0U) {
        return;
    }
    cs_low();
    dc_data();
    spi_tx_fast(data, len);
    cs_high();
}

static void write_cmd_data(uint8_t cmd, const uint8_t *data, uint16_t len)
{
    cs_low();
    dc_cmd();
    spi_tx_fast(&cmd, 1U);
    if (len > 0U && data != NULL) {
        dc_data();
        spi_tx_fast(data, len);
    }
    cs_high();
}

static void hardware_reset(void)
{
    cs_high();
    HAL_GPIO_WritePin(TFT_RST_GPIO_Port, TFT_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(TFT_RST_GPIO_Port, TFT_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(TFT_RST_GPIO_Port, TFT_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(120);
}

static void set_addr_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint16_t xs = x0 + s_x_offset;
    uint16_t xe = x1 + s_x_offset;
    uint16_t ys = y0 + s_y_offset;
    uint16_t ye = y1 + s_y_offset;

    uint8_t caset[4] = { (uint8_t)(xs >> 8), (uint8_t)(xs & 0xFFU),
                         (uint8_t)(xe >> 8), (uint8_t)(xe & 0xFFU) };
    uint8_t raset[4] = { (uint8_t)(ys >> 8), (uint8_t)(ys & 0xFFU),
                         (uint8_t)(ye >> 8), (uint8_t)(ye & 0xFFU) };

    write_cmd_data(ST7735_CASET, caset, 4U);
    write_cmd_data(ST7735_RASET, raset, 4U);
    write_cmd(ST7735_RAMWR);
}

void ST7735_Init(SPI_HandleTypeDef *hspi)
{
    if (hspi == NULL) {
        return;
    }
    s_hspi = hspi;
    s_initialized = false;

    hardware_reset();

    write_cmd(ST7735_SWRESET);
    HAL_Delay(150);

    write_cmd(ST7735_SLPOUT);
    HAL_Delay(120);

    static const uint8_t frm1[] = { 0x01U, 0x2CU, 0x2DU };
    static const uint8_t frm2[] = { 0x01U, 0x2CU, 0x2DU };
    static const uint8_t frm3[] = { 0x01U, 0x2CU, 0x2DU, 0x01U, 0x2CU, 0x2DU };
    static const uint8_t invc[] = { 0x07U };
    static const uint8_t pw1[]  = { 0xA2U, 0x02U, 0x84U };
    static const uint8_t pw2[]  = { 0xC5U };
    static const uint8_t pw3[]  = { 0x0AU, 0x00U };
    static const uint8_t pw4[]  = { 0x8AU, 0x2AU };
    static const uint8_t pw5[]  = { 0x8AU, 0xEEU };
    static const uint8_t vmc1[] = { 0x0EU };
    static const uint8_t col[]  = { 0x05U }; /* 16-bit RGB565 */
    static const uint8_t gm1[]  = { 0x02U, 0x1CU, 0x07U, 0x12U, 0x37U, 0x32U, 0x29U, 0x2DU,
                                    0x29U, 0x25U, 0x2BU, 0x39U, 0x00U, 0x01U, 0x03U, 0x10U };
    static const uint8_t gm2[]  = { 0x03U, 0x1DU, 0x07U, 0x06U, 0x2EU, 0x2CU, 0x29U, 0x2DU,
                                    0x2EU, 0x2EU, 0x37U, 0x3FU, 0x00U, 0x00U, 0x02U, 0x10U };

    write_cmd_data(ST7735_FRMCTR1, frm1, sizeof(frm1));
    write_cmd_data(ST7735_FRMCTR2, frm2, sizeof(frm2));
    write_cmd_data(ST7735_FRMCTR3, frm3, sizeof(frm3));
    write_cmd_data(ST7735_INVCTR,  invc, sizeof(invc));
    write_cmd_data(ST7735_PWCTR1,  pw1,  sizeof(pw1));
    write_cmd_data(ST7735_PWCTR2,  pw2,  sizeof(pw2));
    write_cmd_data(ST7735_PWCTR3,  pw3,  sizeof(pw3));
    write_cmd_data(ST7735_PWCTR4,  pw4,  sizeof(pw4));
    write_cmd_data(ST7735_PWCTR5,  pw5,  sizeof(pw5));
    write_cmd_data(ST7735_VMCTR1,  vmc1, sizeof(vmc1));

    write_cmd(ST7735_INVOFF);
    write_cmd_data(ST7735_COLMOD, col, sizeof(col));
    write_cmd_data(ST7735_GMCTRP1, gm1, sizeof(gm1));
    write_cmd_data(ST7735_GMCTRN1, gm2, sizeof(gm2));

    write_cmd(ST7735_NORON);
    HAL_Delay(10);

    ST7735_SetRotation(1U); /* Landscape 160x128 */
    write_cmd(ST7735_DISPON);
    HAL_Delay(100);

    s_initialized = true;
    ST7735_FillScreen(COLOR_BLACK);
}

bool ST7735_IsInitialized(void)
{
    return s_initialized;
}

void ST7735_SetRotation(uint8_t rotation)
{
    uint8_t madctl = MADCTL_RGB;
    s_rotation = rotation & 0x03U;

    switch (s_rotation) {
        case 0U:
            madctl = MADCTL_MX | MADCTL_MY | MADCTL_RGB;
            s_width  = ST7735_PHYS_WIDTH;
            s_height = ST7735_PHYS_HEIGHT;
            break;
        case 1U:
            madctl = MADCTL_MY | MADCTL_MV | MADCTL_RGB;
            s_width  = ST7735_PHYS_HEIGHT;
            s_height = ST7735_PHYS_WIDTH;
            break;
        case 2U:
            madctl = MADCTL_RGB;
            s_width  = ST7735_PHYS_WIDTH;
            s_height = ST7735_PHYS_HEIGHT;
            break;
        case 3U:
        default:
            madctl = MADCTL_MX | MADCTL_MV | MADCTL_RGB;
            s_width  = ST7735_PHYS_HEIGHT;
            s_height = ST7735_PHYS_WIDTH;
            break;
    }

    write_cmd_data(ST7735_MADCTL, &madctl, 1U);
}

uint8_t ST7735_GetRotation(void) { return s_rotation; }

void ST7735_SetOffsets(uint8_t x_offset, uint8_t y_offset)
{
    s_x_offset = x_offset;
    s_y_offset = y_offset;
}

uint16_t ST7735_GetWidth(void)  { return s_width; }
uint16_t ST7735_GetHeight(void) { return s_height; }

void ST7735_DrawPixel(int16_t x, int16_t y, uint16_t color)
{
    if (!s_initialized || x < 0 || y < 0 || x >= (int16_t)s_width || y >= (int16_t)s_height) {
        return;
    }
    uint8_t px[2] = { (uint8_t)(color >> 8), (uint8_t)(color & 0xFFU) };
    set_addr_window((uint16_t)x, (uint16_t)y, (uint16_t)x, (uint16_t)y);
    write_data(px, 2U);
}

void ST7735_FillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    if (!s_initialized || w <= 0 || h <= 0) {
        return;
    }
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x >= (int16_t)s_width || y >= (int16_t)s_height) {
        return;
    }
    if (x + w > (int16_t)s_width)  { w = (int16_t)s_width - x; }
    if (y + h > (int16_t)s_height) { h = (int16_t)s_height - y; }
    if (w <= 0 || h <= 0) {
        return;
    }

    uint8_t hi = (uint8_t)(color >> 8);
    uint8_t lo = (uint8_t)(color & 0xFFU);
    uint16_t chunk_px = (uint16_t)w;
    if (chunk_px > LINE_BUF_PIXELS) {
        chunk_px = LINE_BUF_PIXELS;
    }
    for (uint16_t i = 0U; i < chunk_px; i++) {
        s_line_buf[i * 2U]      = hi;
        s_line_buf[i * 2U + 1U] = lo;
    }

    set_addr_window((uint16_t)x, (uint16_t)y, (uint16_t)(x + w - 1), (uint16_t)(y + h - 1));
    cs_low();
    dc_data();
    uint32_t total_px = (uint32_t)w * (uint32_t)h;
    while (total_px > 0U) {
        uint16_t send_px = (total_px > chunk_px) ? chunk_px : (uint16_t)total_px;
        spi_tx_fast(s_line_buf, (uint32_t)send_px * 2U);
        total_px -= send_px;
    }
    cs_high();
}

void ST7735_FillScreen(uint16_t color)
{
    ST7735_FillRect(0, 0, (int16_t)s_width, (int16_t)s_height, color);
}

void ST7735_DrawHLine(int16_t x, int16_t y, int16_t w, uint16_t color)
{
    ST7735_FillRect(x, y, w, 1, color);
}

void ST7735_DrawVLine(int16_t x, int16_t y, int16_t h, uint16_t color)
{
    ST7735_FillRect(x, y, 1, h, color);
}

void ST7735_DrawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    if (w <= 0 || h <= 0) {
        return;
    }
    ST7735_DrawHLine(x, y, w, color);
    ST7735_DrawHLine(x, y + h - 1, w, color);
    ST7735_DrawVLine(x, y, h, color);
    ST7735_DrawVLine(x + w - 1, y, h, color);
}

void ST7735_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)
{
    int16_t dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t dy = -((y1 > y0) ? (y1 - y0) : (y0 - y1));
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = dx + dy;

    for (;;) {
        ST7735_DrawPixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int16_t e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void ST7735_DrawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color)
{
    int16_t f = 1 - r;
    int16_t ddF_x = 1;
    int16_t ddF_y = -2 * r;
    int16_t x = 0;
    int16_t y = r;

    ST7735_DrawPixel(x0, y0 + r, color);
    ST7735_DrawPixel(x0, y0 - r, color);
    ST7735_DrawPixel(x0 + r, y0, color);
    ST7735_DrawPixel(x0 - r, y0, color);

    while (x < y) {
        if (f >= 0) {
            y--;
            ddF_y += 2;
            f += ddF_y;
        }
        x++;
        ddF_x += 2;
        f += ddF_x;
        ST7735_DrawPixel(x0 + x, y0 + y, color);
        ST7735_DrawPixel(x0 - x, y0 + y, color);
        ST7735_DrawPixel(x0 + x, y0 - y, color);
        ST7735_DrawPixel(x0 - x, y0 - y, color);
        ST7735_DrawPixel(x0 + y, y0 + x, color);
        ST7735_DrawPixel(x0 - y, y0 + x, color);
        ST7735_DrawPixel(x0 + y, y0 - x, color);
        ST7735_DrawPixel(x0 - y, y0 - x, color);
    }
}

void ST7735_FillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color)
{
    ST7735_DrawVLine(x0, y0 - r, 2 * r + 1, color);
    int16_t f = 1 - r;
    int16_t ddF_x = 1;
    int16_t ddF_y = -2 * r;
    int16_t x = 0;
    int16_t y = r;

    while (x < y) {
        if (f >= 0) {
            y--;
            ddF_y += 2;
            f += ddF_y;
        }
        x++;
        ddF_x += 2;
        f += ddF_x;
        ST7735_DrawVLine(x0 + x, y0 - y, 2 * y + 1, color);
        ST7735_DrawVLine(x0 - x, y0 - y, 2 * y + 1, color);
        ST7735_DrawVLine(x0 + y, y0 - x, 2 * x + 1, color);
        ST7735_DrawVLine(x0 - y, y0 - x, 2 * x + 1, color);
    }
}

void ST7735_DrawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color)
{
    ST7735_DrawLine(x0, y0, x1, y1, color);
    ST7735_DrawLine(x1, y1, x2, y2, color);
    ST7735_DrawLine(x2, y2, x0, y0, color);
}

static void swap_i16(int16_t *a, int16_t *b)
{
    int16_t t = *a;
    *a = *b;
    *b = t;
}

void ST7735_FillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color)
{
    if (y0 > y1) { swap_i16(&y0, &y1); swap_i16(&x0, &x1); }
    if (y1 > y2) { swap_i16(&y1, &y2); swap_i16(&x1, &x2); }
    if (y0 > y1) { swap_i16(&y0, &y1); swap_i16(&x0, &x1); }

    if (y0 == y2) {
        int16_t a = x0, b = x0;
        if (x1 < a) a = x1; else if (x1 > b) b = x1;
        if (x2 < a) a = x2; else if (x2 > b) b = x2;
        ST7735_DrawHLine(a, y0, b - a + 1, color);
        return;
    }

    int32_t dx01 = x1 - x0, dy01 = y1 - y0;
    int32_t dx02 = x2 - x0, dy02 = y2 - y0;
    int32_t dx12 = x2 - x1, dy12 = y2 - y1;
    int32_t sa = 0, sb = 0;
    int16_t last = (y1 == y2) ? y1 : (y1 - 1);

    for (int16_t y = y0; y <= last; y++) {
        int16_t a = (int16_t)(x0 + (dy01 != 0 ? sa / dy01 : 0));
        int16_t b = (int16_t)(x0 + (dy02 != 0 ? sb / dy02 : 0));
        sa += dx01;
        sb += dx02;
        if (a > b) swap_i16(&a, &b);
        ST7735_DrawHLine(a, y, b - a + 1, color);
    }

    sa = dx12 * (last + 1 - y1);
    sb = dx02 * (last + 1 - y0);
    for (int16_t y = last + 1; y <= y2; y++) {
        int16_t a = (int16_t)(x1 + (dy12 != 0 ? sa / dy12 : 0));
        int16_t b = (int16_t)(x0 + (dy02 != 0 ? sb / dy02 : 0));
        sa += dx12;
        sb += dx02;
        if (a > b) swap_i16(&a, &b);
        ST7735_DrawHLine(a, y, b - a + 1, color);
    }
}

void ST7735_DrawChar(int16_t x, int16_t y, char ch, uint16_t fg, uint16_t bg, uint8_t size)
{
    if (!s_initialized || size == 0U) {
        return;
    }
    if ((uint8_t)ch < 32U || (uint8_t)ch > 126U) {
        ch = '?';
    }
    const uint8_t *glyph = &Font_5x7.data[((uint8_t)ch - 32U) * 5U];
    uint16_t gw = 6U * size;
    uint16_t gh = 8U * size;

    if (x >= (int16_t)s_width || y >= (int16_t)s_height || x + (int16_t)gw <= 0 || y + (int16_t)gh <= 0) {
        return;
    }

    if (size == 1U && x >= 0 && y >= 0 && (x + 6) <= (int16_t)s_width && (y + 8) <= (int16_t)s_height) {
        /* Fast burst write for 6x8 glyph using line buffer */
        uint8_t fhi = (uint8_t)(fg >> 8), flo = (uint8_t)(fg & 0xFFU);
        uint8_t bhi = (uint8_t)(bg >> 8), blo = (uint8_t)(bg & 0xFFU);
        uint16_t idx = 0U;
        for (uint8_t row = 0U; row < 8U; row++) {
            for (uint8_t col = 0U; col < 6U; col++) {
                bool on = (col < 5U && row < 7U) ? (((glyph[col] >> row) & 0x01U) != 0U) : false;
                s_line_buf[idx++] = on ? fhi : bhi;
                s_line_buf[idx++] = on ? flo : blo;
            }
        }
        set_addr_window((uint16_t)x, (uint16_t)y, (uint16_t)(x + 5), (uint16_t)(y + 7));
        write_data(s_line_buf, 6U * 8U * 2U);
        return;
    }

    for (uint8_t col = 0U; col < 6U; col++) {
        uint8_t bits = (col < 5U) ? glyph[col] : 0U;
        for (uint8_t row = 0U; row < 8U; row++) {
            uint16_t c = ((row < 7U) && ((bits >> row) & 0x01U)) ? fg : bg;
            if (c != bg || bg != fg) {
                ST7735_FillRect(x + (int16_t)(col * size), y + (int16_t)(row * size), size, size, c);
            }
        }
    }
}

void ST7735_DrawString(int16_t x, int16_t y, const char *str, uint16_t fg, uint16_t bg, uint8_t size)
{
    if (str == NULL || size == 0U) {
        return;
    }
    int16_t cx = x;
    int16_t cy = y;
    while (*str != '\0') {
        if (*str == '\n') {
            cx = x;
            cy += (int16_t)(9U * size);
        } else {
            ST7735_DrawChar(cx, cy, *str, fg, bg, size);
            cx += (int16_t)(6U * size);
        }
        str++;
    }
}

void ST7735_DrawBitmap(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *rgb565_data)
{
    if (!s_initialized || rgb565_data == NULL || w <= 0 || h <= 0) {
        return;
    }
    if (x < 0 || y < 0 || x + w > (int16_t)s_width || y + h > (int16_t)s_height) {
        for (int16_t j = 0; j < h; j++) {
            for (int16_t i = 0; i < w; i++) {
                ST7735_DrawPixel(x + i, y + j, rgb565_data[j * w + i]);
            }
        }
        return;
    }

    set_addr_window((uint16_t)x, (uint16_t)y, (uint16_t)(x + w - 1), (uint16_t)(y + h - 1));
    cs_low();
    dc_data();
    uint32_t total = (uint32_t)w * (uint32_t)h;
    uint32_t offset = 0U;
    while (total > 0U) {
        uint16_t chunk = (total > LINE_BUF_PIXELS) ? LINE_BUF_PIXELS : (uint16_t)total;
        for (uint16_t k = 0U; k < chunk; k++) {
            uint16_t c = rgb565_data[offset + k];
            s_line_buf[k * 2U]      = (uint8_t)(c >> 8);
            s_line_buf[k * 2U + 1U] = (uint8_t)(c & 0xFFU);
        }
        spi_tx_fast(s_line_buf, (uint32_t)chunk * 2U);
        offset += chunk;
        total  -= chunk;
    }
    cs_high();
}

void ST7735_DrawMonoBitmap(int16_t x, int16_t y, int16_t w, int16_t h, const uint8_t *bits, uint16_t fg, uint16_t bg)
{
    if (!s_initialized || bits == NULL || w <= 0 || h <= 0) {
        return;
    }
    int16_t bytes_per_row = (w + 7) / 8;
    for (int16_t row = 0; row < h; row++) {
        for (int16_t col = 0; col < w; col++) {
            uint8_t b = bits[row * bytes_per_row + (col >> 3)];
            uint8_t mask = (uint8_t)(0x80U >> (col & 7));
            ST7735_DrawPixel(x + col, y + row, (b & mask) ? fg : bg);
        }
    }
}

void ST7735_RunStartupSelfTest(void)
{
    ST7735_FillScreen(COLOR_RED);
    HAL_Delay(120);
    ST7735_FillScreen(COLOR_GREEN);
    HAL_Delay(120);
    ST7735_FillScreen(COLOR_BLUE);
    HAL_Delay(120);
    ST7735_FillScreen(COLOR_DARK_NAVY);
    ST7735_DrawString(14, 56, "TFT SPI1 OK", COLOR_CYAN, COLOR_DARK_NAVY, 2U);
    HAL_Delay(180);
}
