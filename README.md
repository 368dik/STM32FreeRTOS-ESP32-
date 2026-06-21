# STM32 + ESP32 环境监测系统

[![Platform](https://img.shields.io/badge/MCU-STM32F103C8T6-blue)](https://www.st.com/)
[![Platform](https://img.shields.io/badge/Gateway-ESP32--S3-black)](https://www.espressif.com/)
[![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS-orange)](https://www.freertos.org/)
[![Protocol](https://img.shields.io/badge/Protocol-MQTT-purple)](https://mqtt.org/)

基于 **STM32F103C8T6 + FreeRTOS** 的多任务环境监测节点，通过串口把传感器数据与系统运行状态以固定二进制包发给 **ESP32 网关**，再由 ESP32 经 **WiFi + MQTT** 上传云端，实现实时环境数据与设备状态的在线查看。

![alt text](8dcc6be98ee384bcd625440872559329.png)

---

## 核心特性

- **双 MCU 协作**：STM32 负责采集与业务逻辑，ESP32 负责联网上，并把数据上传云端。
- **FreeRTOS 多任务**：6 个任务 + 5 个队列，采集 / 按键 / 控制 / 报警 / 显示 / 上传彼此分离。
- **状态机二进制协议**：69 字节固定 packed 结构体，帧头帧尾 + 校验和，ESP32 端用 `static_assert` 保证两端结构体字节级一致。
- **4 种系统模式**：`NORMAL / ALARM / CALIBRATING / FAULT`，按优先级自动切换。
- **MQ135 温湿度补偿 + 长按校准**：长按 KEY1 3 秒重标定基准 AQI，补偿后 AQI 超阈值即报警。
- **MQTT 三主题**：`data`（简洁数据）/ `logs`（完整 JSON + 统计）/ `status`（在线/离线 + 遗嘱 + 保留 + 30s 心跳）。
- **屏幕局部刷新**：ST7789 只重绘变化区域，避免全屏闪烁。
- **运行时自监控**：上传包内含 6 个任务的优先级、栈余量、heap 剩余与历史最小值、调度器状态。

---

## 硬件

### 元件清单

| 模块 | 用途 | STM32 引脚 |
|------|------|-----------|
| BME280 | 温度 / 湿度 / 气压 | I2C：PB6(SCL)、PB7(SDA) |
| MQ135 | 空气质量（ADC） | PB0（ADC1_IN8） |
| ST7789 | 1.54" TFT 彩屏 | 软件 SPI：PA1(SCK)、PA2(MOSI)、PA5(CS)、PA4(DC)、PA3(RST)、PA6(BL) |
| 蜂鸣器 | 空气质量报警 | PB10 |
| 2 × 按键 | 校准 / 静音 | KEY1=PB12、KEY3=PB14 |
| USART1 | 串口上传 | PA9(TX)、PA10(RX) |

### STM32 ↔ ESP32 连接

| STM32F103C8T6 | ESP32 | 说明 |
|---------------|-------|------|
| PA9 (USART1 TX) | UART_RX_PIN（默认 GPIO16，见 `config.h`） | 数据 STM32 → ESP32 |
| GND | GND | **必须共地** |
| 3.3V | 3.3V | 电平匹配，勿接 5V |

![alt text](dbbdcc2d6b1f6b41eec83fa361676aba.png)

- 波特率：**115200**，8N1（8 数据位 / 无校验 / 1 停止位）。
- ESP32 开发板按 `环境监测_ESP32/platformio.ini` 当前配置为 `esp32-s3-devkitc-1`；RX 引脚在 `config.h` 的 `UART_RX_PIN` 修改。

---

## 系统模式与业务逻辑

### 模式定义（优先级从高到低）

| 模式 | 值 | 进入条件 | 行为 |
|------|----|---------|------|
| `FAULT` | 3 | BME280 或 MQ135 读取失败 | 屏幕显示 Err，关闭普通报警 |
| `CALIBRATING` | 2 | 长按 KEY1 达 3 秒 | 用当前补偿 AQI 更新基准值 |
| `ALARM` | 1 | 传感器正常且 `aqi_corrected > baseline + 300` | 蜂鸣器周期报警 |
| `NORMAL` | 0 | 其余情况 | 正常显示，蜂鸣器关闭 |

- 报警裕量：`MQ135_ALARM_MARGIN_AQI = 300`，默认基准 `MQ135_DEFAULT_BASELINE_AQI = 150`（见 `drv_MQ135.h`）。
- 校准流程：长按 KEY1 → 取当前补偿后 AQI 为新基准 → `MQ135_SetBaselineAQI()` → 本次显示 `CALIBRATING`，下一轮回正常判断。
- KEY3 短按可静音/解除报警（静音标志仅在报警期间有效，恢复正常后自动清除）。

### 任务与队列设计（STM32 端）

| 任务 | 优先级 | 栈(words) | 职责 |
|------|--------|----------|------|
| `ControlTask` | 3 | 256 | **业务核心**：收传感器+按键，算 AQI、判模式、生成 `SystemState_t` |
| `SensorTask` | 2 | 256 | 周期采 BME280 + MQ135，覆盖写入 `xSensorQueue`（2s 周期） |
| `KeyTask` | 2 | 128 | 20ms 扫描按键，消抖 + 长按计时，发按键事件 |
| `AlarmTask` | 2 | 128 | 按模式控制蜂鸣器周期鸣叫 |
| `DisplayTask` | 1 | 256 | 局部刷新 ST7789 |
| `UploadTask` | 1 | 256 | 打包 `UploadPacket_t` 经串口发 ESP32 |

数据流拓扑（队列长度多为 1，用 `xQueueOverwrite` 覆盖写入，只关心最新值）：

![alt text](e1e321723eb160d9b0d34b6ad0c103cf.png)

---

## 上传协议（69 字节二进制包）

两端共用同一套 packed 结构体（STM32 见 `Components/FreeRTOS_test.h`，ESP32 见 `include/protocol.h`，后者带 `static_assert` 校验各结构体大小）。

- STM32端以二进制形式通过 USART1 发送 `UploadPacket_t`（69 字节），ESP32 端逐字节接收并解析。
- 校验和范围：从 `header.version`（offset 2）到 `footer.checksum` 之前（offset 64），逐字节累加取低 16 位。
- ESP32 接收端用状态机逐字节解析，遇帧头同步、超时重置、收满 69 字节后做完整性验证（帧头/版本/类型/长度/帧尾/校验和）。

---

## MQTT 主题

设备 ID 默认 `living-room`（见 `config.h`），Broker 默认 `broker.emqx.io:1883`。

| 主题 | 内容 | 频率 |
|------|------|------|
| `sensor/living-room/status` | 设备在线/离线（含 IP、uptime、固件版本） | 连接时 1 次 + 30s 心跳 + 断线遗嘱 |
| `sensor/living-room/data` | 简洁文本 `[INFO] seq=..., T=..., H=..., AQI=..., mode=...` | 跟随 STM32（限流 1s） |
| `sensor/living-room/logs` | 完整 JSON（传感器+状态+运行时+6 任务）+ 60s 统计 | 每包 + 60s |

`status` 主题特性：**保留消息**（新订阅者立即收到最新状态）+ **遗嘱消息**（异常断线 Broker 自动发布 offline）+ **心跳**（30s 刷新时间戳）。

`logs` 主题 JSON 示例：

```json
{
  "deviceId": "living-room",
  "timestamp": 123456,
  "seq": 123,
  "sensor": { "temperature": 25.3, "humidity": 60.5, "pressure": 101325,
              "mq135_adc": 1024, "aqi_raw": 150, "aqi_corrected": 140, "aqi_baseline": 100 },
  "state": { "mode": "NORMAL", "alarm": false, "alarm_mute": false,
             "sensor_fault": false, "calibrating": false, "bme280_ok": true, "mq135_ok": true },
  "runtime": { "scheduler_state": 2, "task_count": 8, "heap_free": 2048, "heap_min_free": 1500,
               "tasks": [ { "id": 1, "name": "Dis", "priority": 1, "stack_hw": 120 }, "..." ] }
}
```

---

## 技术栈

- **STM32 端**：STM32F103C8T6、STM32 标准外设库、FreeRTOS、Keil MDK。
- **ESP32 端**：ESP32-S3、Arduino 框架、PlatformIO、PubSubClient（MQTT）、ArduinoJson、WiFi。

---
## 快速开始

### 1. STM32 端

1. 用 Keil MDK 打开 `环境监测_FreeRTOS/project.uvprojx`。
2. 选择 STM32F103C8 目标，编译，烧录。
3. 上电后屏幕绘制标签并周期刷新传感器数据，USART1 以 2s 周期输出 69 字节二进制包。

### 2. ESP32 端

1. 编辑 `环境监测_ESP32/include/config.h`，填写 WiFi、MQTT Broker、设备 ID(自行设置)：

   ```cpp
   #define WIFI_SSID       "你的WiFi"
   #define WIFI_PASSWORD   "你的WiFi密码"
   #define MQTT_BROKER     "broker.emqx.io"
   #define MQTT_PORT       1883
   #define DEVICE_ID       "living-room"
   ```

2. 在VSCode中安装 PlatformIO插件，打开 `环境监测_ESP32` 文件夹，选择 `esp32-s3-devkitc-1` 作为目标平台，编译并烧录。或者也可以使用 Arduino IDE，选择对应的 ESP32-S3 开发板，编译并上传。

3. 烧录成功后串口可见 WiFi/MQTT 连接日志与每包数据摘要。

### 3. 在线查看

用 [MQTTX](https://mqttx.app/) 连接 `broker.emqx.io:1883`，订阅 `sensor/living-room/#`，即可实时查看 `status` / `data` / `logs`。当然也可以使用别的工具，只要可以订阅 MQTT 主题即可。

## 调试级别

ESP32 端在 `config.h` 设 `DEBUG_LEVEL`：`0`=静默（仅 MQTT）、`1`=简化（关键信息+错误）、`2`=详细（含数据包内容）。

## 后续拓展
- 可以做一个小程序或网页，订阅 MQTT 主题，展示更友好的 UI，也更方便可以直接在手机上查看。
