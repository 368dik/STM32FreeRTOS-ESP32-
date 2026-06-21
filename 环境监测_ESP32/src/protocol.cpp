#include "protocol.h"

// ============================================================================
// 校验和计算函数
// ============================================================================
uint16_t calculateChecksum(const UploadPacket_t* packet) {
    const uint8_t* bytes = (const uint8_t*)packet;
    uint32_t sum = 0;

    // 累加 offset 2-71 的所有字节
    // offset 2 = header.version
    // offset 71 = footer.checksum 之前的最后一个字节
    for (uint16_t i = CHECKSUM_START; i < CHECKSUM_END; i++) {
        sum += bytes[i];
    }

    return (uint16_t)(sum & 0xFFFF);
}

// ============================================================================
// 校验和验证函数
// ============================================================================
bool verifyChecksum(const UploadPacket_t* packet) {
    uint16_t calculated = calculateChecksum(packet);
    return (calculated == packet->footer.checksum);
}

// ============================================================================
// 数据包完整性验证函数
// ============================================================================
bool verifyPacket(const UploadPacket_t* packet) {
    // 1. 验证帧头
    if (packet->header.head0 != PACKET_HEAD0 || packet->header.head1 != PACKET_HEAD1) {
        return false;
    }

    // 2. 验证版本
    if (packet->header.version != PACKET_VERSION) {
        return false;
    }

    // 3. 验证数据包类型
    if (packet->header.packet_type != PACKET_TYPE) {
        return false;
    }

    // 4. 验证数据包长度
    if (packet->header.packet_len != PACKET_SIZE) {
        return false;
    }

    // 5. 验证帧尾
    if (packet->footer.tail0 != PACKET_TAIL0 || packet->footer.tail1 != PACKET_TAIL1) {
        return false;
    }

    // 6. 验证校验和
    if (!verifyChecksum(packet)) {
        return false;
    }

    return true;
}

// ============================================================================
// 系统模式转字符串
// ============================================================================
const char* getModeString(uint8_t mode) {
    switch (mode) {
        case SYS_MODE_NORMAL:
            return "NORMAL";
        case SYS_MODE_ALARM:
            return "ALARM";
        case SYS_MODE_CALIBRATING:
            return "CALIBRATING";
        case SYS_MODE_FAULT:
            return "FAULT";
        default:
            return "UNKNOWN";
    }
}

// ============================================================================
// 任务 ID 转任务名缩写字符串（仅用于显示层，不影响协议）
// ============================================================================
const char* getTaskNameString(uint8_t task_id) {
    switch (task_id) {
        case TASK_ID_DISPLAY:
            return "Dis";
        case TASK_ID_SENSOR:
            return "Sen";
        case TASK_ID_KEY:
            return "Key";
        case TASK_ID_CONTROL:
            return "Ctrl";
        case TASK_ID_ALARM:
            return "Alarm";
        case TASK_ID_UPLOAD:
            return "Upload";
        default:
            return "UNK";
    }
}
