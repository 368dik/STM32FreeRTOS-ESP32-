#include "uart_receiver.h"
#include "config.h"

// ESP32 Arduino Core 已经全局定义了 Serial2，无需重复定义

// ============================================================================
// 构造函数
// ============================================================================
UartReceiver::UartReceiver()
    : state(STATE_IDLE)
    , byteIndex(0)
    , lastByteTime(0)
    , receivedCount(0)
    , checksumErrorCount(0)
    , frameErrorCount(0)
    , timeoutCount(0)
{
    packetBuffer = (uint8_t*)&packet;
}

// ============================================================================
// 初始化串口
// ============================================================================
void UartReceiver::begin(uint8_t rxPin, uint8_t txPin, uint32_t baud) {
    Serial2.begin(baud, SERIAL_8N1, rxPin, txPin);
    DEBUG_PRINTLN("[UART] Initialized UART2");
    DEBUG_VERBOSE_PRINT("[UART] RX Pin: ");
    DEBUG_VERBOSE_PRINTLN(rxPin);
    DEBUG_VERBOSE_PRINT("[UART] Baud: ");
    DEBUG_VERBOSE_PRINTLN(baud);
}

// ============================================================================
// 重置状态机
// ============================================================================
void UartReceiver::reset() {
    state = STATE_IDLE;
    byteIndex = 0;
    lastByteTime = 0;
}

// ============================================================================
// 处理接收字节
// ============================================================================
void UartReceiver::processByte(uint8_t byte) {
    lastByteTime = millis();  // 更新最后接收时间

    switch (state) {
        case STATE_IDLE:
            // 等待第一个帧头字节 0xAA
            if (byte == PACKET_HEAD0) {
                packetBuffer[0] = byte;
                byteIndex = 1;
                state = STATE_HEAD1;
                DEBUG_VERBOSE_PRINTLN("[UART] Frame head0 detected");
            }
            // 增强的重同步：如果在 IDLE 状态收到 0x55，尝试将其作为 head1
            else if (byte == PACKET_HEAD1) {
                // 可能是错过了 0xAA，尝试重新寻找
                DEBUG_VERBOSE_PRINTLN("[UART] Potential missed head0, searching...");
            }
            break;

        case STATE_HEAD1:
            // 等待第二个帧头字节 0x55
            if (byte == PACKET_HEAD1) {
                packetBuffer[1] = byte;
                byteIndex = 2;
                state = STATE_RECEIVING;
                DEBUG_VERBOSE_PRINTLN("[UART] Frame head1 detected, receiving...");
            } else if (byte == PACKET_HEAD0) {
                // 收到新的 0xAA，重新开始（增强的重同步）
                packetBuffer[0] = byte;
                byteIndex = 1;
                state = STATE_HEAD1;
                DEBUG_VERBOSE_PRINTLN("[UART] New head0 detected, restarting");
            } else {
                // 帧头错误，重置
                frameErrorCount++;
                DEBUG_VERBOSE_PRINTLN("[UART] Frame head1 error, reset");
                reset();
                // 立即处理当前字节（可能是新包的帧头）
                processByte(byte);
            }
            break;

        case STATE_RECEIVING:
            // 接收剩余的 65 字节
            packetBuffer[byteIndex++] = byte;

            // 越界保护
            if (byteIndex > PACKET_SIZE) {
                DEBUG_PRINTLN("[UART] ERROR: Buffer overflow, resetting");
                frameErrorCount++;
                reset();
                return;
            }

            // 接收完成
            if (byteIndex >= PACKET_SIZE) {
                DEBUG_VERBOSE_PRINTLN("[UART] Packet received, verifying...");
                state = STATE_IDLE;  // 重置状态，准备接收下一个包
            }
            break;
    }
}

// ============================================================================
// 处理串口接收
// ============================================================================
bool UartReceiver::process() {
    // 检查超时（在非 IDLE 状态下）
    if (state != STATE_IDLE && lastByteTime > 0) {
        unsigned long now = millis();
        if (now - lastByteTime >= PACKET_TIMEOUT_MS) {
            DEBUG_PRINTLN("[UART] Timeout detected, resetting");
            timeoutCount++;
            reset();
        }
    }

    // 处理所有可用字节
    int availableBytes = Serial2.available();
    if (availableBytes > 0) {
        DEBUG_VERBOSE_PRINT("[UART] Bytes available: ");
        DEBUG_VERBOSE_PRINTLN(availableBytes);
    }

    while (Serial2.available()) {
        uint8_t byte = Serial2.read();
        DEBUG_VERBOSE_PRINT("0x");
        if (byte < 0x10) DEBUG_VERBOSE_PRINT("0");
        DEBUG_VERBOSE_PRINT(String(byte, HEX));
        DEBUG_VERBOSE_PRINT(" ");
        processByte(byte);

        // 如果完成了一个完整数据包的接收
        if (state == STATE_IDLE && byteIndex >= PACKET_SIZE) {
            // 使用完整的数据包验证（包括帧头、帧尾、版本等）
            if (verifyPacket(&packet)) {
                receivedCount++;
                DEBUG_VERBOSE_PRINT("[UART] Packet verified, seq=");
                DEBUG_VERBOSE_PRINTLN(packet.header.seq);

                // 重置索引，准备下一个包
                byteIndex = 0;
                return true;  // 返回成功
            } else {
                // 验证失败，详细诊断
                if (!verifyChecksum(&packet)) {
                    checksumErrorCount++;
                    uint16_t expected = calculateChecksum(&packet);
                    DEBUG_PRINT("[UART] Checksum ERROR, expected=0x");
                    DEBUG_PRINT(String(expected, HEX));
                    DEBUG_PRINT(", got=0x");
                    DEBUG_PRINTLN(String(packet.footer.checksum, HEX));
                } else {
                    // 其他字段验证失败
                    frameErrorCount++;
                    DEBUG_PRINT("[UART] Packet validation failed: ");
                    if (packet.header.version != PACKET_VERSION) {
                        DEBUG_PRINT("version=");
                        DEBUG_PRINT(packet.header.version);
                    }
                    if (packet.header.packet_type != PACKET_TYPE) {
                        DEBUG_PRINT("type=");
                        DEBUG_PRINT(packet.header.packet_type);
                    }
                    if (packet.header.packet_len != PACKET_SIZE) {
                        DEBUG_PRINT("len=");
                        DEBUG_PRINT(packet.header.packet_len);
                    }
                    if (packet.footer.tail0 != PACKET_TAIL0 || packet.footer.tail1 != PACKET_TAIL1) {
                        DEBUG_PRINT("tail=0x");
                        DEBUG_PRINT(String(packet.footer.tail0, HEX));
                        DEBUG_PRINT(" 0x");
                        DEBUG_PRINT(String(packet.footer.tail1, HEX));
                    }
                    DEBUG_PRINTLN("");
                }

                // 重置索引，准备下一个包
                byteIndex = 0;
            }
        }
    }

    return false;  // 未接收到完整包
}

// ============================================================================
// 获取数据包
// ============================================================================
const UploadPacket_t* UartReceiver::getPacket() const {
    return &packet;
}

// ============================================================================
// 重置统计计数器
// ============================================================================
void UartReceiver::resetStats() {
    receivedCount = 0;
    checksumErrorCount = 0;
    frameErrorCount = 0;
    timeoutCount = 0;
    DEBUG_PRINTLN("[UART] Statistics reset");
}
