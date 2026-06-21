#ifndef BSP_ADC_H
#define BSP_ADC_H

#include "stm32f10x.h"

/*
 * Default MQ135 analog input:
 * PB0 -> ADC1_IN8
 * Change these macros if your wiring is different.
 */
#define BSP_ADC_GPIO_CLK             RCC_APB2Periph_GPIOB
#define BSP_ADC_GPIO_PORT            GPIOB
#define BSP_ADC_PIN                  GPIO_Pin_0
#define BSP_ADC_CHANNEL              ADC_Channel_8
#define BSP_ADC_PERIPH               ADC1
#define BSP_ADC_PERIPH_CLK           RCC_APB2Periph_ADC1

void BSP_ADC_Init(void);
uint16_t BSP_ADC_ReadRaw(void);
uint16_t BSP_ADC_ReadAverage(uint8_t samples);

#endif // BSP_ADC_H
