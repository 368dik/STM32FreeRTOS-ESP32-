#include <Arduino.h>
#include "config.h"
#include "uart_receiver.h"
#include "data_formatter.h"
#include "mqtt_client.h"

// ============================================================================
// 全局对象
// ============================================================================
UartReceiver uartReceiver;
MqttClient mqttClient;

// ============================================================================
// 缓冲区
// ============================================================================
char jsonBuffer[JSON_BUFFER_SIZE];
char logBuffer[256];

// ============================================================================
// 统计信息
// ============================================================================
unsigned long lastStatsReport = 0;
const unsigned long STATS_REPORT_INTERVAL = 60000;  // 每 60 秒报告一次统计信息

unsigned long lastHeartbeat = 0;  // 上次心跳时间
unsigned long lastDataPublish = 0;  // 上次 MQTT 数据发布时间

// ============================================================================
// setup() - 初始化
// ============================================================================
void setup() {
    // 初始化串口监视器（用于调试）
    Serial.begin(115200);
    delay(1000);

    DEBUG_PRINTLN("========================================");
    DEBUG_PRINTLN("ESP32 Environment Monitor Gateway");
    DEBUG_PRINTLN("========================================");
    DEBUG_PRINT("Device ID: ");
    DEBUG_PRINTLN(DEVICE_ID);
    DEBUG_PRINT("Firmware Version: 1.0.0");
    DEBUG_PRINTLN("");

    // 初始化 UART 接收器
    DEBUG_PRINTLN("[INIT] Initializing UART receiver...");
    uartReceiver.begin(UART_RX_PIN, UART_TX_PIN, UART_BAUD);

    // 初始化 MQTT 客户端
    DEBUG_PRINTLN("[INIT] Initializing MQTT client...");
    mqttClient.begin();

    // 初始化 NTP 时间同步（可选）
    #if NTP_ENABLED
    DEBUG_PRINTLN("[INIT] Configuring NTP time...");
    configTime(NTP_TIMEZONE_OFFSET * 3600, 0, NTP_SERVER);
    DEBUG_PRINT("[INIT] NTP server: ");
    DEBUG_PRINTLN(NTP_SERVER);
    #endif

    DEBUG_PRINTLN("[INIT] Initialization complete!");
    DEBUG_PRINTLN("========================================");
    DEBUG_PRINTLN("");
}

// ============================================================================
// loop() - 主循环
// ============================================================================
void loop() {
    // 处理 MQTT 连接（WiFi + MQTT 重连）
    mqttClient.process();

    // 心跳机制：定期更新状态时间戳
    #if MQTT_HEARTBEAT_ENABLED
    unsigned long now = millis();
    if (mqttClient.isConnected() && (now - lastHeartbeat >= MQTT_HEARTBEAT_INTERVAL)) {
        lastHeartbeat = now;
        mqttClient.publishStatus(true);  // 更新在线状态（刷新时间戳）
        DEBUG_VERBOSE_PRINTLN("[HEARTBEAT] Status updated");
    }
    #endif

    // 处理串口接收
    if (uartReceiver.process()) {
        // 接收到完整数据包
        const UploadPacket_t* packet = uartReceiver.getPacket();

        // 检查发布间隔：避免 MQTT 发布过于频繁
        bool shouldPublish = (now - lastDataPublish >= MQTT_PUBLISH_INTERVAL_MS);
        if (!shouldPublish) {
            #if DEBUG_LEVEL >= DEBUG_VERBOSE
            DEBUG_VERBOSE_PRINTLN("[THROTTLE] Skipping data publish (interval too short)");
            #endif
        }

        #if DEBUG_LEVEL >= DEBUG_VERBOSE
        // 调试输出：打印关键数据（不受限流影响，仍然打印）
        DEBUG_VERBOSE_PRINTLN("========================================");
        DEBUG_VERBOSE_PRINT("Packet received, seq=");
        DEBUG_VERBOSE_PRINTLN(packet->header.seq);
        DEBUG_VERBOSE_PRINT("  Temperature: ");
        DEBUG_VERBOSE_PRINT(packet->sensor.temp_x10 / 10.0f);
        DEBUG_VERBOSE_PRINTLN(" °C");
        DEBUG_VERBOSE_PRINT("  Humidity: ");
        DEBUG_VERBOSE_PRINT(packet->sensor.humi_x10 / 10.0f);
        DEBUG_VERBOSE_PRINTLN(" %");
        DEBUG_VERBOSE_PRINT("  Pressure: ");
        DEBUG_VERBOSE_PRINT(packet->sensor.pressure_pa);
        DEBUG_VERBOSE_PRINTLN(" Pa");
        DEBUG_VERBOSE_PRINT("  AQI: ");
        DEBUG_VERBOSE_PRINTLN(packet->sensor.aqi_corrected);
        DEBUG_VERBOSE_PRINT("  Mode: ");
        DEBUG_VERBOSE_PRINTLN(getModeString(packet->state.sys_mode));
        DEBUG_VERBOSE_PRINTLN("========================================");
        #endif

        // 生成简洁文本发布到 data 主题（仅当满足发布间隔时）
        if (shouldPublish) {
            lastDataPublish = now;
            size_t logLen = DataFormatter::toLogText(packet, logBuffer, sizeof(logBuffer));
            if (logLen > 0) {
                DEBUG_PRINTLN(logBuffer);  // 打印到串口

                // 发布到 data 主题（短文本）
                if (mqttClient.isConnected()) {
                    if (mqttClient.publishData(logBuffer)) {
                        DEBUG_VERBOSE_PRINTLN("[MQTT] Data published successfully");
                    } else {
                        DEBUG_PRINTLN("[MQTT] Data publish failed");
                    }
                } else {
                    DEBUG_PRINTLN("[MQTT] Not connected, skipping data publish");
                }
            }
        }

        // 生成完整 JSON 发布到 logs 主题（不受限流影响，每次收到都发布）
        size_t jsonLen = DataFormatter::toJson(packet, jsonBuffer, sizeof(jsonBuffer));
        if (jsonLen > 0) {
            // 发布到 logs 主题（完整 JSON）
            if (mqttClient.isConnected()) {
                if (mqttClient.publishLog(jsonBuffer)) {
                    DEBUG_VERBOSE_PRINTLN("[MQTT] Log published successfully");
                } else {
                    DEBUG_PRINTLN("[MQTT] Log publish failed");
                }
            } else {
                DEBUG_PRINTLN("[MQTT] Not connected, skipping log publish");
            }
        } else {
            DEBUG_PRINTLN("[ERROR] JSON generation failed");
        }
    }

    // 定期报告统计信息
    now = millis();  // 使用已有的 now 变量，不重复声明
    if (now - lastStatsReport >= STATS_REPORT_INTERVAL) {
        lastStatsReport = now;

        DEBUG_PRINTLN("========================================");
        DEBUG_PRINTLN("[STATS] Statistics Report");
        DEBUG_PRINT("  WiFi: ");
        DEBUG_PRINTLN(mqttClient.isWifiConnected() ? "Connected" : "Disconnected");
        DEBUG_PRINT("  MQTT: ");
        DEBUG_PRINTLN(mqttClient.isMqttConnected() ? "Connected" : "Disconnected");
        DEBUG_PRINT("  Packets received: ");
        DEBUG_PRINTLN(uartReceiver.getReceivedCount());
        DEBUG_PRINT("  Checksum errors: ");
        DEBUG_PRINTLN(uartReceiver.getChecksumErrorCount());
        DEBUG_PRINT("  Frame errors: ");
        DEBUG_PRINTLN(uartReceiver.getFrameErrorCount());
        DEBUG_PRINT("  Timeout errors: ");
        DEBUG_PRINTLN(uartReceiver.getTimeoutCount());
        DEBUG_PRINT("  Free heap: ");
        DEBUG_PRINT(ESP.getFreeHeap());
        DEBUG_PRINTLN(" bytes");
        DEBUG_PRINTLN("========================================");

        // 发布统计信息到日志主题
        if (mqttClient.isConnected()) {
            snprintf(logBuffer, sizeof(logBuffer),
                "[STATS] rx=%lu, chk_err=%lu, frm_err=%lu, timeout=%lu, heap=%u",
                uartReceiver.getReceivedCount(),
                uartReceiver.getChecksumErrorCount(),
                uartReceiver.getFrameErrorCount(),
                uartReceiver.getTimeoutCount(),
                ESP.getFreeHeap()
            );
            mqttClient.publishLog(logBuffer);
        }
    }

    // 短暂延时，避免 CPU 满载
    delay(10);
}
