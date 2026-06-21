#ifndef BSP_SPI_H
#define BSP_SPI_H

#include "stm32f10x.h"

/*
 * LCD wiring based on the user's actual breadboard connection.
 * This driver uses software SPI on GPIO instead of hardware SPI1.
 */
#define BSP_SPI_LCD_GPIO_CLK         RCC_APB2Periph_GPIOA
#define BSP_SPI_LCD_GPIO_PORT        GPIOA
#define BSP_SPI_LCD_SCK_PIN          GPIO_Pin_1
#define BSP_SPI_LCD_MOSI_PIN         GPIO_Pin_2
#define BSP_SPI_LCD_SOFT_DELAY       2U

#define BSP_SPI_LCD_CTRL_GPIO_CLK    RCC_APB2Periph_GPIOA
#define BSP_SPI_LCD_CS_GPIO_PORT     GPIOA
#define BSP_SPI_LCD_CS_PIN           GPIO_Pin_5
#define BSP_SPI_LCD_DC_GPIO_PORT     GPIOA
#define BSP_SPI_LCD_DC_PIN           GPIO_Pin_4
#define BSP_SPI_LCD_RST_GPIO_PORT    GPIOA
#define BSP_SPI_LCD_RST_PIN          GPIO_Pin_3
#define BSP_SPI_LCD_BL_GPIO_PORT     GPIOA
#define BSP_SPI_LCD_BL_PIN           GPIO_Pin_6
#define BSP_SPI_LCD_USE_BACKLIGHT    1U

void BSP_SPI_LCD_Init(void);
void BSP_SPI_LCD_WriteByte(uint8_t data);
void BSP_SPI_LCD_WriteHalfWord(uint16_t data);
void BSP_SPI_LCD_WriteCommand(uint8_t command);
void BSP_SPI_LCD_WriteData8(uint8_t data);
void BSP_SPI_LCD_WriteData16(uint16_t data);
void BSP_SPI_LCD_WriteData16Repeat(uint16_t data, uint32_t count);
void BSP_SPI_LCD_WriteData16Buffer(const uint16_t *data, uint32_t count);
void BSP_SPI_LCD_Reset(void);
void BSP_SPI_LCD_SetBacklight(uint8_t enable);

#endif // BSP_SPI_H
