#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

// ============================================================================
// STM32 上传协议定义
// ============================================================================
// 此文件定义了与 STM32 端完全一致的数据包结构
// 源自：STM32 项目 FreeRTOS_test.h
// 数据包总大小：69 字节

// 使用紧密打包，确保结构体与 STM32 端字节对齐一致
#pragma pack(push, 1)

// ----------------------------------------------------------------------------
// 数据包头部（12 字节）
// ----------------------------------------------------------------------------
typedef struct __attribute__((packed)) {
    uint8_t  head0;         // 帧头字节 0：固定 0xAA
    uint8_t  head1;         // 帧头字节 1：固定 0x55
    uint8_t  version;       // 协议版本：固定 1
    uint8_t  packet_type;   // 数据包类型：0x01 表示系统状态数据
    uint16_t packet_len;    // 数据包长度：固定 69
    uint16_t seq;           // 数据包序列号（递增）
    uint32_t tick_ms;       // STM32 时间戳（毫秒，FreeRTOS tick）
} UploadHeader_t;

// ----------------------------------------------------------------------------
// 传感器数据（16 字节）
// ----------------------------------------------------------------------------
typedef struct __attribute__((packed)) {
    int16_t  temp_x10;          // 温度 × 10（单位：0.1°C）
    uint16_t humi_x10;          // 湿度 × 10（单位：0.1%）
    uint32_t pressure_pa;       // 气压（单位：Pa）
    uint16_t mq135_adc;         // MQ135 原始 ADC 值
    uint16_t aqi_raw;           // AQI 原始值
    uint16_t aqi_corrected;     // AQI 校正值（温湿度补偿后）
    uint16_t aqi_baseline;      // AQI 基准值（校准基线）
} UploadSensor_t;

// ----------------------------------------------------------------------------
// 系统状态（7 字节）
// ----------------------------------------------------------------------------
typedef struct __attribute__((packed)) {
    uint8_t sys_mode;           // 系统模式：0=正常, 1=报警, 2=校准中, 3=故障
    uint8_t alarm_flag;         // 报警标志：0=无报警, 1=有报警
    uint8_t alarm_mute_flag;    // 报警静音标志：0=未静音, 1=已静音
    uint8_t sensor_fault_flag;  // 传感器故障标志：0=正常, 1=故障
    uint8_t calibrating_flag;   // 校准标志：0=未校准, 1=正在校准
    uint8_t bme280_ok;          // BME280 状态：0=故障, 1=正常
    uint8_t mq135_ok;           // MQ135 状态：0=故障, 1=正常
} UploadState_t;

// ----------------------------------------------------------------------------
// 任务信息（4 字节）
// ----------------------------------------------------------------------------
typedef struct __attribute__((packed)) {
    uint8_t  task_id;           // 任务 ID（1-6）
    uint8_t  priority;          // 任务优先级
    uint16_t stack_high_water;  // 任务栈剩余空间（字）
} UploadTaskInfo_t;

// ----------------------------------------------------------------------------
// FreeRTOS 运行时信息（30 字节）
// ----------------------------------------------------------------------------
typedef struct __attribute__((packed)) {
    uint8_t scheduler_state;    // 调度器状态
    uint8_t task_count;         // 任务总数
    uint16_t heap_free;         // 堆剩余空间（字节）
    uint16_t heap_min_free;     // 堆历史最小剩余空间（字节）
    UploadTaskInfo_t tasks[6];  // 6 个任务的信息（每个 4 字节）
} UploadRuntime_t;

// ----------------------------------------------------------------------------
// 数据包尾部（4 字节）
// ----------------------------------------------------------------------------
typedef struct __attribute__((packed)) {
    uint16_t checksum;      // 校验和（offset 2-71 字节累加）
    uint8_t  tail0;         // 帧尾字节 0：固定 0x0D
    uint8_t  tail1;         // 帧尾字节 1：固定 0x0A
} UploadFooter_t;

// ----------------------------------------------------------------------------
// 完整数据包（69 字节）
// ----------------------------------------------------------------------------
typedef struct __attribute__((packed)) {
    UploadHeader_t  header;     // 12 字节
    UploadSensor_t  sensor;     // 16 字节
    UploadState_t   state;      // 7 字节
    UploadRuntime_t runtime;    // 30 字节
    UploadFooter_t  footer;     // 4 字节
} UploadPacket_t;               // 总计：69 字节

#pragma pack(pop)

// ============================================================================
// 编译时校验：确保结构体大小正确
// ============================================================================
static_assert(sizeof(UploadPacket_t) == 69, "UploadPacket_t size must be 69 bytes");
static_assert(sizeof(UploadHeader_t) == 12, "UploadHeader_t size must be 12 bytes");
static_assert(sizeof(UploadSensor_t) == 16, "UploadSensor_t size must be 16 bytes");
static_assert(sizeof(UploadState_t) == 7, "UploadState_t size must be 7 bytes");
static_assert(sizeof(UploadRuntime_t) == 30, "UploadRuntime_t size must be 30 bytes");
static_assert(sizeof(UploadFooter_t) == 4, "UploadFooter_t size must be 4 bytes");

// ============================================================================
// 协议常量定义
// ============================================================================
#define PACKET_HEAD0        0xAA
#define PACKET_HEAD1        0x55
#define PACKET_VERSION      1
#define PACKET_TYPE         0x01
#define PACKET_TAIL0        0x0D
#define PACKET_TAIL1        0x0A
#define PACKET_SIZE         69

// 校验和计算范围
#define CHECKSUM_START      2       // 从 header.version 开始
#define CHECKSUM_END        65      // 到 footer.checksum 之前（69 - 4 = 65）

// ============================================================================
// 系统模式枚举（与 STM32 保持一致）
// ============================================================================
typedef enum {
    SYS_MODE_NORMAL = 0,        // 正常模式
    SYS_MODE_ALARM = 1,         // 报警模式
    SYS_MODE_CALIBRATING = 2,   // 校准模式
    SYS_MODE_FAULT = 3          // 故障模式
} SystemMode_t;

// ============================================================================
// 任务 ID 定义（与 STM32 保持一致）
// ============================================================================
typedef enum {
    TASK_ID_DISPLAY = 1,
    TASK_ID_SENSOR = 2,
    TASK_ID_KEY = 3,
    TASK_ID_CONTROL = 4,
    TASK_ID_ALARM = 5,
    TASK_ID_UPLOAD = 6
} TaskId_t;

// ============================================================================
// 工具函数声明
// ============================================================================

/**
 * @brief 计算数据包校验和
 * @param packet 数据包指针
 * @return 校验和值（16位）
 */
uint16_t calculateChecksum(const UploadPacket_t* packet);

/**
 * @brief 验证数据包校验和
 * @param packet 数据包指针
 * @return true=校验成功, false=校验失败
 */
bool verifyChecksum(const UploadPacket_t* packet);

/**
 * @brief 验证数据包完整性（包括帧头、帧尾、版本、校验和等）
 * @param packet 数据包指针
 * @return true=验证通过, false=验证失败
 */
bool verifyPacket(const UploadPacket_t* packet);

/**
 * @brief 将系统模式枚举转换为字符串
 * @param mode 系统模式
 * @return 模式字符串
 */
const char* getModeString(uint8_t mode);

/**
 * @brief 将任务 ID 转换为任务名缩写字符串（仅用于显示层，不影响协议）
 * @param task_id 任务 ID（1-6，见 TaskId_t）
 * @return 任务名缩写（未知 ID 返回 "UNK"）
 */
const char* getTaskNameString(uint8_t task_id);

#endif // PROTOCOL_H
