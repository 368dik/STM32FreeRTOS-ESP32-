#include "drv_st7789.h"
#include "bsp_spi.h"
#include "st7789_font.h"

#define ST7789_CMD_NOP               0x00U
#define ST7789_CMD_SWRESET           0x01U
#define ST7789_CMD_SLPIN             0x10U
#define ST7789_CMD_SLPOUT            0x11U
#define ST7789_CMD_NORON             0x13U
#define ST7789_CMD_INVOFF            0x20U
#define ST7789_CMD_INVON             0x21U
#define ST7789_CMD_DISPOFF           0x28U
#define ST7789_CMD_DISPON            0x29U
#define ST7789_CMD_CASET             0x2AU
#define ST7789_CMD_RASET             0x2BU
#define ST7789_CMD_RAMWR             0x2CU
#define ST7789_CMD_MADCTL            0x36U
#define ST7789_CMD_COLMOD            0x3AU

#define ST7789_MADCTL_MY             0x80U
#define ST7789_MADCTL_MX             0x40U
#define ST7789_MADCTL_MV             0x20U
#define ST7789_MADCTL_BGR            0x08U

static uint16_t st7789_width = ST7789_WIDTH;
static uint16_t st7789_height = ST7789_HEIGHT;
static uint8_t st7789_rotation = 0U;

static char ST7789_NormalizeChar(char ch)
{
    if ((ch >= 'a') && (ch <= 'z'))
    {
        ch = (char)(ch - ('a' - 'A'));
    }

    return ch;
}

static const ST7789_FontGlyph *ST7789_FindGlyph(char ch)
{
    uint32_t i;
    char normalized = ST7789_NormalizeChar(ch);

    for (i = 0U; i < ST7789_FONT_GLYPH_COUNT; i++)
    {
        if (st7789_font_5x7[i].code == normalized)
        {
            return &st7789_font_5x7[i];
        }
    }

    for (i = 0U; i < ST7789_FONT_GLYPH_COUNT; i++)
    {
        if (st7789_font_5x7[i].code == '?')
        {
            return &st7789_font_5x7[i];
        }
    }

    return &st7789_font_5x7[0];
}

static void ST7789_DelayMs(uint32_t ms)
{
    uint32_t i;

    while (ms-- > 0U)
    {
        for (i = 0U; i < 8000U; i++)
        {
            __NOP();
        }
    }
}

static void ST7789_WriteCommand(uint8_t command)
{
    BSP_SPI_LCD_WriteCommand(command);
}

static void ST7789_WriteData8(uint8_t data)
{
    BSP_SPI_LCD_WriteData8(data);
}

static void ST7789_WriteData16(uint16_t data)
{
    BSP_SPI_LCD_WriteData16(data);
}

static void ST7789_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    x0 += ST7789_X_OFFSET;
    x1 += ST7789_X_OFFSET;
    y0 += ST7789_Y_OFFSET;
    y1 += ST7789_Y_OFFSET;

    ST7789_WriteCommand(ST7789_CMD_CASET);
    ST7789_WriteData16(x0);
    ST7789_WriteData16(x1);

    ST7789_WriteCommand(ST7789_CMD_RASET);
    ST7789_WriteData16(y0);
    ST7789_WriteData16(y1);

    ST7789_WriteCommand(ST7789_CMD_RAMWR);
}

void ST7789_Init(void)
{
    BSP_SPI_LCD_Init();
    BSP_SPI_LCD_Reset();

    ST7789_WriteCommand(ST7789_CMD_SWRESET);
    ST7789_DelayMs(150U);

    ST7789_WriteCommand(ST7789_CMD_SLPOUT);
    ST7789_DelayMs(120U);

    ST7789_WriteCommand(ST7789_CMD_COLMOD);
    ST7789_WriteData8(0x55U);
    ST7789_DelayMs(10U);

    ST7789_SetRotation(0U);

    ST7789_WriteCommand(ST7789_CMD_INVON);
    ST7789_WriteCommand(ST7789_CMD_NORON);
    ST7789_DelayMs(10U);

    ST7789_WriteCommand(ST7789_CMD_DISPON);
    ST7789_DelayMs(120U);

    ST7789_SetBacklight(1U);
    ST7789_Clear(ST7789_BLACK);
}

void ST7789_SetRotation(uint8_t rotation)
{
    uint8_t madctl;

    st7789_rotation = rotation & 0x03U;

    switch (st7789_rotation)
    {
        case 0U:
            madctl = ST7789_MADCTL_BGR;
            st7789_width = ST7789_WIDTH;
            st7789_height = ST7789_HEIGHT;
            break;
        case 1U:
            madctl = ST7789_MADCTL_MX | ST7789_MADCTL_MV | ST7789_MADCTL_BGR;
            st7789_width = ST7789_HEIGHT;
            st7789_height = ST7789_WIDTH;
            break;
        case 2U:
            madctl = ST7789_MADCTL_MX | ST7789_MADCTL_MY | ST7789_MADCTL_BGR;
            st7789_width = ST7789_WIDTH;
            st7789_height = ST7789_HEIGHT;
            break;
        default:
            madctl = ST7789_MADCTL_MY | ST7789_MADCTL_MV | ST7789_MADCTL_BGR;
            st7789_width = ST7789_HEIGHT;
            st7789_height = ST7789_WIDTH;
            break;
    }

    ST7789_WriteCommand(ST7789_CMD_MADCTL);
    ST7789_WriteData8(madctl);
}

void ST7789_SetBacklight(uint8_t enable)
{
    BSP_SPI_LCD_SetBacklight(enable);
}

void ST7789_DisplayOn(void)
{
    ST7789_WriteCommand(ST7789_CMD_DISPON);
}

void ST7789_DisplayOff(void)
{
    ST7789_WriteCommand(ST7789_CMD_DISPOFF);
}

void ST7789_Clear(uint16_t color)
{
    ST7789_FillRect(0U, 0U, st7789_width, st7789_height, color);
}

void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    if ((x >= st7789_width) || (y >= st7789_height))
    {
        return;
    }

    ST7789_SetAddressWindow(x, y, x, y);
    ST7789_WriteData16(color);
}

void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
    uint32_t pixels;

    if ((x >= st7789_width) || (y >= st7789_height) || (width == 0U) || (height == 0U))
    {
        return;
    }

    if ((x + width) > st7789_width)
    {
        width = st7789_width - x;
    }

    if ((y + height) > st7789_height)
    {
        height = st7789_height - y;
    }

    pixels = (uint32_t)width * (uint32_t)height;

    ST7789_SetAddressWindow(x, y, (uint16_t)(x + width - 1U), (uint16_t)(y + height - 1U));
    BSP_SPI_LCD_WriteData16Repeat(color, pixels);
}

void ST7789_DrawImage(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *data)
{
    uint32_t pixels;

    if ((data == 0) || (x >= st7789_width) || (y >= st7789_height) || (width == 0U) || (height == 0U))
    {
        return;
    }

    if ((x + width) > st7789_width)
    {
        width = st7789_width - x;
    }

    if ((y + height) > st7789_height)
    {
        height = st7789_height - y;
    }

    pixels = (uint32_t)width * (uint32_t)height;

    ST7789_SetAddressWindow(x, y, (uint16_t)(x + width - 1U), (uint16_t)(y + height - 1U));
    BSP_SPI_LCD_WriteData16Buffer(data, pixels);
}

void ST7789_DrawChar(uint16_t x, uint16_t y, char ch, uint8_t size, uint16_t color, uint16_t bg_color)
{
    uint8_t row;
    uint8_t col;
    uint8_t scale;
    uint8_t bits;
    const ST7789_FontGlyph *glyph;

    scale = (size == 0U) ? 1U : size;
    glyph = ST7789_FindGlyph(ch);

    for (row = 0U; row < ST7789_FONT_HEIGHT; row++)
    {
        bits = glyph->rows[row];

        for (col = 0U; col < ST7789_FONT_WIDTH; col++)
        {
            uint16_t pixel_color = ((bits & (1U << (ST7789_FONT_WIDTH - 1U - col))) != 0U) ? color : bg_color;

            ST7789_FillRect((uint16_t)(x + ((uint16_t)col * scale)),
                            (uint16_t)(y + ((uint16_t)row * scale)),
                            scale,
                            scale,
                            pixel_color);
        }
    }

    ST7789_FillRect((uint16_t)(x + ((uint16_t)ST7789_FONT_WIDTH * scale)),
                    y,
                    scale,
                    (uint16_t)(ST7789_FONT_HEIGHT * scale),
                    bg_color);
}

void ST7789_DrawString(uint16_t x, uint16_t y, const char *str, uint8_t size, uint16_t color, uint16_t bg_color)
{
    uint8_t scale;
    uint16_t start_x;
    uint16_t char_width;
    uint16_t char_height;
    uint16_t line_height;

    if (str == 0)
    {
        return;
    }

    scale = (size == 0U) ? 1U : size;
    start_x = x;
    char_width = (uint16_t)((ST7789_FONT_WIDTH + ST7789_FONT_SPACING) * scale);
    char_height = (uint16_t)(ST7789_FONT_HEIGHT * scale);
    line_height = (uint16_t)((ST7789_FONT_HEIGHT + ST7789_FONT_LINE_SPACING) * scale);

    while (*str != '\0')
    {
        if (*str == '\r')
        {
            str++;
            continue;
        }

        if (*str == '\n')
        {
            x = start_x;
            y = (uint16_t)(y + line_height);
            str++;
            continue;
        }

        if ((x + char_width) > st7789_width)
        {
            x = start_x;
            y = (uint16_t)(y + line_height);
        }

        if ((y + char_height) > st7789_height)
        {
            break;
        }

        ST7789_DrawChar(x, y, *str, scale, color, bg_color);
        x = (uint16_t)(x + char_width);
        str++;
    }
}
void ST7789_DrawNumber(uint16_t x, uint16_t y, int32_t number, uint8_t size, uint16_t color, uint16_t bg_color)
{
    char buffer[12];
    uint8_t index = 0U;
    uint32_t value;

    if (number < 0)
    {
        buffer[index++] = '-';
        value = (uint32_t)(-number);
    }
    else
    {
        value = (uint32_t)number;
    }

    if (value == 0U)
    {
        buffer[index++] = '0';
    }
    else
    {
        char digits[10];
        uint8_t digitCount = 0U;

        while (value > 0U)
        {
            digits[digitCount++] = (char)('0' + (value % 10U));
            value /= 10U;
        }

        while (digitCount > 0U)
        {
            buffer[index++] = digits[--digitCount];
        }
    }

    buffer[index] = '\0';
    ST7789_DrawString(x, y, buffer, size, color, bg_color);
}
void ST7789_DrawFloat(uint16_t x, uint16_t y, float number, uint8_t decimals, uint8_t size, uint16_t color, uint16_t bg_color)
{
    char buffer[24];
    uint8_t index = 0U;
    uint8_t digit_count;
    uint8_t i;
    uint32_t integer_part;
    uint32_t fractional_part;
    uint32_t scale = 1U;
    float value = number;
    uint8_t negative = 0U;

    if (decimals > 6U)
    {
        decimals = 6U;
    }

    if (value < 0.0f)
    {
        negative = 1U;
        value = -value;
    }

    for (i = 0U; i < decimals; i++)
    {
        scale *= 10U;
    }

    value += 0.5f / (float)scale;
    integer_part = (uint32_t)value;
    fractional_part = (uint32_t)((value - (float)integer_part) * (float)scale);

    if ((negative != 0U) && ((integer_part != 0U) || (fractional_part != 0U)))
    {
        buffer[index++] = '-';
    }

    if (integer_part == 0U)
    {
        buffer[index++] = '0';
    }
    else
    {
        char digits[10];
        digit_count = 0U;

        while ((integer_part > 0U) && (digit_count < sizeof(digits)))
        {
            digits[digit_count++] = (char)('0' + (integer_part % 10U));
            integer_part /= 10U;
        }

        while (digit_count > 0U)
        {
            buffer[index++] = digits[--digit_count];
        }
    }

    if (decimals > 0U)
    {
        buffer[index++] = '.';

        for (i = 0U; i < decimals; i++)
        {
            uint32_t divisor = 1U;
            uint8_t j;

            for (j = 0U; j < (uint8_t)(decimals - 1U - i); j++)
            {
                divisor *= 10U;
            }

            buffer[index++] = (char)('0' + ((fractional_part / divisor) % 10U));
        }
    }

    buffer[index] = '\0';
    ST7789_DrawString(x, y, buffer, size, color, bg_color);
}

