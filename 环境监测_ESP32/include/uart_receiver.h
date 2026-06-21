#ifndef UART_RECEIVER_H
#define UART_RECEIVER_H

#include <Arduino.h>
#include "protocol.h"

// ============================================================================
// 串口接收器类
// ============================================================================
// 功能：从 UART2 接收 STM32 发送的 69 字节数据包
// 特性：
//   - 帧头检测状态机
//   - 自动校验和验证
//   - 错误统计

class UartReceiver {
public:
    UartReceiver();

    /**
     * @brief 初始化串口接收器
     * @param rxPin RX 引脚编号
     * @param txPin TX 引脚编号（未使用，但需定义）
     * @param baud 波特率
     */
    void begin(uint8_t rxPin, uint8_t txPin, uint32_t baud);

    /**
     * @brief 处理串口接收（需在 loop() 中调用）
     * @return true=接收到完整数据包, false=未完成
     */
    bool process();

    /**
     * @brief 获取接收到的数据包
     * @return 数据包指针（仅在 process() 返回 true 后有效）
     */
    const UploadPacket_t* getPacket() const;

    /**
     * @brief 获取统计信息
     */
    uint32_t getReceivedCount() const { return receivedCount; }
    uint32_t getChecksumErrorCount() const { return checksumErrorCount; }
    uint32_t getFrameErrorCount() const { return frameErrorCount; }
    uint32_t getTimeoutCount() const { return timeoutCount; }

    /**
     * @brief 重置统计计数器
     */
    void resetStats();

private:
    // 状态机状态
    enum State {
        STATE_IDLE,         // 空闲，等待帧头
        STATE_HEAD1,        // 已接收到 0xAA，等待 0x55
        STATE_RECEIVING     // 正在接收数据
    };

    State state;                        // 当前状态
    UploadPacket_t packet;              // 接收缓冲区
    uint8_t* packetBuffer;              // 数据包字节指针
    uint16_t byteIndex;                 // 当前接收字节索引
    unsigned long lastByteTime;         // 最后一次接收字节的时间（毫秒）

    // 统计信息
    uint32_t receivedCount;             // 成功接收的数据包数
    uint32_t checksumErrorCount;        // 校验和错误计数
    uint32_t frameErrorCount;           // 帧头错误计数
    uint32_t timeoutCount;              // 超时计数

    // 配置参数
    static const unsigned long PACKET_TIMEOUT_MS = 100;  // 数据包接收超时（毫秒）

    /**
     * @brief 重置状态机
     */
    void reset();

    /**
     * @brief 处理接收到的字节
     * @param byte 接收到的字节
     */
    void processByte(uint8_t byte);
};

#endif // UART_RECEIVER_H
