#ifndef FREE_RTOS_TEST_H
#define FREE_RTOS_TEST_H

#include "FreeRTOS.h"
#include "task.h"
#include "bsp_led.h"
#include "queue.h"
#include "bsp_key.h"
#include "semphr.h"
#include "drv_BME280.h"
#include "drv_MQ135.h"
#include "drv_st7789.h"
#include "drv_Buzzer.h"
#include <string.h>

//显示参数
#define DISP_LABEL_X     8U      // 标签显示位置X坐标
#define DISP_VALUE_X     88U    // 数值显示位置X坐标
#define DISP_ROW_H       24U    // 行高
#define DISP_TEXT_SIZE   2U     // 字体大小，1表示5x7点阵，2表示10x14点阵

#define DISP_TEMP_Y      8U     // 温度显示位置Y坐标
#define DISP_HUMI_Y      32U    // 湿度显示位置Y坐标
#define DISP_PRESS_Y     56U    // 气压显示位置Y坐标
#define DISP_MQADC_Y     80U    // MQ135原始ADC值显示位置Y坐标
#define DISP_AQI_Y       104U   // AQI显示位置Y坐标
#define DISP_SAMPLE_Y    128U   // 采样时间显示位置Y坐标
#define DISP_BASE_Y     152U   // AQI基线显示位置Y坐标
#define DISP_SEQ_Y      176U   // 更新序列号显示位置Y坐标



#define DISP_VALUE_W     140U   // 数值显示区域宽度
#define DISP_VALUE_H     18U    // 数值显示区域高度，应该略小于行高大于字高

//传感器数据结构
typedef struct {
    float temperature_c;
    float humidity_pct;
    uint32_t pressure_pa;
    uint16_t mq135_adc;
    float mq135_raw_aqi;
    float mq135_corrected_aqi;
    uint8_t bme280_ok;
    uint8_t mq135_ok;
    uint32_t sample_tick;
} SensorData_t;


//系统模式
typedef enum {
    SYS_MODE_NORMAL = 0,       
    SYS_MODE_ALARM = 1,
    SYS_MODE_CALIBRATING = 2,
    SYS_MODE_FAULT = 3
} SystemMode_t;    //SYS_MODE_NORMAL正常，SYS_MODE_ALARM报警，SYS_MODE_CALIBRATING校准中，SYS_MODE_FAULT传感器故障


//Control的系统状态结构体
typedef struct {
    float temperature_c;
    float humidity_pct;
    uint32_t pressure_pa;
    uint16_t mq135_adc;
    float mq135_raw_aqi;
    float mq135_corrected_aqi;
    float aqi_baseline;
    uint8_t bme280_ok;
    uint8_t mq135_ok;
    uint8_t alarm_flag;
    uint8_t alarm_mute_flag;
    uint8_t sensor_fault_flag;
    uint8_t calibrating_flag;
    SystemMode_t sys_mode;
    uint16_t update_seq;
    uint32_t sample_tick;
} SystemState_t;

//按键事件
typedef enum {
    KEY_EVENT_NONE = 0,
    // KEY1
    KEY_EVENT_MQ135_CALIBRATE,      // KEY1 长按 3s：校准 MQ135 基准值
    // KEY2
    KEY_EVENT_DISPLAY_NEXT_PAGE,    // KEY2 短按：切换到下一个显示页面
    // KEY3
    KEY_EVENT_ALARM_MUTE_TOGGLE,    // KEY3 短按：报警静音/解除静音
} KeyEvent_t;

//UploadTask数据结构体
#pragma pack(push, 1)

typedef struct __attribute__((packed)) {
    uint8_t  head0;
    uint8_t  head1;
    uint8_t  version;
    uint8_t  packet_type;
    uint16_t packet_len;
    uint16_t seq;
    uint32_t tick_ms;
} UploadHeader_t;

typedef struct __attribute__((packed)) {
    int16_t  temp_x10;
    uint16_t humi_x10;
    uint32_t pressure_pa;
    uint16_t mq135_adc;
    uint16_t aqi_raw;
    uint16_t aqi_corrected;
    uint16_t aqi_baseline;
} UploadSensor_t;

typedef struct __attribute__((packed)) {
    uint8_t sys_mode;
    uint8_t alarm_flag;
    uint8_t alarm_mute_flag;
    uint8_t sensor_fault_flag;
    uint8_t calibrating_flag;
    uint8_t bme280_ok;
    uint8_t mq135_ok;
} UploadState_t;

typedef struct __attribute__((packed)) {
    uint8_t  task_id;
    uint8_t  priority;
    uint16_t stack_high_water;
} UploadTaskInfo_t;

typedef struct __attribute__((packed)) {
    uint8_t scheduler_state;
    uint8_t task_count;
    uint16_t heap_free;
    uint16_t heap_min_free;
    UploadTaskInfo_t tasks[6];
} UploadRuntime_t;

typedef struct __attribute__((packed)) {
    uint16_t checksum;
    uint8_t  tail0;
    uint8_t  tail1;
} UploadFooter_t;

typedef struct __attribute__((packed)) {
    UploadHeader_t  header;
    UploadSensor_t  sensor;
    UploadState_t   state;
    UploadRuntime_t runtime;
    UploadFooter_t  footer;
} UploadPacket_t;

#pragma pack(pop)


void FreeRTOS_Start(void);
void app_delay_ms(uint32_t ms);

#endif // FREE_RTOS_TEST_H
