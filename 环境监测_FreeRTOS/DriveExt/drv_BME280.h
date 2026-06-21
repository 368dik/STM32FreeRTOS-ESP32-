#ifndef DRV_BME280_H
#define DRV_BME280_H

#include "stm32f10x.h"

#define BME280_I2C_ADDRESS_LOW       0x76U
#define BME280_I2C_ADDRESS_HIGH      0x77U
#define BME280_I2C_ADDRESS           BME280_I2C_ADDRESS_LOW
#define BME280_CHIP_ID               0x60U

typedef enum
{
    BME280_OK = 0,
    BME280_ERROR = 1,
    BME280_NOT_FOUND = 2
} BME280_Status_t;

typedef enum
{
    BME280_MODE_SLEEP = 0x00U,
    BME280_MODE_FORCED = 0x01U,
    BME280_MODE_NORMAL = 0x03U
} BME280_Mode_t;

typedef enum
{
    BME280_SAMPLING_SKIPPED = 0x00U,
    BME280_SAMPLING_X1 = 0x01U,
    BME280_SAMPLING_X2 = 0x02U,
    BME280_SAMPLING_X4 = 0x03U,
    BME280_SAMPLING_X8 = 0x04U,
    BME280_SAMPLING_X16 = 0x05U
} BME280_Sampling_t;

typedef enum
{
    BME280_FILTER_OFF = 0x00U,
    BME280_FILTER_X2 = 0x01U,
    BME280_FILTER_X4 = 0x02U,
    BME280_FILTER_X8 = 0x03U,
    BME280_FILTER_X16 = 0x04U
} BME280_Filter_t;

typedef enum
{
    BME280_STANDBY_0P5_MS = 0x00U,
    BME280_STANDBY_62P5_MS = 0x01U,
    BME280_STANDBY_125_MS = 0x02U,
    BME280_STANDBY_250_MS = 0x03U,
    BME280_STANDBY_500_MS = 0x04U,
    BME280_STANDBY_1000_MS = 0x05U,
    BME280_STANDBY_10_MS = 0x06U,
    BME280_STANDBY_20_MS = 0x07U
} BME280_Standby_t;

typedef struct
{
    int32_t temperature_centi_c;
    uint32_t pressure_pa;
    uint32_t humidity_milli_pct;
} BME280_Data_t;

void BME280_Init(void);
BME280_Status_t BME280_IsReady(void);                           // 检测传感器是否准备好
BME280_Status_t BME280_ReadChipID(uint8_t *chip_id);            // 读取芯片ID，验证传感器连接          
BME280_Status_t BME280_SetSampling(BME280_Sampling_t osrs_t,    
                                   BME280_Sampling_t osrs_p,    
                                   BME280_Sampling_t osrs_h,    
                                   BME280_Mode_t mode,
                                   BME280_Standby_t standby,
                                   BME280_Filter_t filter);             // 配置采样率、工作模式、滤波器和待机时间
BME280_Status_t BME280_ReadRaw(int32_t *raw_temperature, int32_t *raw_pressure, int32_t *raw_humidity); // 读取原始数据
BME280_Status_t BME280_ReadData(BME280_Data_t *data);// 读取并校准数据，返回温度（单位：0.01°C，这里为有符号整数）、压力（单位：Pa）和湿度（单位：0.001%RH，这里为无符号整数）

#endif // DRV_BME280_H
