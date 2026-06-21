#include "bsp_key.h"

static void BSP_KEY_DelayMs(uint32_t ms)
{
    uint32_t i;

    for (i = 0; i < ms * 8000U; i++)
    {
        __NOP();
    }
}

static uint8_t BSP_KEY_ReadRaw(void)
{
    uint8_t key_state = BSP_KEY_NONE;

    if (GPIO_ReadInputDataBit(BSP_KEY_GPIO_PORT, BSP_KEY1_PIN) == Bit_RESET)
    {
        BSP_KEY_DelayMs(10U);
        if (GPIO_ReadInputDataBit(BSP_KEY_GPIO_PORT, BSP_KEY1_PIN) == Bit_RESET)
        {
            key_state |= BSP_KEY1;
        }
    }

    if (GPIO_ReadInputDataBit(BSP_KEY_GPIO_PORT, BSP_KEY2_PIN) == Bit_RESET)
    {
        BSP_KEY_DelayMs(10U);
        if (GPIO_ReadInputDataBit(BSP_KEY_GPIO_PORT, BSP_KEY2_PIN) == Bit_RESET)
        {
            key_state |= BSP_KEY2;
        }
    }

    if (GPIO_ReadInputDataBit(BSP_KEY_GPIO_PORT, BSP_KEY3_PIN) == Bit_RESET)
    {
        BSP_KEY_DelayMs(10U);
        if (GPIO_ReadInputDataBit(BSP_KEY_GPIO_PORT, BSP_KEY3_PIN) == Bit_RESET)
        {
            key_state |= BSP_KEY3;
        }
    }

    return key_state;
}

void BSP_KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_APB2PeriphClockCmd(BSP_KEY_GPIO_CLK | BSP_KEY_AFIO_CLK, ENABLE);

    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStruct.GPIO_Pin = BSP_KEY_AVAILABLE_MASK;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(BSP_KEY_GPIO_PORT, &GPIO_InitStruct);
}

BSP_KeyTypeDef BSP_KEY_Scan(void)
{
    return (BSP_KeyTypeDef)BSP_KEY_ReadRaw();
}
