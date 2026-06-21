#include "data_formatter.h"

// ============================================================================
// 转换为 JSON
// ============================================================================
size_t DataFormatter::toJson(const UploadPacket_t* packet, char* output, size_t maxSize) {
    // 创建 JSON 文档
    StaticJsonDocument<JSON_BUFFER_SIZE> doc;

    // 设备 ID
    doc["deviceId"] = DEVICE_ID;

    // 时间戳
    doc["timestamp"] = packet->header.tick_ms;
    doc["seq"] = packet->header.seq;

    // 传感器数据
    JsonObject sensor = doc.createNestedObject("sensor");
    addSensorData(sensor, &packet->sensor);

    // 系统状态
    JsonObject state = doc.createNestedObject("state");
    addStateData(state, &packet->state);

    // 运行时信息
    JsonObject runtime = doc.createNestedObject("runtime");
    addRuntimeData(runtime, &packet->runtime);

    // 检查 JSON 文档是否溢出
    if (doc.overflowed()) {
        DEBUG_PRINTLN("[JSON] ERROR: Document overflowed, increase JSON_BUFFER_SIZE");
        return 0;
    }

    // 预测序列化大小
    size_t predictedSize = measureJson(doc);
    if (predictedSize >= maxSize) {  // 改为 >=，需要留出 \0 空间
        DEBUG_PRINT("[JSON] ERROR: Output buffer too small, need ");
        DEBUG_PRINT(predictedSize + 1);  // +1 表示 \0
        DEBUG_PRINT(" bytes, have ");
        DEBUG_PRINTLN(maxSize);
        return 0;
    }

    // 序列化为字符串
    size_t len = serializeJson(doc, output, maxSize);

    // 检查是否被截断
    if (len == maxSize - 1) {
        DEBUG_PRINTLN("[JSON] WARNING: Output may be truncated");
    }

    return len;
}

// ============================================================================
// 添加传感器数据到 JSON
// ============================================================================
void DataFormatter::addSensorData(JsonObject& sensor, const UploadSensor_t* data) {
    // 温度（× 0.1）
    sensor["temperature"] = data->temp_x10 / 10.0f;

    // 湿度（× 0.1）
    sensor["humidity"] = data->humi_x10 / 10.0f;

    // 气压（Pa）
    sensor["pressure"] = data->pressure_pa;

    // MQ135 原始 ADC
    sensor["mq135_adc"] = data->mq135_adc;

    // AQI 数据
    sensor["aqi_raw"] = data->aqi_raw;
    sensor["aqi_corrected"] = data->aqi_corrected;
    sensor["aqi_baseline"] = data->aqi_baseline;
}

// ============================================================================
// 添加系统状态到 JSON
// ============================================================================
void DataFormatter::addStateData(JsonObject& state, const UploadState_t* data) {
    // 系统模式（转换为字符串）
    state["mode"] = getModeString(data->sys_mode);

    // 报警标志
    state["alarm"] = (data->alarm_flag != 0);
    state["alarm_mute"] = (data->alarm_mute_flag != 0);

    // 故障标志
    state["sensor_fault"] = (data->sensor_fault_flag != 0);
    state["calibrating"] = (data->calibrating_flag != 0);

    // 传感器状态
    state["bme280_ok"] = (data->bme280_ok != 0);
    state["mq135_ok"] = (data->mq135_ok != 0);
}

// ============================================================================
// 添加运行时信息到 JSON
// ============================================================================
void DataFormatter::addRuntimeData(JsonObject& runtime, const UploadRuntime_t* data) {
    // FreeRTOS 调度器状态
    runtime["scheduler_state"] = data->scheduler_state;

    // 任务总数
    runtime["task_count"] = data->task_count;

    // 堆内存信息
    runtime["heap_free"] = data->heap_free;
    runtime["heap_min_free"] = data->heap_min_free;

    // 任务信息数组（可选，如需要可以添加）
    JsonArray tasks = runtime.createNestedArray("tasks");
    for (int i = 0; i < 6; i++) {
        JsonObject task = tasks.createNestedObject();
        task["id"] = data->tasks[i].task_id;
        task["name"] = getTaskNameString(data->tasks[i].task_id);
        task["priority"] = data->tasks[i].priority;
        task["stack_hw"] = data->tasks[i].stack_high_water;
    }
}

// ============================================================================
// 转换为日志文本
// ============================================================================
size_t DataFormatter::toLogText(const UploadPacket_t* packet, char* output, size_t maxSize) {
    // 生成简洁的日志文本
    // 格式：[INFO] seq=123, T=25.3°C, H=60.5%, AQI=140, mode=NORMAL

    float temp = packet->sensor.temp_x10 / 10.0f;
    float humi = packet->sensor.humi_x10 / 10.0f;
    const char* mode = getModeString(packet->state.sys_mode);

    int len = snprintf(output, maxSize,
        "[INFO] seq=%u, T=%.1f°C, H=%.1f%%, P=%u Pa, AQI=%u, mode=%s",
        packet->header.seq,
        temp,
        humi,
        packet->sensor.pressure_pa,
        packet->sensor.aqi_corrected,
        mode
    );

    // 检查是否已满或出错
    if (len < 0 || len >= (int)maxSize) {
        output[maxSize - 1] = '\0';  // 确保字符串结尾
        return maxSize - 1;
    }

    // 添加警告信息（带边界检查）
    int remaining = maxSize - len;

    if (packet->state.alarm_flag && remaining > 10) {
        int added = snprintf(output + len, remaining, ", ALARM");
        if (added > 0 && added < remaining) {
            len += added;
            remaining -= added;
        }
    }

    if (packet->state.sensor_fault_flag && remaining > 10) {
        int added = snprintf(output + len, remaining, ", FAULT");
        if (added > 0 && added < remaining) {
            len += added;
            remaining -= added;
        }
    }

    if (packet->state.calibrating_flag && remaining > 15) {
        int added = snprintf(output + len, remaining, ", CALIBRATING");
        if (added > 0 && added < remaining) {
            len += added;
        }
    }

    return len;
}
