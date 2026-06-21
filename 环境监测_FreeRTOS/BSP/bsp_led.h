#ifndef BSP_LED_H
#define BSP_LED_H

#include "stm32f10x.h"

void BSP_LED_Init(void);
void BSP_LED_On(uint8_t led);
void BSP_LED_Off(uint8_t led);
void BSP_LED_Toggle(uint8_t led);

#endif // BSP_LED_H
