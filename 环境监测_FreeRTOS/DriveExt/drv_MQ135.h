#ifndef DRV_MQ135_H
#define DRV_MQ135_H

#include "stm32f10x.h"

#define MQ135_ADC_MAX_VALUE              4095.0f
#define MQ135_VREF                       3.3f
#define MQ135_DEFAULT_BASELINE_AQI       150.0f
#define MQ135_ALARM_MARGIN_AQI           300.0f
#define MQ135_DEFAULT_LOAD_RES_KOHM      10.0f
#define MQ135_CALIBRATION_HOLD_MS        5000U

typedef struct
{
    uint16_t adc_raw;
    float voltage_v;
    float sensor_resistance_kohm;
    float raw_aqi;
    float corrected_aqi;
} MQ135_Data_t;

void MQ135_Init(void);                      // 初始化MQ135传感器
uint16_t MQ135_ReadRawADC(void);        // 读取原始ADC值
float MQ135_ReadVoltage(void);      // 读取传感器电压
float MQ135_CalcSensorResistanceKOhm(uint16_t adc_raw);         // 根据ADC值计算传感器电阻
float MQ135_CalcRawAQI(uint16_t adc_raw);                       // 根据原始ADC值计算原始空气质量指数
float MQ135_CalcCorrectedAQI(float raw_aqi, float temperature_c, float humidity_pct);   // 根据原始AQI、温度和湿度计算校正后的空气质量指数
uint8_t MQ135_ReadData(float temperature_c, float humidity_pct, MQ135_Data_t *data);    // 读取传感器数据并进行计算，返回1表示成功，0表示失败

void MQ135_SetBaselineAQI(float baseline_aqi);      // 设置基线空气质量指数 
float MQ135_GetBaselineAQI(void);       // 获取当前基线空气质量指数 
uint8_t MQ135_IsAirQualityPoor(float corrected_aqi);    // 判断空气质量是否差，返回1表示差，0表示好
uint8_t MQ135_CalibrateBaseline(float temperature_c, float humidity_pct, float *new_baseline_aqi);  // 进行基线校准，返回1表示校准成功，0表示校准失败
uint8_t MQ135_ProcessCalibrationPress(uint8_t key_pressed,
                                      uint32_t elapsed_ms,
                                      float temperature_c,
                                      float humidity_pct,
                                      float *new_baseline_aqi);    // 处理校准按键的状态，返回1表示正在校准中，0表示校准完成或未开始

#endif // DRV_MQ135_H
