#include "bsp_adc.h"

void BSP_ADC_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    ADC_InitTypeDef ADC_InitStruct;

    RCC_APB2PeriphClockCmd(BSP_ADC_GPIO_CLK | BSP_ADC_PERIPH_CLK, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);

    GPIO_InitStruct.GPIO_Pin = BSP_ADC_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BSP_ADC_GPIO_PORT, &GPIO_InitStruct);

    ADC_DeInit(BSP_ADC_PERIPH);
    ADC_InitStruct.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStruct.ADC_ScanConvMode = DISABLE;
    ADC_InitStruct.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStruct.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStruct.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStruct.ADC_NbrOfChannel = 1U;
    ADC_Init(BSP_ADC_PERIPH, &ADC_InitStruct);

    ADC_Cmd(BSP_ADC_PERIPH, ENABLE);
    ADC_ResetCalibration(BSP_ADC_PERIPH);
    while (ADC_GetResetCalibrationStatus(BSP_ADC_PERIPH) == SET)
    {
    }

    ADC_StartCalibration(BSP_ADC_PERIPH);
    while (ADC_GetCalibrationStatus(BSP_ADC_PERIPH) == SET)
    {
    }
}

uint16_t BSP_ADC_ReadRaw(void)
{
    ADC_RegularChannelConfig(BSP_ADC_PERIPH, BSP_ADC_CHANNEL, 1U, ADC_SampleTime_239Cycles5);
    ADC_SoftwareStartConvCmd(BSP_ADC_PERIPH, ENABLE);

    while (ADC_GetFlagStatus(BSP_ADC_PERIPH, ADC_FLAG_EOC) == RESET)
    {
    }

    return (uint16_t)ADC_GetConversionValue(BSP_ADC_PERIPH);
}

uint16_t BSP_ADC_ReadAverage(uint8_t samples)
{
    uint8_t i;
    uint32_t sum = 0U;

    if (samples == 0U)
    {
        samples = 1U;
    }

    for (i = 0U; i < samples; i++)
    {
        sum += BSP_ADC_ReadRaw();
    }

    return (uint16_t)(sum / samples);
}
