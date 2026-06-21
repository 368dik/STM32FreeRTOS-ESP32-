#include "mqtt_client.h"
#include <ArduinoJson.h>
#include <time.h>

// ============================================================================
// 构造函数
// ============================================================================
MqttClient::MqttClient()
    : mqttClient(wifiClient)
    , lastWifiRetry(0)
    , lastMqttRetry(0)
    , mqttConnectStartTime(0)
    , mqttConnecting(false)
    , mqttConnectAttempts(0)
{
}

// ============================================================================
// 初始化
// ============================================================================
void MqttClient::begin() {
    // 构建主题名称
    buildTopics();

    // 强制检查 MQTT 配置
    if (strlen(MQTT_BROKER) == 0) {
        DEBUG_PRINTLN("========================================");
        DEBUG_PRINTLN("[ERROR] MQTT_BROKER not configured!");
        DEBUG_PRINTLN("Please edit include/config.h:");
        DEBUG_PRINTLN("  #define MQTT_BROKER \"broker.emqx.io\"");
        DEBUG_PRINTLN("Or your private broker IP address");
        DEBUG_PRINTLN("========================================");
        // 不 return，让程序继续运行（串口接收仍可用）
    }

    // 配置 MQTT 客户端
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);

    // 设置 MQTT 缓冲区大小（解决大 JSON 发布失败问题）
    mqttClient.setBufferSize(MQTT_BUFFER_SIZE);

    DEBUG_PRINTLN("[MQTT] Client initialized");
    DEBUG_VERBOSE_PRINT("[MQTT] Broker: ");
    DEBUG_VERBOSE_PRINTLN(MQTT_BROKER);
    DEBUG_VERBOSE_PRINT("[MQTT] Buffer size: ");
    DEBUG_VERBOSE_PRINTLN(MQTT_BUFFER_SIZE);
    DEBUG_VERBOSE_PRINT("[MQTT] Data Topic: ");
    DEBUG_VERBOSE_PRINTLN(dataTopic);
    DEBUG_VERBOSE_PRINT("[MQTT] Log Topic: ");
    DEBUG_VERBOSE_PRINTLN(logTopic);
    DEBUG_VERBOSE_PRINT("[MQTT] Status Topic: ");
    DEBUG_VERBOSE_PRINTLN(statusTopic);
}

// ============================================================================
// 构建主题名称
// ============================================================================
void MqttClient::buildTopics() {
    snprintf(dataTopic, sizeof(dataTopic), "%s%s/data", TOPIC_PREFIX, DEVICE_ID);
    snprintf(logTopic, sizeof(logTopic), "%s%s/logs", TOPIC_PREFIX, DEVICE_ID);
    snprintf(statusTopic, sizeof(statusTopic), "%s%s/status", TOPIC_PREFIX, DEVICE_ID);
}

// ============================================================================
// 连接 WiFi（非阻塞）
// ============================================================================
void MqttClient::connectWifi() {
    // 检查 WiFi 配置是否为空
    if (strlen(WIFI_SSID) == 0) {
        DEBUG_PRINTLN("[WiFi] ERROR: SSID not configured in config.h");
        return;
    }

    DEBUG_PRINT("[WiFi] Connecting to ");
    DEBUG_PRINTLN(WIFI_SSID);

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    // 非阻塞方式：不等待连接完成，让 process() 定期检查
    DEBUG_PRINTLN("[WiFi] Connection initiated (non-blocking)");
}

// ============================================================================
// 连接 MQTT（非阻塞版本 - 启动连接）
// ============================================================================
void MqttClient::connectMqtt() {
    // 检查 MQTT 配置是否为空
    if (strlen(MQTT_BROKER) == 0) {
        return;  // 静默失败，已在 begin() 中警告过
    }

    // 如果正在连接中，检查超时
    if (mqttConnecting) {
        unsigned long now = millis();
        if (now - mqttConnectStartTime > 10000) {  // 10 秒超时
            DEBUG_PRINTLN("[MQTT] Connection timeout, will retry");
            mqttConnecting = false;
            mqttConnectAttempts++;
        }
        return;  // 正在连接中，不重复尝试
    }

    // 连续失败多次，延长重连间隔
    if (mqttConnectAttempts >= 3) {
        unsigned long now = millis();
        if (now - lastMqttRetry < 30000) {  // 30 秒冷却
            return;
        }
        DEBUG_PRINTLN("[MQTT] Resetting attempt counter after cooldown");
        mqttConnectAttempts = 0;
    }

    DEBUG_PRINT("[MQTT] Connecting to broker: ");
    DEBUG_PRINTLN(MQTT_BROKER);

    // 生成客户端 ID（使用设备 ID + MAC 地址）
    String clientId = String(DEVICE_ID) + "_" + WiFi.macAddress();
    clientId.replace(":", "");  // 移除冒号

    // 准备遗嘱消息（离线状态）
    char willMessage[256];
    generateStatusMessage(false, willMessage, sizeof(willMessage));

    // 标记开始连接
    mqttConnecting = true;
    mqttConnectStartTime = millis();

    // 尝试连接（带遗嘱消息）
    // 注意：connect() 仍可能短暂阻塞，但通过超时保护避免长时间卡死
    bool connected;
    if (strlen(MQTT_USERNAME) > 0) {
        // 需要认证 + 遗嘱消息
        connected = mqttClient.connect(
            clientId.c_str(),
            MQTT_USERNAME,
            MQTT_PASSWORD,
            statusTopic,            // 遗嘱主题
            MQTT_WILL_QOS,          // 遗嘱 QoS
            MQTT_STATUS_RETAINED,   // 遗嘱保留标志
            willMessage             // 遗嘱消息内容
        );
    } else {
        // 不需要认证 + 遗嘱消息
        connected = mqttClient.connect(
            clientId.c_str(),
            statusTopic,            // 遗嘱主题
            MQTT_WILL_QOS,          // 遗嘱 QoS
            MQTT_STATUS_RETAINED,   // 遗嘱保留标志
            willMessage             // 遗嘱消息内容
        );
    }

    mqttConnecting = false;  // 连接尝试结束

    if (connected) {
        DEBUG_PRINTLN("[MQTT] Connected!");
        DEBUG_VERBOSE_PRINT("[MQTT] Client ID: ");
        DEBUG_VERBOSE_PRINTLN(clientId);

        mqttConnectAttempts = 0;  // 重置失败计数

        // 发布在线状态（保留消息）
        publishStatus(true);

        // 发布上线日志
        char msg[100];
        snprintf(msg, sizeof(msg), "[INFO] Device %s online", DEVICE_ID);
        publishLog(msg);
    } else {
        mqttConnectAttempts++;
        DEBUG_PRINT("[MQTT] Connection failed, rc=");
        DEBUG_PRINT(mqttClient.state());
        DEBUG_PRINT(", attempts=");
        DEBUG_PRINTLN(mqttConnectAttempts);
    }
}

// ============================================================================
// 处理连接
// ============================================================================
void MqttClient::process() {
    // WiFi 连接状态检查（非阻塞）
    if (WiFi.status() != WL_CONNECTED) {
        unsigned long now = millis();
        if (now - lastWifiRetry >= WIFI_RECONNECT_INTERVAL) {
            lastWifiRetry = now;
            connectWifi();
        }
        return;  // WiFi 未连接，不处理 MQTT
    } else {
        // WiFi 刚连接成功，输出 IP
        static bool wifiReported = false;
        if (!wifiReported) {
            DEBUG_PRINT("[WiFi] Connected! IP: ");
            DEBUG_PRINTLN(WiFi.localIP());
            wifiReported = true;
        }
    }

    // MQTT 断线重连（非阻塞）
    if (!mqttClient.connected()) {
        unsigned long now = millis();
        if (now - lastMqttRetry >= MQTT_RECONNECT_INTERVAL) {
            lastMqttRetry = now;
            connectMqtt();
        }
        return;
    }

    // 保持 MQTT 连接
    mqttClient.loop();
}

// ============================================================================
// 发布消息
// ============================================================================
bool MqttClient::publish(const char* topic, const char* payload) {
    if (!mqttClient.connected()) {
        DEBUG_VERBOSE_PRINTLN("[MQTT] Not connected, cannot publish");
        return false;
    }

    bool success = mqttClient.publish(topic, payload);
    if (!success) {
        DEBUG_PRINT("[MQTT] Publish failed to topic: ");
        DEBUG_PRINTLN(topic);
    }

    return success;
}

// ============================================================================
// 发布数据（目前接收短文本，失败率很低，简化错误处理）
// ============================================================================
bool MqttClient::publishData(const char* text) {
    DEBUG_VERBOSE_PRINT("[MQTT] Publishing data: ");
    DEBUG_VERBOSE_PRINTLN(text);
    bool success = publish(dataTopic, text);
    if (!success) {
        DEBUG_PRINT("[MQTT] Data publish failed to topic: ");
        DEBUG_PRINTLN(dataTopic);
    }
    return success;
}

// ============================================================================
// 发布日志（目前接收完整 JSON，可能因包过大失败，主动上报错误）
// ============================================================================
bool MqttClient::publishLog(const char* logText) {
    DEBUG_VERBOSE_PRINT("[MQTT] Publishing log: ");
    DEBUG_VERBOSE_PRINTLN(logText);
    bool success = publish(logTopic, logText);
    if (!success) {
        DEBUG_PRINT("[MQTT] Log publish failed to topic: ");
        DEBUG_PRINTLN(logTopic);
        // 注意：这里不能用 publishLog 自调用上报（会死循环）
        // 使用 Serial 直接输出错误（DEBUG 级别足够时可见）
        DEBUG_PRINT("[MQTT] Reason: mqtt_state=");
        DEBUG_PRINTLN(mqttClient.state());
    }
    return success;
}

// ============================================================================
// 检查连接状态（移除 const 限定符）
// ============================================================================
bool MqttClient::isConnected() {
    return (WiFi.status() == WL_CONNECTED) && mqttClient.connected();
}

// ============================================================================
// 生成状态消息
// ============================================================================
size_t MqttClient::generateStatusMessage(bool online, char* output, size_t maxSize) {
#if MQTT_STATUS_FORMAT_JSON
    // JSON 格式
    StaticJsonDocument<256> doc;

    doc["deviceId"] = DEVICE_ID;
    doc["status"] = online ? "online" : "offline";

    // 时间戳：优先使用 NTP 时间，否则使用运行时间
    #if NTP_ENABLED
    time_t now = time(NULL);
    if (now > 1000000000) {  // 检查是否已同步 NTP（Unix 时间戳应该很大）
        doc["timestamp"] = now;
    } else {
        doc["timestamp"] = millis() / 1000;  // 使用运行时间
    }
    #else
    doc["timestamp"] = millis() / 1000;  // 使用运行时间
    #endif

    // 在线时添加详细信息
    if (online) {
        doc["ip"] = WiFi.localIP().toString();
        doc["uptime"] = millis() / 1000;
        doc["firmwareVersion"] = "1.1.0";
    }

    size_t len = serializeJson(doc, output, maxSize);
    return len;
#else
    // 纯文本格式
    const char* status = online ? "online" : "offline";
    strncpy(output, status, maxSize - 1);
    output[maxSize - 1] = '\0';
    return strlen(output);
#endif
}

// ============================================================================
// 发布设备状态
// ============================================================================
bool MqttClient::publishStatus(bool online) {
    if (!MQTT_STATUS_ENABLED) {
        return false;
    }

    char statusMessage[256];
    generateStatusMessage(online, statusMessage, sizeof(statusMessage));

    DEBUG_VERBOSE_PRINT("[MQTT] Publishing status: ");
    DEBUG_VERBOSE_PRINTLN(statusMessage);

    // 发布状态消息（保留消息）
    bool success = mqttClient.publish(statusTopic, statusMessage, MQTT_STATUS_RETAINED);

    if (!success) {
        DEBUG_PRINT("[MQTT] Status publish failed to topic: ");
        DEBUG_PRINTLN(statusTopic);
    }

    return success;
}
