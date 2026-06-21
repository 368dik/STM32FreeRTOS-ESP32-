#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H

#include <WiFi.h>
#include <PubSubClient.h>
#include "config.h"

// ============================================================================
// MQTT 客户端封装类
// ============================================================================
// 功能：WiFi 连接管理、MQTT 连接管理、消息发布

class MqttClient {
public:
    MqttClient();

    /**
     * @brief 初始化 WiFi 和 MQTT 客户端
     */
    void begin();

    /**
     * @brief 处理连接和重连（需在 loop() 中调用）
     */
    void process();

    /**
     * @brief 发布数据到 MQTT
     * @param topic 主题名称（相对于设备 ID）
     * @param payload 消息内容
     * @return true=发布成功, false=发布失败
     */
    bool publish(const char* topic, const char* payload);

    /**
     * @brief 发布 JSON 数据到数据主题
     * @param jsonData JSON 字符串
     * @return true=发布成功, false=发布失败
     */
    bool publishData(const char* jsonData);

    /**
     * @brief 发布日志到日志主题
     * @param logText 日志文本
     * @return true=发布成功, false=发布失败
     */
    bool publishLog(const char* logText);

    /**
     * @brief 发布设备状态（在线/离线）
     * @param online true=在线, false=离线
     * @return true=发布成功, false=发布失败
     */
    bool publishStatus(bool online);

    /**
     * @brief 检查是否已连接（移除 const 限定符）
     * @return true=WiFi 和 MQTT 都已连接
     */
    bool isConnected();

    /**
     * @brief 获取 WiFi 连接状态
     */
    bool isWifiConnected() const { return WiFi.status() == WL_CONNECTED; }

    /**
     * @brief 获取 MQTT 连接状态（移除 const 限定符，因为 PubSubClient::connected() 不是 const）
     */
    bool isMqttConnected() { return mqttClient.connected(); }

private:
    WiFiClient wifiClient;
    PubSubClient mqttClient;

    unsigned long lastWifiRetry;
    unsigned long lastMqttRetry;
    unsigned long mqttConnectStartTime;  // MQTT 连接开始时间
    bool mqttConnecting;                 // 是否正在连接 MQTT
    uint8_t mqttConnectAttempts;         // MQTT 连接尝试次数

    char dataTopic[64];     // sensor/{deviceId}/data
    char logTopic[64];      // sensor/{deviceId}/logs
    char statusTopic[64];   // sensor/{deviceId}/status

    /**
     * @brief 连接 WiFi
     */
    void connectWifi();

    /**
     * @brief 连接 MQTT
     */
    void connectMqtt();

    /**
     * @brief 构建完整主题名称
     */
    void buildTopics();

    /**
     * @brief 生成状态消息（JSON 或纯文本）
     * @param online true=在线, false=离线
     * @param output 输出缓冲区
     * @param maxSize 缓冲区大小
     * @return 实际生成的字符串长度
     */
    size_t generateStatusMessage(bool online, char* output, size_t maxSize);
};

#endif // MQTT_CLIENT_H
