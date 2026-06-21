#ifndef DATA_FORMATTER_H
#define DATA_FORMATTER_H

#include <ArduinoJson.h>
#include "protocol.h"
#include "config.h"

// ============================================================================
// 数据格式化类
// ============================================================================
// 功能：将二进制数据包转换为 JSON 格式和日志文本

class DataFormatter {
public:
    /**
     * @brief 将数据包转换为 JSON 字符串
     * @param packet 数据包指针
     * @param output 输出缓冲区
     * @param maxSize 缓冲区最大大小
     * @return 实际生成的 JSON 字符串长度
     */
    static size_t toJson(const UploadPacket_t* packet, char* output, size_t maxSize);

    /**
     * @brief 生成简洁的日志文本
     * @param packet 数据包指针
     * @param output 输出缓冲区
     * @param maxSize 缓冲区最大大小
     * @return 实际生成的日志字符串长度
     */
    static size_t toLogText(const UploadPacket_t* packet, char* output, size_t maxSize);

private:
    /**
     * @brief 将传感器数据添加到 JSON 对象
     */
    static void addSensorData(JsonObject& sensor, const UploadSensor_t* data);

    /**
     * @brief 将系统状态添加到 JSON 对象
     */
    static void addStateData(JsonObject& state, const UploadState_t* data);

    /**
     * @brief 将运行时信息添加到 JSON 对象
     */
    static void addRuntimeData(JsonObject& runtime, const UploadRuntime_t* data);
};

#endif // DATA_FORMATTER_H
