#ifndef BSP_I2C_H
#define BSP_I2C_H

#include "stm32f10x.h"

#define BSP_I2C_GPIO_CLK             RCC_APB2Periph_GPIOB
#define BSP_I2C_GPIO_PORT            GPIOB
#define BSP_I2C_SCL_PIN              GPIO_Pin_6
#define BSP_I2C_SDA_PIN              GPIO_Pin_7

typedef enum
{
    BSP_I2C_OK = 0,
    BSP_I2C_ERROR = 1,
    BSP_I2C_ACK_ERROR = 2
} BSP_I2C_Status_t;

void BSP_I2C_Init(void);
BSP_I2C_Status_t BSP_I2C_WriteByte(uint8_t dev_addr, uint8_t reg_addr, uint8_t data);
BSP_I2C_Status_t BSP_I2C_ReadByte(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data);
BSP_I2C_Status_t BSP_I2C_WriteBytes(uint8_t dev_addr, uint8_t reg_addr, const uint8_t *data, uint16_t len);
BSP_I2C_Status_t BSP_I2C_ReadBytes(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len);

#endif // BSP_I2C_H
