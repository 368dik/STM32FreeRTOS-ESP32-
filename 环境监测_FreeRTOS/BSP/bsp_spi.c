#include "bsp_spi.h"

static void BSP_SPI_LCD_DelayShort(void)
{
    volatile uint8_t i;

    for (i = 0U; i < BSP_SPI_LCD_SOFT_DELAY; i++)
    {
        __NOP();
    }
}

static void BSP_SPI_LCD_DelayMs(uint32_t ms)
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

static void BSP_SPI_LCD_CS_Low(void)
{
    GPIO_ResetBits(BSP_SPI_LCD_CS_GPIO_PORT, BSP_SPI_LCD_CS_PIN);
}

static void BSP_SPI_LCD_CS_High(void)
{
    GPIO_SetBits(BSP_SPI_LCD_CS_GPIO_PORT, BSP_SPI_LCD_CS_PIN);
}

static void BSP_SPI_LCD_DC_Command(void)
{
    GPIO_ResetBits(BSP_SPI_LCD_DC_GPIO_PORT, BSP_SPI_LCD_DC_PIN);
}

static void BSP_SPI_LCD_DC_Data(void)
{
    GPIO_SetBits(BSP_SPI_LCD_DC_GPIO_PORT, BSP_SPI_LCD_DC_PIN);
}

static void BSP_SPI_LCD_SCK_Low(void)
{
    GPIO_ResetBits(BSP_SPI_LCD_GPIO_PORT, BSP_SPI_LCD_SCK_PIN);
}

static void BSP_SPI_LCD_SCK_High(void)
{
    GPIO_SetBits(BSP_SPI_LCD_GPIO_PORT, BSP_SPI_LCD_SCK_PIN);
}

static void BSP_SPI_LCD_MOSI_Low(void)
{
    GPIO_ResetBits(BSP_SPI_LCD_GPIO_PORT, BSP_SPI_LCD_MOSI_PIN);
}

static void BSP_SPI_LCD_MOSI_High(void)
{
    GPIO_SetBits(BSP_SPI_LCD_GPIO_PORT, BSP_SPI_LCD_MOSI_PIN);
}

void BSP_SPI_LCD_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_APB2PeriphClockCmd(BSP_SPI_LCD_GPIO_CLK | BSP_SPI_LCD_CTRL_GPIO_CLK, ENABLE);

    GPIO_InitStruct.GPIO_Pin = BSP_SPI_LCD_SCK_PIN | BSP_SPI_LCD_MOSI_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BSP_SPI_LCD_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = BSP_SPI_LCD_CS_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BSP_SPI_LCD_CS_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = BSP_SPI_LCD_DC_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BSP_SPI_LCD_DC_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = BSP_SPI_LCD_RST_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BSP_SPI_LCD_RST_GPIO_PORT, &GPIO_InitStruct);

#if (BSP_SPI_LCD_USE_BACKLIGHT != 0U)
    GPIO_InitStruct.GPIO_Pin = BSP_SPI_LCD_BL_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BSP_SPI_LCD_BL_GPIO_PORT, &GPIO_InitStruct);
#endif

    BSP_SPI_LCD_CS_High();
    BSP_SPI_LCD_DC_Data();
    BSP_SPI_LCD_SCK_High();
    BSP_SPI_LCD_MOSI_High();
    GPIO_SetBits(BSP_SPI_LCD_RST_GPIO_PORT, BSP_SPI_LCD_RST_PIN);
    BSP_SPI_LCD_SetBacklight(0U);
}

void BSP_SPI_LCD_WriteByte(uint8_t data)
{
    uint8_t i;

    for (i = 0U; i < 8U; i++)
    {
        BSP_SPI_LCD_SCK_Low();
        BSP_SPI_LCD_DelayShort();

        if ((data & 0x80U) != 0U)
        {
            BSP_SPI_LCD_MOSI_High();
        }
        else
        {
            BSP_SPI_LCD_MOSI_Low();
        }

        BSP_SPI_LCD_DelayShort();
        BSP_SPI_LCD_SCK_High();
        BSP_SPI_LCD_DelayShort();
        data <<= 1;
    }
}

void BSP_SPI_LCD_WriteHalfWord(uint16_t data)
{
    BSP_SPI_LCD_WriteByte((uint8_t)(data >> 8));
    BSP_SPI_LCD_WriteByte((uint8_t)data);
}

void BSP_SPI_LCD_WriteCommand(uint8_t command)
{
    BSP_SPI_LCD_CS_Low();
    BSP_SPI_LCD_DC_Command();
    BSP_SPI_LCD_WriteByte(command);
    BSP_SPI_LCD_CS_High();
}

void BSP_SPI_LCD_WriteData8(uint8_t data)
{
    BSP_SPI_LCD_CS_Low();
    BSP_SPI_LCD_DC_Data();
    BSP_SPI_LCD_WriteByte(data);
    BSP_SPI_LCD_CS_High();
}

void BSP_SPI_LCD_WriteData16(uint16_t data)
{
    BSP_SPI_LCD_CS_Low();
    BSP_SPI_LCD_DC_Data();
    BSP_SPI_LCD_WriteHalfWord(data);
    BSP_SPI_LCD_CS_High();
}

void BSP_SPI_LCD_WriteData16Repeat(uint16_t data, uint32_t count)
{
    BSP_SPI_LCD_CS_Low();
    BSP_SPI_LCD_DC_Data();

    while (count-- > 0U)
    {
        BSP_SPI_LCD_WriteHalfWord(data);
    }

    BSP_SPI_LCD_CS_High();
}

void BSP_SPI_LCD_WriteData16Buffer(const uint16_t *data, uint32_t count)
{
    if (data == 0)
    {
        return;
    }

    BSP_SPI_LCD_CS_Low();
    BSP_SPI_LCD_DC_Data();

    while (count-- > 0U)
    {
        BSP_SPI_LCD_WriteHalfWord(*data);
        data++;
    }

    BSP_SPI_LCD_CS_High();
}

void BSP_SPI_LCD_Reset(void)
{
    GPIO_SetBits(BSP_SPI_LCD_RST_GPIO_PORT, BSP_SPI_LCD_RST_PIN);
    BSP_SPI_LCD_DelayMs(20U);
    GPIO_ResetBits(BSP_SPI_LCD_RST_GPIO_PORT, BSP_SPI_LCD_RST_PIN);
    BSP_SPI_LCD_DelayMs(20U);
    GPIO_SetBits(BSP_SPI_LCD_RST_GPIO_PORT, BSP_SPI_LCD_RST_PIN);
    BSP_SPI_LCD_DelayMs(120U);
}

void BSP_SPI_LCD_SetBacklight(uint8_t enable)
{
#if (BSP_SPI_LCD_USE_BACKLIGHT != 0U)
    if (enable != 0U)
    {
        GPIO_SetBits(BSP_SPI_LCD_BL_GPIO_PORT, BSP_SPI_LCD_BL_PIN);
    }
    else
    {
        GPIO_ResetBits(BSP_SPI_LCD_BL_GPIO_PORT, BSP_SPI_LCD_BL_PIN);
    }
#else
    (void)enable;
#endif
}

