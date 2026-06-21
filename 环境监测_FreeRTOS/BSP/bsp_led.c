#include "bsp_led.h"

void BSP_LED_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    GPIO_InitTypeDef GPIO_InitStruct;

    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

}


void BSP_LED_On(uint8_t led)
{
 
     GPIO_SetBits(GPIOA, GPIO_Pin_0);

}

void BSP_LED_Off(uint8_t led)
{
    GPIO_ResetBits(GPIOA, GPIO_Pin_0);
}

void BSP_LED_Toggle(uint8_t led)
{
    if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_0) == Bit_SET)
    {
        GPIO_ResetBits(GPIOA, GPIO_Pin_0);
    }
    else
    {
        GPIO_SetBits(GPIOA, GPIO_Pin_0);
    }
}
