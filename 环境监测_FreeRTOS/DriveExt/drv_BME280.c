#include "drv_BME280.h"
#include "bsp_i2c.h"

#define BME280_REG_CHIP_ID           0xD0U
#define BME280_REG_RESET             0xE0U
#define BME280_REG_STATUS            0xF3U
#define BME280_REG_CTRL_HUM          0xF2U
#define BME280_REG_CTRL_MEAS         0xF4U
#define BME280_REG_CONFIG            0xF5U
#define BME280_REG_PRESS_MSB         0xF7U
#define BME280_REG_CALIB00           0x88U
#define BME280_REG_CALIB26           0xE1U

#define BME280_CMD_RESET             0xB6U
#define BME280_STATUS_IM_UPDATE      0x01U
#define BME280_STATUS_MEASURING      0x08U

typedef struct
{
    uint16_t dig_T1;
    int16_t dig_T2;
    int16_t dig_T3;
    uint16_t dig_P1;
    int16_t dig_P2;
    int16_t dig_P3;
    int16_t dig_P4;
    int16_t dig_P5;
    int16_t dig_P6;
    int16_t dig_P7;
    int16_t dig_P8;
    int16_t dig_P9;
    uint8_t dig_H1;
    int16_t dig_H2;
    uint8_t dig_H3;
    int16_t dig_H4;
    int16_t dig_H5;
    int8_t dig_H6;
    int32_t t_fine;
} BME280_Calibration_t;

static BME280_Calibration_t bme280_calib;
static uint8_t bme280_initialized = 0U;

static void BME280_DelayMs(uint32_t ms)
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

static uint16_t BME280_ReadU16LE(const uint8_t *buffer)
{
    return (uint16_t)(((uint16_t)buffer[1] << 8) | buffer[0]);
}

static int16_t BME280_ReadS16LE(const uint8_t *buffer)
{
    return (int16_t)BME280_ReadU16LE(buffer);
}

static BME280_Status_t BME280_ReadRegister(uint8_t reg_addr, uint8_t *value)
{
    if (BSP_I2C_ReadByte(BME280_I2C_ADDRESS, reg_addr, value) != BSP_I2C_OK)
    {
        return BME280_ERROR;
    }

    return BME280_OK;
}

static BME280_Status_t BME280_WriteRegister(uint8_t reg_addr, uint8_t value)
{
    if (BSP_I2C_WriteByte(BME280_I2C_ADDRESS, reg_addr, value) != BSP_I2C_OK)
    {
        return BME280_ERROR;
    }

    return BME280_OK;
}

static BME280_Status_t BME280_ReadRegisters(uint8_t reg_addr, uint8_t *buffer, uint16_t len)
{
    if (BSP_I2C_ReadBytes(BME280_I2C_ADDRESS, reg_addr, buffer, len) != BSP_I2C_OK)
    {
        return BME280_ERROR;
    }

    return BME280_OK;
}

static BME280_Status_t BME280_WaitCalibrationReady(void)
{
    uint8_t status;
    uint16_t retry;

    for (retry = 0U; retry < 100U; retry++)
    {
        if (BME280_ReadRegister(BME280_REG_STATUS, &status) != BME280_OK)
        {
            return BME280_ERROR;
        }

        if ((status & BME280_STATUS_IM_UPDATE) == 0U)
        {
            return BME280_OK;
        }

        BME280_DelayMs(2U);
    }

    return BME280_ERROR;
}

static BME280_Status_t BME280_ReadCalibrationData(void)
{
    uint8_t calib1[26];
    uint8_t calib2[7];

    if (BME280_ReadRegisters(BME280_REG_CALIB00, calib1, sizeof(calib1)) != BME280_OK)
    {
        return BME280_ERROR;
    }

    if (BME280_ReadRegisters(BME280_REG_CALIB26, calib2, sizeof(calib2)) != BME280_OK)
    {
        return BME280_ERROR;
    }

    bme280_calib.dig_T1 = BME280_ReadU16LE(&calib1[0]);
    bme280_calib.dig_T2 = BME280_ReadS16LE(&calib1[2]);
    bme280_calib.dig_T3 = BME280_ReadS16LE(&calib1[4]);
    bme280_calib.dig_P1 = BME280_ReadU16LE(&calib1[6]);
    bme280_calib.dig_P2 = BME280_ReadS16LE(&calib1[8]);
    bme280_calib.dig_P3 = BME280_ReadS16LE(&calib1[10]);
    bme280_calib.dig_P4 = BME280_ReadS16LE(&calib1[12]);
    bme280_calib.dig_P5 = BME280_ReadS16LE(&calib1[14]);
    bme280_calib.dig_P6 = BME280_ReadS16LE(&calib1[16]);
    bme280_calib.dig_P7 = BME280_ReadS16LE(&calib1[18]);
    bme280_calib.dig_P8 = BME280_ReadS16LE(&calib1[20]);
    bme280_calib.dig_P9 = BME280_ReadS16LE(&calib1[22]);
    bme280_calib.dig_H1 = calib1[25];
    bme280_calib.dig_H2 = BME280_ReadS16LE(&calib2[0]);
    bme280_calib.dig_H3 = calib2[2];
    bme280_calib.dig_H4 = (int16_t)((((int16_t)calib2[3]) << 4) | (calib2[4] & 0x0FU));
    bme280_calib.dig_H5 = (int16_t)((((int16_t)calib2[5]) << 4) | (calib2[4] >> 4));
    bme280_calib.dig_H6 = (int8_t)calib2[6];

    return BME280_OK;
}

static int32_t BME280_CompensateTemperature(int32_t adc_temperature)
{
    int32_t var1;
    int32_t var2;

    var1 = ((((adc_temperature >> 3) - ((int32_t)bme280_calib.dig_T1 << 1))) *
            ((int32_t)bme280_calib.dig_T2)) >> 11;

    var2 = (((((adc_temperature >> 4) - ((int32_t)bme280_calib.dig_T1)) *
              ((adc_temperature >> 4) - ((int32_t)bme280_calib.dig_T1))) >> 12) *
            ((int32_t)bme280_calib.dig_T3)) >> 14;

    bme280_calib.t_fine = var1 + var2;
    return (bme280_calib.t_fine * 5 + 128) >> 8;
}

static uint32_t BME280_CompensatePressure(int32_t adc_pressure)
{
    int64_t var1;
    int64_t var2;
    int64_t pressure;

    var1 = ((int64_t)bme280_calib.t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)bme280_calib.dig_P6;
    var2 = var2 + ((var1 * (int64_t)bme280_calib.dig_P5) << 17);
    var2 = var2 + (((int64_t)bme280_calib.dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)bme280_calib.dig_P3) >> 8) +
           ((var1 * (int64_t)bme280_calib.dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1) * (int64_t)bme280_calib.dig_P1) >> 33;

    if (var1 == 0)
    {
        return 0U;
    }

    pressure = 1048576 - adc_pressure;
    pressure = (((pressure << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)bme280_calib.dig_P9) * (pressure >> 13) * (pressure >> 13)) >> 25;
    var2 = (((int64_t)bme280_calib.dig_P8) * pressure) >> 19;
    pressure = ((pressure + var1 + var2) >> 8) + (((int64_t)bme280_calib.dig_P7) << 4);

    return (uint32_t)(pressure / 256U);
}

static uint32_t BME280_CompensateHumidity(int32_t adc_humidity)
{
    int32_t var1;

    var1 = bme280_calib.t_fine - 76800;
    var1 = (((((adc_humidity << 14) - (((int32_t)bme280_calib.dig_H4) << 20) -
               (((int32_t)bme280_calib.dig_H5) * var1)) + 16384) >> 15) *
            (((((((var1 * ((int32_t)bme280_calib.dig_H6)) >> 10) *
                 (((var1 * ((int32_t)bme280_calib.dig_H3)) >> 11) + 32768)) >> 10) +
               2097152) * ((int32_t)bme280_calib.dig_H2) + 8192) >> 14));

    var1 = var1 - (((((var1 >> 15) * (var1 >> 15)) >> 7) *
                     ((int32_t)bme280_calib.dig_H1)) >> 4);

    if (var1 < 0)
    {
        var1 = 0;
    }

    if (var1 > 419430400)
    {
        var1 = 419430400;
    }

    return (uint32_t)((((uint32_t)(var1 >> 12)) * 1000U + 512U) / 1024U);
}

void BME280_Init(void)
{
    uint8_t chip_id;

    BSP_I2C_Init();
    bme280_initialized = 0U;

    if (BME280_ReadChipID(&chip_id) != BME280_OK)
    {
        return;
    }

    if (chip_id != BME280_CHIP_ID)
    {
        return;
    }

    if (BME280_WriteRegister(BME280_REG_RESET, BME280_CMD_RESET) != BME280_OK)
    {
        return;
    }

    BME280_DelayMs(3U);

    if (BME280_WaitCalibrationReady() != BME280_OK)
    {
        return;
    }

    if (BME280_ReadCalibrationData() != BME280_OK)
    {
        return;
    }

    if (BME280_SetSampling(BME280_SAMPLING_X1,
                           BME280_SAMPLING_X1,
                           BME280_SAMPLING_X1,
                           BME280_MODE_NORMAL,
                           BME280_STANDBY_1000_MS,
                           BME280_FILTER_OFF) != BME280_OK)
    {
        return;
    }

    bme280_initialized = 1U;
}

BME280_Status_t BME280_IsReady(void)
{
    return (bme280_initialized != 0U) ? BME280_OK : BME280_NOT_FOUND;
}

BME280_Status_t BME280_ReadChipID(uint8_t *chip_id)
{
    if (chip_id == 0)
    {
        return BME280_ERROR;
    }

    return BME280_ReadRegister(BME280_REG_CHIP_ID, chip_id);
}

BME280_Status_t BME280_SetSampling(BME280_Sampling_t osrs_t,
                                   BME280_Sampling_t osrs_p,
                                   BME280_Sampling_t osrs_h,
                                   BME280_Mode_t mode,
                                   BME280_Standby_t standby,
                                   BME280_Filter_t filter)
{
    uint8_t ctrl_hum;
    uint8_t ctrl_meas;
    uint8_t config;

    ctrl_hum = (uint8_t)(osrs_h & 0x07U);
    ctrl_meas = (uint8_t)(((osrs_t & 0x07U) << 5) | ((osrs_p & 0x07U) << 2) | (mode & 0x03U));
    config = (uint8_t)(((standby & 0x07U) << 5) | ((filter & 0x07U) << 2));

    if (BME280_WriteRegister(BME280_REG_CTRL_HUM, ctrl_hum) != BME280_OK)
    {
        return BME280_ERROR;
    }

    if (BME280_WriteRegister(BME280_REG_CONFIG, config) != BME280_OK)
    {
        return BME280_ERROR;
    }

    if (BME280_WriteRegister(BME280_REG_CTRL_MEAS, ctrl_meas) != BME280_OK)
    {
        return BME280_ERROR;
    }

    return BME280_OK;
}

BME280_Status_t BME280_ReadRaw(int32_t *raw_temperature, int32_t *raw_pressure, int32_t *raw_humidity)
{
    uint8_t buffer[8];

    if ((raw_temperature == 0) || (raw_pressure == 0) || (raw_humidity == 0))
    {
        return BME280_ERROR;
    }

    if (BME280_ReadRegisters(BME280_REG_PRESS_MSB, buffer, sizeof(buffer)) != BME280_OK)
    {
        return BME280_ERROR;
    }

    *raw_pressure = (int32_t)((((uint32_t)buffer[0]) << 12) |
                              (((uint32_t)buffer[1]) << 4) |
                              (((uint32_t)buffer[2]) >> 4));

    *raw_temperature = (int32_t)((((uint32_t)buffer[3]) << 12) |
                                 (((uint32_t)buffer[4]) << 4) |
                                 (((uint32_t)buffer[5]) >> 4));

    *raw_humidity = (int32_t)((((uint32_t)buffer[6]) << 8) | buffer[7]);

    return BME280_OK;
}

BME280_Status_t BME280_ReadData(BME280_Data_t *data)
{
    int32_t raw_temperature;
    int32_t raw_pressure;
    int32_t raw_humidity;

    if ((data == 0) || (bme280_initialized == 0U))
    {
        return BME280_ERROR;
    }

    if (BME280_ReadRaw(&raw_temperature, &raw_pressure, &raw_humidity) != BME280_OK)
    {
        return BME280_ERROR;
    }

    data->temperature_centi_c = BME280_CompensateTemperature(raw_temperature);
    data->pressure_pa = BME280_CompensatePressure(raw_pressure);
    data->humidity_milli_pct = BME280_CompensateHumidity(raw_humidity);

    return BME280_OK;
}
