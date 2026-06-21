#ifndef BSP_SERIAL_H
#define BSP_SERIAL_H

#include "stm32f10x.h"
#include "stdio.h"

#define BSP_SERIAL_TX_TIMEOUT_COUNT  60000U         // 发送超时计数，约等于1秒（根据实际波特率和系统时钟调整）

typedef enum
{
    BSP_SERIAL_OK = 0,
    BSP_SERIAL_ERROR = 1,
    BSP_SERIAL_TIMEOUT = 2
} BSP_SERIAL_Status_t;


BSP_SERIAL_Status_t BSP_SERIAL_SendBuffer(const uint8_t *data, uint16_t len);

void BSP_SERIAL_Init(void);
void BSP_SERIAL_SendByte(uint8_t byte);

#endif // BSP_SERIAL_H
