#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// WiFi 配置（请根据实际情况填写）
// ============================================================================
#define WIFI_SSID       "iQOO Neo8 Pro"          // WiFi 名称
#define WIFI_PASSWORD   "j7dppp9nmdggqes"          // WiFi 密码

// ============================================================================
// MQTT 配置（请根据实际情况填写）
// ============================================================================
#define MQTT_BROKER     "broker.emqx.io"          // MQTT Broker 地址
#define MQTT_PORT       1883        // MQTT 端口，默认 1883
#define MQTT_USERNAME   ""          // MQTT 用户名（如不需要认证则留空）
#define MQTT_PASSWORD   ""          // MQTT 密码（如不需要认证则留空）

// ============================================================================
// 设备配置
// ============================================================================
#define DEVICE_ID       "living-room"   // 设备 ID，用于区分不同设备（可修改为其他房间名）

// MQTT 主题配置
#define TOPIC_PREFIX    "sensor/"       // 主题前缀
// 最终主题：
//   - 数据主题: sensor/living-room/data
//   - 日志主题: sensor/living-room/logs

// ============================================================================
// 串口配置
// ============================================================================
#define UART_RX_PIN     16              // ESP32 UART2 RX 引脚（连接 STM32 PA9）
#define UART_TX_PIN     17              // ESP32 UART2 TX 引脚（未使用，但需定义）
#define UART_BAUD       115200          // 波特率（与 STM32 保持一致）

// ============================================================================
// 调试配置
// ============================================================================
// 调试级别：
//   0 - DEBUG_OFF: 完全静默，仅通过 MQTT 日志主题输出
//   1 - DEBUG_SIMPLE: 简化输出，仅输出关键信息和错误
//   2 - DEBUG_VERBOSE: 详细调试，输出所有信息
#define DEBUG_LEVEL     2

#define DEBUG_OFF       0
#define DEBUG_SIMPLE    1
#define DEBUG_VERBOSE   2

// 调试宏定义
#if DEBUG_LEVEL >= DEBUG_SIMPLE
    #define DEBUG_PRINT(x)      Serial.print(x)
    #define DEBUG_PRINTLN(x)    Serial.println(x)
#else
    #define DEBUG_PRINT(x)
    #define DEBUG_PRINTLN(x)
#endif

#if DEBUG_LEVEL >= DEBUG_VERBOSE
    #define DEBUG_VERBOSE_PRINT(x)      Serial.print(x)
    #define DEBUG_VERBOSE_PRINTLN(x)    Serial.println(x)
#else
    #define DEBUG_VERBOSE_PRINT(x)
    #define DEBUG_VERBOSE_PRINTLN(x)
#endif

// ============================================================================
// MQTT 高级配置 - 状态主题
// ============================================================================
#define MQTT_STATUS_ENABLED         true    // 是否启用设备状态主题
#define MQTT_STATUS_FORMAT_JSON     true    // true=JSON格式, false=纯文本
#define MQTT_STATUS_RETAINED        true    // 状态消息是否保留
#define MQTT_WILL_QOS               0       // 遗嘱消息 QoS (0=至多一次)

// 心跳配置
#define MQTT_HEARTBEAT_ENABLED      true    // 是否启用心跳机制
#define MQTT_HEARTBEAT_INTERVAL     30000   // 心跳间隔（毫秒，默认 30 秒）

// NTP 时间同步配置（可选）
#define NTP_ENABLED                 true    // 是否启用 NTP 时间同步
#define NTP_SERVER                  "pool.ntp.org"  // NTP 服务器
#define NTP_TIMEZONE_OFFSET         8       // 时区偏移（小时，北京时间 = +8）

// ============================================================================
// 重连配置
// ============================================================================
#define WIFI_RECONNECT_INTERVAL     5000    // WiFi 重连间隔（毫秒）
#define MQTT_RECONNECT_INTERVAL     5000    // MQTT 重连间隔（毫秒）

// ============================================================================
// 内存配置
// ============================================================================
#define JSON_BUFFER_SIZE            1024    // JSON 文档缓冲区大小（增加到 1024，支持完整传感器+运行时数据）
#define MQTT_BUFFER_SIZE            1024    // MQTT 发布缓冲区大小（增加到 1024，支持完整 JSON）
#define MQTT_PUBLISH_INTERVAL_MS    1000    // MQTT 数据发布最小间隔（毫秒），配合 STM32 端 2 秒发送周期

#endif // CONFIG_H
