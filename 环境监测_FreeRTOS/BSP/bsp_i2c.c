#include "bsp_i2c.h"

static void BSP_I2C_Delay(void)
{
    volatile uint8_t i;

    for (i = 0U; i < 12U; i++)
    {
        __NOP();
    }
}

static void BSP_I2C_SDA_Output(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    GPIO_InitStruct.GPIO_Pin = BSP_I2C_SDA_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BSP_I2C_GPIO_PORT, &GPIO_InitStruct);
}

static void BSP_I2C_SDA_Input(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    GPIO_InitStruct.GPIO_Pin = BSP_I2C_SDA_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BSP_I2C_GPIO_PORT, &GPIO_InitStruct);
}

static void BSP_I2C_SCL_High(void)
{
    GPIO_SetBits(BSP_I2C_GPIO_PORT, BSP_I2C_SCL_PIN);
}

static void BSP_I2C_SCL_Low(void)
{
    GPIO_ResetBits(BSP_I2C_GPIO_PORT, BSP_I2C_SCL_PIN);
}

static void BSP_I2C_SDA_High(void)
{
    GPIO_SetBits(BSP_I2C_GPIO_PORT, BSP_I2C_SDA_PIN);
}

static void BSP_I2C_SDA_Low(void)
{
    GPIO_ResetBits(BSP_I2C_GPIO_PORT, BSP_I2C_SDA_PIN);
}

static uint8_t BSP_I2C_SDA_Read(void)
{
    return (uint8_t)GPIO_ReadInputDataBit(BSP_I2C_GPIO_PORT, BSP_I2C_SDA_PIN);
}

static void BSP_I2C_Start(void)
{
    BSP_I2C_SDA_Output();
    BSP_I2C_SDA_High();
    BSP_I2C_SCL_High();
    BSP_I2C_Delay();
    BSP_I2C_SDA_Low();
    BSP_I2C_Delay();
    BSP_I2C_SCL_Low();
}

static void BSP_I2C_Stop(void)
{
    BSP_I2C_SDA_Output();
    BSP_I2C_SCL_Low();
    BSP_I2C_SDA_Low();
    BSP_I2C_Delay();
    BSP_I2C_SCL_High();
    BSP_I2C_Delay();
    BSP_I2C_SDA_High();
    BSP_I2C_Delay();
}

static BSP_I2C_Status_t BSP_I2C_WaitAck(void)
{
    uint16_t timeout = 0U;

    BSP_I2C_SDA_Input();
    BSP_I2C_SDA_High();
    BSP_I2C_Delay();
    BSP_I2C_SCL_High();
    BSP_I2C_Delay();

    while (BSP_I2C_SDA_Read() != 0U)
    {
        timeout++;
        if (timeout > 250U)
        {
            BSP_I2C_Stop();
            return BSP_I2C_ACK_ERROR;
        }
    }

    BSP_I2C_SCL_Low();
    BSP_I2C_SDA_Output();
    return BSP_I2C_OK;
}

static void BSP_I2C_SendAck(uint8_t ack)
{
    BSP_I2C_SDA_Output();
    BSP_I2C_SCL_Low();

    if (ack != 0U)
    {
        BSP_I2C_SDA_High();
    }
    else
    {
        BSP_I2C_SDA_Low();
    }

    BSP_I2C_Delay();
    BSP_I2C_SCL_High();
    BSP_I2C_Delay();
    BSP_I2C_SCL_Low();
}

static void BSP_I2C_SendByteInternal(uint8_t data)
{
    uint8_t i;

    BSP_I2C_SDA_Output();
    BSP_I2C_SCL_Low();

    for (i = 0U; i < 8U; i++)
    {
        if ((data & 0x80U) != 0U)
        {
            BSP_I2C_SDA_High();
        }
        else
        {
            BSP_I2C_SDA_Low();
        }

        data <<= 1;
        BSP_I2C_Delay();
        BSP_I2C_SCL_High();
        BSP_I2C_Delay();
        BSP_I2C_SCL_Low();
        BSP_I2C_Delay();
    }
}

static uint8_t BSP_I2C_ReadByteInternal(uint8_t ack)
{
    uint8_t i;
    uint8_t data = 0U;

    BSP_I2C_SDA_Input();

    for (i = 0U; i < 8U; i++)
    {
        data <<= 1;
        BSP_I2C_SCL_Low();
        BSP_I2C_Delay();
        BSP_I2C_SCL_High();
        BSP_I2C_Delay();

        if (BSP_I2C_SDA_Read() != 0U)
        {
            data |= 0x01U;
        }
    }

    BSP_I2C_SCL_Low();
    BSP_I2C_SendAck(ack);
    return data;
}

void BSP_I2C_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_APB2PeriphClockCmd(BSP_I2C_GPIO_CLK, ENABLE);

    GPIO_InitStruct.GPIO_Pin = BSP_I2C_SCL_PIN | BSP_I2C_SDA_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BSP_I2C_GPIO_PORT, &GPIO_InitStruct);

    BSP_I2C_SCL_High();
    BSP_I2C_SDA_High();
}

BSP_I2C_Status_t BSP_I2C_WriteByte(uint8_t dev_addr, uint8_t reg_addr, uint8_t data)
{
    return BSP_I2C_WriteBytes(dev_addr, reg_addr, &data, 1U);
}

BSP_I2C_Status_t BSP_I2C_ReadByte(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data)
{
    if (data == 0)
    {
        return BSP_I2C_ERROR;
    }

    return BSP_I2C_ReadBytes(dev_addr, reg_addr, data, 1U);
}

BSP_I2C_Status_t BSP_I2C_WriteBytes(uint8_t dev_addr, uint8_t reg_addr, const uint8_t *data, uint16_t len)
{
    uint16_t i;

    if ((data == 0) || (len == 0U))
    {
        return BSP_I2C_ERROR;
    }

    BSP_I2C_Start();
    BSP_I2C_SendByteInternal((uint8_t)(dev_addr << 1));
    if (BSP_I2C_WaitAck() != BSP_I2C_OK)
    {
        return BSP_I2C_ACK_ERROR;
    }

    BSP_I2C_SendByteInternal(reg_addr);
    if (BSP_I2C_WaitAck() != BSP_I2C_OK)
    {
        return BSP_I2C_ACK_ERROR;
    }

    for (i = 0U; i < len; i++)
    {
        BSP_I2C_SendByteInternal(data[i]);
        if (BSP_I2C_WaitAck() != BSP_I2C_OK)
        {
            return BSP_I2C_ACK_ERROR;
        }
    }

    BSP_I2C_Stop();
    return BSP_I2C_OK;
}

BSP_I2C_Status_t BSP_I2C_ReadBytes(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len)
{
    uint16_t i;

    if ((data == 0) || (len == 0U))
    {
        return BSP_I2C_ERROR;
    }

    BSP_I2C_Start();
    BSP_I2C_SendByteInternal((uint8_t)(dev_addr << 1));
    if (BSP_I2C_WaitAck() != BSP_I2C_OK)
    {
        return BSP_I2C_ACK_ERROR;
    }

    BSP_I2C_SendByteInternal(reg_addr);
    if (BSP_I2C_WaitAck() != BSP_I2C_OK)
    {
        return BSP_I2C_ACK_ERROR;
    }

    BSP_I2C_Start();
    BSP_I2C_SendByteInternal((uint8_t)((dev_addr << 1) | 0x01U));
    if (BSP_I2C_WaitAck() != BSP_I2C_OK)
    {
        return BSP_I2C_ACK_ERROR;
    }

    for (i = 0U; i < len; i++)
    {
        data[i] = BSP_I2C_ReadByteInternal((uint8_t)((i == (len - 1U)) ? 1U : 0U));
    }

    BSP_I2C_Stop();
    return BSP_I2C_OK;
}
