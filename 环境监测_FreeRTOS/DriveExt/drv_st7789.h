#ifndef DRV_ST7789_H
#define DRV_ST7789_H

#include "stm32f10x.h"

#define ST7789_WIDTH                 240U
#define ST7789_HEIGHT                240U
#define ST7789_X_OFFSET              0U
#define ST7789_Y_OFFSET              0U

#define ST7789_BLACK                 0x0000U
#define ST7789_WHITE                 0xFFFFU
#define ST7789_RED                   0xF800U
#define ST7789_GREEN                 0x07E0U
#define ST7789_BLUE                  0x001FU
#define ST7789_YELLOW                0xFFE0U
#define ST7789_CYAN                  0x07FFU
#define ST7789_MAGENTA               0xF81FU

#define ST7789_RGB565(r, g, b)       (uint16_t)((((r) & 0xF8U) << 8) | (((g) & 0xFCU) << 3) | ((b) >> 3))

void ST7789_Init(void);
void ST7789_SetRotation(uint8_t rotation);      // rotation取值0-3，分别对应0度、90度、180度、270度旋转
void ST7789_SetBacklight(uint8_t enable);       // enable为1表示打开背光，0表示关闭背光
void ST7789_DisplayOn(void);                    // 打开显示
void ST7789_DisplayOff(void);
void ST7789_Clear(uint16_t color);              // 用指定颜色清屏
void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);    // 绘制填充矩形
void ST7789_DrawImage(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *data);  // 绘制图像，data为RGB565格式的像素数据，长度应为width*height
void ST7789_DrawChar(uint16_t x, uint16_t y, char ch, uint8_t size, uint16_t color, uint16_t bg_color);
void ST7789_DrawString(uint16_t x, uint16_t y, const char *str, uint8_t size, uint16_t color, uint16_t bg_color);
void ST7789_DrawNumber(uint16_t x, uint16_t y, int32_t number, uint8_t size, uint16_t color, uint16_t bg_color);
void ST7789_DrawFloat(uint16_t x, uint16_t y, float number, uint8_t decimals, uint8_t size, uint16_t color, uint16_t bg_color);// 绘制浮点数，decimals为小数位数,size为字体大小
#endif

