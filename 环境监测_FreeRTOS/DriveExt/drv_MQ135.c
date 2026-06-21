#include "drv_MQ135.h"
#include "bsp_adc.h"

static float mq135_baseline_aqi = MQ135_DEFAULT_BASELINE_AQI;
static uint32_t mq135_press_time_ms = 0U;
static uint8_t mq135_calibration_latched = 0U;

void MQ135_Init(void)
{
    BSP_ADC_Init();
    mq135_baseline_aqi = MQ135_DEFAULT_BASELINE_AQI;
    mq135_press_time_ms = 0U;
    mq135_calibration_latched = 0U;
}

uint16_t MQ135_ReadRawADC(void)
{
    return BSP_ADC_ReadAverage(16U);
}

float MQ135_ReadVoltage(void)
{
    uint16_t adc_raw = MQ135_ReadRawADC();

    return ((float)adc_raw * MQ135_VREF) / MQ135_ADC_MAX_VALUE;
}

float MQ135_CalcSensorResistanceKOhm(uint16_t adc_raw)
{
    float voltage_v;

    if (adc_raw == 0U)
    {
        return 0.0f;
    }

    if (adc_raw >= (uint16_t)MQ135_ADC_MAX_VALUE)
    {
        return 1000000.0f;
    }

    voltage_v = ((float)adc_raw * MQ135_VREF) / MQ135_ADC_MAX_VALUE;
    if (voltage_v <= 0.0f)
    {
        return 0.0f;
    }

    return MQ135_DEFAULT_LOAD_RES_KOHM * ((MQ135_VREF - voltage_v) / voltage_v);
}

float MQ135_CalcRawAQI(uint16_t adc_raw)
{
    return ((float)adc_raw * 500.0f) / MQ135_ADC_MAX_VALUE;
}

float MQ135_CalcCorrectedAQI(float raw_aqi, float temperature_c, float humidity_pct)
{
    float temp_factor;
    float humi_factor;
    float correction;

    temp_factor = 1.0f + 0.01f * (temperature_c - 20.0f);
    humi_factor = 1.0f + 0.005f * (humidity_pct - 65.0f);
    correction = temp_factor * humi_factor;

    if (correction <= 0.1f)
    {
        correction = 0.1f;
    }

    return raw_aqi / correction;
}

uint8_t MQ135_ReadData(float temperature_c, float humidity_pct, MQ135_Data_t *data)
{
    if (data == 0)
    {
        return 0U;
    }

    data->adc_raw = MQ135_ReadRawADC();
    data->voltage_v = ((float)data->adc_raw * MQ135_VREF) / MQ135_ADC_MAX_VALUE;
    data->sensor_resistance_kohm = MQ135_CalcSensorResistanceKOhm(data->adc_raw);
    data->raw_aqi = MQ135_CalcRawAQI(data->adc_raw);
    data->corrected_aqi = MQ135_CalcCorrectedAQI(data->raw_aqi, temperature_c, humidity_pct);

    return 1U;
}

void MQ135_SetBaselineAQI(float baseline_aqi)
{
    mq135_baseline_aqi = baseline_aqi;
}

float MQ135_GetBaselineAQI(void)
{
    return mq135_baseline_aqi;
}

uint8_t MQ135_IsAirQualityPoor(float corrected_aqi)
{
    return (corrected_aqi > (mq135_baseline_aqi + MQ135_ALARM_MARGIN_AQI)) ? 1U : 0U;
}

uint8_t MQ135_CalibrateBaseline(float temperature_c, float humidity_pct, float *new_baseline_aqi)
{
    MQ135_Data_t data;

    if (MQ135_ReadData(temperature_c, humidity_pct, &data) == 0U)
    {
        return 0U;
    }

    mq135_baseline_aqi = data.corrected_aqi;

    if (new_baseline_aqi != 0)
    {
        *new_baseline_aqi = mq135_baseline_aqi;
    }

    return 1U;
}

uint8_t MQ135_ProcessCalibrationPress(uint8_t key_pressed,
                                      uint32_t elapsed_ms,
                                      float temperature_c,
                                      float humidity_pct,
                                      float *new_baseline_aqi)
{
    if (key_pressed == 0U)
    {
        mq135_press_time_ms = 0U;
        mq135_calibration_latched = 0U;
        return 0U;
    }

    if (mq135_calibration_latched != 0U)
    {
        return 0U;
    }

    mq135_press_time_ms += elapsed_ms;

    if (mq135_press_time_ms >= MQ135_CALIBRATION_HOLD_MS)
    {
        mq135_calibration_latched = 1U;
        return MQ135_CalibrateBaseline(temperature_c, humidity_pct, new_baseline_aqi);
    }

    return 0U;
}
