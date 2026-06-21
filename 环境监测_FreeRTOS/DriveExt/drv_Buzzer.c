#include "drv_Buzzer.h"

static void Buzzer_DelayMs(uint32_t ms)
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

static void Buzzer_SetState(uint8_t on)
{
#if (BUZZER_ACTIVE_LEVEL_HIGH != 0U)
    if (on != 0U)
    {
        GPIO_SetBits(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN);
    }
    else
    {
        GPIO_ResetBits(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN);
    }
#else
    if (on != 0U)
    {
        GPIO_ResetBits(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN);
    }
    else
    {
        GPIO_SetBits(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN);
    }
#endif
}

void Buzzer_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_APB2PeriphClockCmd(BUZZER_GPIO_CLK, ENABLE);

    GPIO_InitStruct.GPIO_Pin = BUZZER_GPIO_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(BUZZER_GPIO_PORT, &GPIO_InitStruct);

    Buzzer_Off();
}

void Buzzer_On(void)
{
    Buzzer_SetState(1U);
}

void Buzzer_Off(void)
{
    Buzzer_SetState(0U);
}

void Buzzer_Toggle(void)
{
    if (GPIO_ReadOutputDataBit(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN) != Bit_RESET)
    {
        Buzzer_Off();
    }
    else
    {
        Buzzer_On();
    }
}

void Buzzer_Beep(uint32_t on_time_ms)
{
    Buzzer_On();
    Buzzer_DelayMs(on_time_ms);
    Buzzer_Off();
}

void Buzzer_Alarm(uint8_t cycles, uint32_t on_time_ms, uint32_t off_time_ms)
{
    uint8_t i;

    if (cycles == 0U)
    {
        return;
    }

    for (i = 0U; i < cycles; i++)
    {
        Buzzer_On();
        Buzzer_DelayMs(on_time_ms);
        Buzzer_Off();

        if (off_time_ms > 0U)
        {
            Buzzer_DelayMs(off_time_ms);
        }
    }
}

void Buzzer_AirQualityAlarm(uint8_t poor_air_flag)
{
    if (poor_air_flag != 0U)
    {
        Buzzer_Alarm(3U, 100U, 80U);
    }
    else
    {
        Buzzer_Off();
    }
}
