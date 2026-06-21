#ifndef BSP_KEY_H
#define BSP_KEY_H

#include "stm32f10x.h"
#include "FreeRTOS.h"

//存放按键状态的枚举
typedef enum
{
    BSP_KEY_NONE = 0x00U,
    BSP_KEY1 = 0x01U,
    BSP_KEY2 = 0x02U,
    BSP_KEY3 = 0x04U    
}BSP_KeyTypeDef;

/*
 * PA13/PA14 are SWDIO/SWCLK and must stay reserved for programming/debug.
 * PA13/PA14 are kept for SWD. PA0/PA1/PA2 are used by LEDs.
 */
#define BSP_KEY_GPIO_PORT      GPIOB
#define BSP_KEY_GPIO_CLK       RCC_APB2Periph_GPIOB
#define BSP_KEY_AFIO_CLK       RCC_APB2Periph_AFIO
#define BSP_KEY_AVAILABLE_MASK (GPIO_Pin_12| GPIO_Pin_13 | GPIO_Pin_14)
#define BSP_KEY1_PIN           GPIO_Pin_12
#define BSP_KEY2_PIN           GPIO_Pin_13
#define BSP_KEY3_PIN           GPIO_Pin_14

void BSP_KEY_Init(void);
BSP_KeyTypeDef BSP_KEY_Scan(void);

#endif // BSP_KEY_H
