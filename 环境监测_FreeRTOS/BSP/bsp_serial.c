#include "bsp_serial.h"

void BSP_SERIAL_Init(void)
{
    // USART1_TX: PA9
    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);
    // USART1_TX
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
    //UART1_RX
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    USART_InitTypeDef USART_InitStruct;

    USART_InitStruct.USART_BaudRate = 115200;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_Init(USART1, &USART_InitStruct);

    USART_Cmd(USART1, ENABLE);

}

//等待发送数据寄存器空，不用while循环，改为计数器方式，防止死循环
static BSP_SERIAL_Status_t BSP_SERIAL_WaitTXE(void)
{
    uint32_t timeout = BSP_SERIAL_TX_TIMEOUT_COUNT;

    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
    {
        if (timeout-- == 0U)
        {
            return BSP_SERIAL_TIMEOUT;
        }
    }

    return BSP_SERIAL_OK;
}

//等待发送完成标志，防止数据未完全发送就继续发送下一个字节，也不用while循环，改为计数器方式，防止死循环
static BSP_SERIAL_Status_t BSP_SERIAL_WaitTC(void)
{
    uint32_t timeout = BSP_SERIAL_TX_TIMEOUT_COUNT;

    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET)
    {
        if (timeout-- == 0U)
        {
            return BSP_SERIAL_TIMEOUT;
        }
    }

    return BSP_SERIAL_OK;
}

void BSP_SERIAL_SendByte(uint8_t byte)
{
    if (BSP_SERIAL_WaitTXE() == BSP_SERIAL_OK)
    {
        USART_SendData(USART1, byte);
    }
}

//发送数据缓冲区
BSP_SERIAL_Status_t BSP_SERIAL_SendBuffer(const uint8_t *data, uint16_t len)
{
    uint16_t i;
    BSP_SERIAL_Status_t status;

    if ((data == 0) || (len == 0U))
    {
        return BSP_SERIAL_ERROR;
    }

    for (i = 0U; i < len; i++)
    {
        status = BSP_SERIAL_WaitTXE();
        if (status != BSP_SERIAL_OK)
        {
            return status;
        }

        USART_SendData(USART1, data[i]);
    }

    return BSP_SERIAL_WaitTC();
}


//printf函数重定向
int fputc(int ch, FILE *f)
{
    BSP_SERIAL_SendByte((uint8_t)ch);
    return ch;
}