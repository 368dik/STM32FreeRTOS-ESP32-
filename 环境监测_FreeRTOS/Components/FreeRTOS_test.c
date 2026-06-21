#include "FreeRTOS_test.h"

void app_delay_ms(uint32_t ms)
{
    uint32_t i;

    for (i = 0; i < ms * 8000U; i++)
    {
        __NOP();
    }
}

//任务状态参数填充
static void Upload_FillTaskInfo(UploadTaskInfo_t *info,
                                uint8_t task_id,
                                TaskHandle_t handle)
{
    info->task_id = task_id;
    info->priority = (uint8_t)uxTaskPriorityGet(handle);
    info->stack_high_water = (uint16_t)uxTaskGetStackHighWaterMark(handle);
}

//校验和计算
static uint16_t Upload_CalcChecksum(const UploadPacket_t *packet)
{
    const uint8_t *bytes;
    uint16_t start;
    uint16_t end;
    uint32_t sum = 0U;
    uint16_t i;

    bytes = (const uint8_t *)packet;

    start = (uint16_t)offsetof(UploadPacket_t, header.version);
    end = (uint16_t)offsetof(UploadPacket_t, footer.checksum);

    for (i = start; i < end; i++)
    {
        sum += bytes[i];
    }

    return (uint16_t)(sum & 0xFFFFU);
}

//vDisplayTask参数
void DisplayTask(void *pvParameters);
#define DISPLAY_TASK_STACK_SIZE 256
#define DISPLAY_TASK_PRIORITY 1
TaskHandle_t DisplayTaskHandle;
QueueHandle_t xDisplayQueue;

//vSensorTask参数
void SensorTask(void *pvParameters);
#define SENSOR_TASK_STACK_SIZE 256
#define SENSOR_TASK_PRIORITY 2
TaskHandle_t SensorTaskHandle;
QueueHandle_t xSensorQueue;

//vKeyTask参数
void KeyTask(void *pvParameters);
#define KEY_TASK_STACK_SIZE 128
#define KEY_TASK_PRIORITY 2
TaskHandle_t KeyTaskHandle;
QueueHandle_t xKeyQueue;

//vControlTask参数
void ControlTask(void *pvParameters);
#define CONTROL_TASK_STACK_SIZE 256
#define CONTROL_TASK_PRIORITY 3
TaskHandle_t ControlTaskHandle;

//vAlarmTask参数
void AlarmTask(void *pvParameters);
#define ALARM_TASK_STACK_SIZE 128
#define ALARM_TASK_PRIORITY 2
TaskHandle_t AlarmTaskHandle;
QueueHandle_t xAlarmQueue;

//vUploadTask参数
void UploadTask(void *pvParameters);
#define UPLOAD_TASK_STACK_SIZE 256
#define UPLOAD_TASK_PRIORITY 1
TaskHandle_t UploadTaskHandle;
QueueHandle_t xUploadQueue;



void FreeRTOS_Start(void)
{
    //创建xSensorQueue队列
    xSensorQueue = xQueueCreate(1,sizeof(SensorData_t));
    //创建xKeyQueue队列
    xKeyQueue = xQueueCreate(4,sizeof(KeyEvent_t));
    //创建xDisplayQueue队列
    xDisplayQueue = xQueueCreate(1,sizeof(SystemState_t));
    //创建xAlarmQueue队列
    xAlarmQueue = xQueueCreate(1,sizeof(SystemState_t));
    //创建xUploadQueue队列
    xUploadQueue = xQueueCreate(1,sizeof(SystemState_t));
    //创建显示任务
    xTaskCreate(DisplayTask, "Dis", DISPLAY_TASK_STACK_SIZE, NULL, DISPLAY_TASK_PRIORITY, &DisplayTaskHandle);
    //创建传感器任务
    xTaskCreate(SensorTask, "Sen", SENSOR_TASK_STACK_SIZE, NULL, SENSOR_TASK_PRIORITY, &SensorTaskHandle);
    //创建按键任务
    xTaskCreate(KeyTask, "Key", KEY_TASK_STACK_SIZE, NULL, KEY_TASK_PRIORITY, &KeyTaskHandle);
    //创建主逻辑控制任务
    xTaskCreate(ControlTask, "Ctrl", CONTROL_TASK_STACK_SIZE, NULL, CONTROL_TASK_PRIORITY, &ControlTaskHandle);
    //创建报警任务
    xTaskCreate(AlarmTask, "Alm", ALARM_TASK_STACK_SIZE, NULL, ALARM_TASK_PRIORITY, &AlarmTaskHandle);
    //创建上传任务
    xTaskCreate(UploadTask, "Up", UPLOAD_TASK_STACK_SIZE, NULL, UPLOAD_TASK_PRIORITY, &UploadTaskHandle);

    vTaskStartScheduler();
}


void DisplayTask(void *pvParameters)
{
    SystemState_t sys_state;
    ST7789_Clear(ST7789_WHITE);
    ST7789_DrawString(DISP_LABEL_X, DISP_TEMP_Y, "T(C):", DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
    ST7789_DrawString(DISP_LABEL_X, DISP_HUMI_Y, "H:", DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
    ST7789_DrawString(DISP_LABEL_X, DISP_PRESS_Y, "P:", DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
    ST7789_DrawString(DISP_LABEL_X, DISP_MQADC_Y, "MQ:", DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
    ST7789_DrawString(DISP_LABEL_X, DISP_AQI_Y, "AQI:", DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
    ST7789_DrawString(DISP_LABEL_X, DISP_SAMPLE_Y, "Tick:", DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
    ST7789_DrawString(DISP_LABEL_X, DISP_BASE_Y, "Base:", DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
    ST7789_DrawString(DISP_LABEL_X, DISP_SEQ_Y,  "Seq:",  DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);

    while (1)
    {
        if(xQueueReceive(xDisplayQueue,&sys_state,portMAX_DELAY) == pdPASS)
        {
            if(sys_state.bme280_ok != 0U)
            {
                // 处理接收到的传感器数据
                ST7789_FillRect(DISP_VALUE_X,DISP_TEMP_Y,DISP_VALUE_W, DISP_VALUE_H,ST7789_WHITE); // 清除之前的数值显示
                ST7789_DrawFloat(DISP_VALUE_X, DISP_TEMP_Y, sys_state.temperature_c, 2, DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
                ST7789_FillRect(DISP_VALUE_X,DISP_HUMI_Y,DISP_VALUE_W, DISP_VALUE_H,ST7789_WHITE);
                ST7789_DrawFloat(DISP_VALUE_X, DISP_HUMI_Y, sys_state.humidity_pct, 3, DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
                ST7789_FillRect(DISP_VALUE_X,DISP_PRESS_Y,DISP_VALUE_W, DISP_VALUE_H,ST7789_WHITE);
                ST7789_DrawNumber(DISP_VALUE_X, DISP_PRESS_Y, sys_state.pressure_pa, DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
                
            }
            else
            {
                // 如果BME280数据无效，清除相关显示区域并显示错误信息
                ST7789_FillRect(DISP_VALUE_X,DISP_TEMP_Y,DISP_VALUE_W, DISP_VALUE_H,ST7789_WHITE);
                ST7789_FillRect(DISP_VALUE_X,DISP_HUMI_Y,DISP_VALUE_W, DISP_VALUE_H,ST7789_WHITE);
                ST7789_FillRect(DISP_VALUE_X,DISP_PRESS_Y,DISP_VALUE_W, DISP_VALUE_H,ST7789_WHITE);
                ST7789_DrawString(DISP_VALUE_X, DISP_TEMP_Y, "Err", DISP_TEXT_SIZE, ST7789_RED, ST7789_WHITE);
            }
            if(sys_state.mq135_ok != 0U)
            {
                ST7789_FillRect(DISP_VALUE_X,DISP_MQADC_Y,DISP_VALUE_W, DISP_VALUE_H,ST7789_WHITE);
                ST7789_DrawNumber(DISP_VALUE_X, DISP_MQADC_Y, sys_state.mq135_adc, DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
                ST7789_FillRect(DISP_VALUE_X,DISP_AQI_Y,DISP_VALUE_W, DISP_VALUE_H,ST7789_WHITE);
                ST7789_DrawFloat(DISP_VALUE_X, DISP_AQI_Y, sys_state.mq135_corrected_aqi, 2, DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
            }
            else
            {
                // 如果MQ135数据无效，清除相关显示区域
                ST7789_FillRect(DISP_VALUE_X,DISP_MQADC_Y,DISP_VALUE_W, DISP_VALUE_H,ST7789_WHITE);
                ST7789_FillRect(DISP_VALUE_X,DISP_AQI_Y,DISP_VALUE_W, DISP_VALUE_H,ST7789_WHITE);
                ST7789_DrawString(DISP_VALUE_X, DISP_MQADC_Y, "Err", DISP_TEXT_SIZE, ST7789_RED, ST7789_WHITE);
            }
            ST7789_FillRect(DISP_VALUE_X,DISP_SAMPLE_Y,DISP_VALUE_W, DISP_VALUE_H,ST7789_WHITE);
            ST7789_DrawNumber(DISP_VALUE_X, DISP_SAMPLE_Y, sys_state.sample_tick, DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
            ST7789_FillRect(DISP_VALUE_X, DISP_BASE_Y, DISP_VALUE_W, DISP_VALUE_H, ST7789_WHITE);
            ST7789_DrawFloat(DISP_VALUE_X, DISP_BASE_Y, sys_state.aqi_baseline, 2, DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);
            ST7789_FillRect(DISP_VALUE_X, DISP_SEQ_Y, DISP_VALUE_W, DISP_VALUE_H, ST7789_WHITE);
            ST7789_DrawNumber(DISP_VALUE_X, DISP_SEQ_Y, sys_state.update_seq, DISP_TEXT_SIZE, ST7789_BLACK, ST7789_WHITE);

        }
        
    }
}

void SensorTask(void *pvParameters)
{
    SensorData_t sensor_data;
    BME280_Data_t bme280_data;
    MQ135_Data_t mq135_data;
    TickType_t last_wake_time = xTaskGetTickCount();
    while (1)
    {
        memset(&sensor_data, 0, sizeof(SensorData_t));
        if(BME280_IsReady() == BME280_OK)
        {
            if (BME280_ReadData(&bme280_data) == BME280_OK)
            {
                sensor_data.temperature_c = bme280_data.temperature_centi_c / 100.0f;
                sensor_data.humidity_pct = bme280_data.humidity_milli_pct / 1000.0f;
                sensor_data.pressure_pa = bme280_data.pressure_pa;
                sensor_data.bme280_ok = 1;
            }
        }
        sensor_data.sample_tick = xTaskGetTickCount();
        if(sensor_data.bme280_ok != 0U)
        {
            // 只有当BME280数据有效时才尝试读取MQ135数据，因为MQ135的校正需要温湿度信息 
         if(MQ135_ReadData(sensor_data.temperature_c, sensor_data.humidity_pct, &mq135_data) == 1U)
         {
             sensor_data.mq135_adc = mq135_data.adc_raw;
             sensor_data.mq135_raw_aqi = mq135_data.raw_aqi;
             sensor_data.mq135_corrected_aqi = mq135_data.corrected_aqi;
             sensor_data.mq135_ok = 1;
         }
        }
        xQueueOverwrite(xSensorQueue, &sensor_data); // 将最新的传感器数据发送到队列，覆盖之前的数据
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(2000)); // 每2秒检查一次
    }
}

void KeyTask(void *pvParameters)
{
    BSP_KeyTypeDef key;
    KeyEvent_t key_event;
    uint16_t key1_hold_ms = 0U;         // KEY1 持续按压时间，单位毫秒
    uint8_t key1_calibrate_sent = 0U;   // 是否已发送过校准事件，防止重复发送
    uint8_t key2_last_pressed = 0U;     // KEY2 上次状态，0表示未按下，1表示已按下
    uint8_t key3_last_pressed = 0U;     // KEY3 上次状态，0表示未按下，1表示已按下

    while (1)
    {
        key = BSP_KEY_Scan();

        if ((key & BSP_KEY1) != 0U)
        {
            if (key1_hold_ms < 3000U)
            {
                key1_hold_ms += 20U;
            }

            if ((key1_hold_ms >= 3000U) && (key1_calibrate_sent == 0U))
            {
                key_event = KEY_EVENT_MQ135_CALIBRATE;
                (void)xQueueSend(xKeyQueue, &key_event, 0);
                key1_calibrate_sent = 1U;
            }
        }
        else
        {
            key1_hold_ms = 0U;
            key1_calibrate_sent = 0U;
        }

        if ((key & BSP_KEY2) != 0U)
        {
            if (key2_last_pressed == 0U)
            {
                key_event = KEY_EVENT_DISPLAY_NEXT_PAGE;
                (void)xQueueSend(xKeyQueue, &key_event, 0);
                key2_last_pressed = 1U;
            }
        }
        else
        {
            key2_last_pressed = 0U;
        }

        if ((key & BSP_KEY3) != 0U)
        {
            if (key3_last_pressed == 0U)
            {
                key_event = KEY_EVENT_ALARM_MUTE_TOGGLE;
                (void)xQueueSend(xKeyQueue, &key_event, 0);
                key3_last_pressed = 1U;
            }
        }
        else
        {
            key3_last_pressed = 0U;
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void ControlTask(void *pvParameters)
{
    KeyEvent_t key_event;
    SystemState_t sys_state;
    SensorData_t sensor_data;
    float aqi_baseline = MQ135_GetBaselineAQI(); // 初始基线AQI值
    uint16_t update_seq = 0U; // 状态更新序列号
    uint8_t alarm_mute_flag = 0U; // 报警静音标志
    while (1)
    {
        if(xQueueReceive(xSensorQueue, &sensor_data, portMAX_DELAY) == pdPASS)
        {
            memset(&sys_state, 0, sizeof(SystemState_t));

            key_event = KEY_EVENT_NONE;
            (void)xQueueReceive(xKeyQueue, &key_event, 0);   // 尝试接收按键事件，如果没有事件则继续使用KEY_EVENT_NONE

            if(key_event == KEY_EVENT_ALARM_MUTE_TOGGLE)
            {
                alarm_mute_flag = (alarm_mute_flag == 0U) ? 1U : 0U; // 切换静音状态
            }
            
            // 更新系统状态中的传感器数据和基线AQI
            sys_state.temperature_c = sensor_data.temperature_c;
            sys_state.humidity_pct = sensor_data.humidity_pct;
            sys_state.pressure_pa = sensor_data.pressure_pa;
            sys_state.mq135_adc = sensor_data.mq135_adc;
            sys_state.mq135_raw_aqi = sensor_data.mq135_raw_aqi;
            sys_state.mq135_corrected_aqi = sensor_data.mq135_corrected_aqi;
            sys_state.bme280_ok = sensor_data.bme280_ok;
            sys_state.mq135_ok = sensor_data.mq135_ok;
            sys_state.sample_tick = sensor_data.sample_tick;

            sys_state.alarm_mute_flag = alarm_mute_flag;
            sys_state.sensor_fault_flag = (sensor_data.bme280_ok == 0U || sensor_data.mq135_ok == 0U) ? 1U : 0U;
            if(sys_state.sensor_fault_flag != 0U)
            {
                sys_state.sys_mode = SYS_MODE_FAULT;
            }
            else if(key_event == KEY_EVENT_MQ135_CALIBRATE)
            {
                aqi_baseline = sensor_data.mq135_corrected_aqi; // 使用当前校正后的AQI作为新的基线
                MQ135_SetBaselineAQI(aqi_baseline);

                sys_state.calibrating_flag = 1U;
                sys_state.sys_mode = SYS_MODE_CALIBRATING;
            }
            else
            {
                if(sensor_data.mq135_corrected_aqi > (aqi_baseline + MQ135_ALARM_MARGIN_AQI))
                {
                    sys_state.alarm_flag = 1U;
                    sys_state.sys_mode = SYS_MODE_ALARM;
                }
                else
                {
                    alarm_mute_flag = 0U; // 正常后自动取消静音
                    sys_state.alarm_mute_flag = alarm_mute_flag;
                    sys_state.sys_mode = SYS_MODE_NORMAL;
                }
            }
            sys_state.aqi_baseline = aqi_baseline;
            sys_state.update_seq = update_seq++;

            xQueueOverwrite(xDisplayQueue, &sys_state); // 将最新的系统状态发送到显示队列，覆盖之前的数据
            xQueueOverwrite(xAlarmQueue, &sys_state);   // 将最新的系统状态发送到报警队列，覆盖之前的数据
            xQueueOverwrite(xUploadQueue, &sys_state);  // 将最新的系统状态发送到上传队列，覆盖之前的数据
        }
        
    }
}

void AlarmTask(void *pvParameters)
{
    SystemState_t sys_state;
    SystemState_t last_alarm_state; // 上次用于报警判断的系统状态

    memset(&last_alarm_state, 0, sizeof(last_alarm_state));
    last_alarm_state.sys_mode = SYS_MODE_NORMAL;

    while (1)
    {
        if(xQueueReceive(xAlarmQueue, &sys_state, pdMS_TO_TICKS(50)) == pdPASS)
        {
            last_alarm_state = sys_state; // 更新上次状态
        }

        if(last_alarm_state.sys_mode == SYS_MODE_FAULT)
        {
            // 传感器故障关闭报警
            Buzzer_Off();
        }
        else if(last_alarm_state.sys_mode == SYS_MODE_CALIBRATING)
        {
            Buzzer_Off();
        }
        else if(last_alarm_state.sys_mode == SYS_MODE_ALARM && last_alarm_state.alarm_flag != 0U && last_alarm_state.alarm_mute_flag == 0U)
        {
            Buzzer_On();
            vTaskDelay(pdMS_TO_TICKS(200));
            Buzzer_Off();
            vTaskDelay(pdMS_TO_TICKS(800));
        }
        else if(last_alarm_state.alarm_mute_flag == 1U)
        {
            // 报警静音时关闭报警
            Buzzer_Off();
        }
        else
        {
            // 其他模式下关闭报警
            Buzzer_Off();
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    
    }
}

void UploadTask(void *pvParameters)
{
    SystemState_t sys_state;
    UploadPacket_t upload_packet;
    uint16_t upload_seq = 0U; // 上传数据包序列号
    while(1)
    {
        memset(&upload_packet, 0, sizeof(UploadPacket_t));
        if(xQueueReceive(xUploadQueue, &sys_state, portMAX_DELAY) == pdPASS)
        {
            // 填header
            upload_packet.header.head0 = 0xAA;
            upload_packet.header.head1 = 0x55;
            upload_packet.header.version = 1;
            upload_packet.header.packet_type = 0x01; // 定义一个数据包类型，例如0x01表示系统状态数据
            upload_packet.header.packet_len = sizeof(UploadPacket_t);
            upload_packet.header.seq = upload_seq++;
            upload_packet.header.tick_ms = xTaskGetTickCount()*portTICK_PERIOD_MS;
            //填sensor
            upload_packet.sensor.temp_x10 = (int16_t)(sys_state.temperature_c * 10.0f);
            upload_packet.sensor.humi_x10 = (uint16_t)(sys_state.humidity_pct * 10.0f);
            upload_packet.sensor.pressure_pa = sys_state.pressure_pa;
            upload_packet.sensor.mq135_adc = sys_state.mq135_adc;
            upload_packet.sensor.aqi_raw = (uint16_t)sys_state.mq135_raw_aqi;
            upload_packet.sensor.aqi_corrected = (uint16_t)sys_state.mq135_corrected_aqi;
            upload_packet.sensor.aqi_baseline = (uint16_t)sys_state.aqi_baseline;
            //填state
            upload_packet.state.sys_mode = sys_state.sys_mode;
            upload_packet.state.alarm_flag = sys_state.alarm_flag;
            upload_packet.state.alarm_mute_flag = 0; // 这里暂时没有实现静音功能，默认为0
            upload_packet.state.sensor_fault_flag = sys_state.sensor_fault_flag;
            upload_packet.state.calibrating_flag = sys_state.calibrating_flag;
            upload_packet.state.bme280_ok = sys_state.bme280_ok;
            upload_packet.state.mq135_ok = sys_state.mq135_ok;
            //填runtime
            Upload_FillTaskInfo(&upload_packet.runtime.tasks[0], 1, DisplayTaskHandle);
            Upload_FillTaskInfo(&upload_packet.runtime.tasks[1], 2, SensorTaskHandle);
            Upload_FillTaskInfo(&upload_packet.runtime.tasks[2], 3, KeyTaskHandle);
            Upload_FillTaskInfo(&upload_packet.runtime.tasks[3], 4, ControlTaskHandle);
            Upload_FillTaskInfo(&upload_packet.runtime.tasks[4], 5, AlarmTaskHandle);
            Upload_FillTaskInfo(&upload_packet.runtime.tasks[5], 6, UploadTaskHandle);
            upload_packet.runtime.scheduler_state = (uint8_t)xTaskGetSchedulerState();
            upload_packet.runtime.task_count = (uint8_t)uxTaskGetNumberOfTasks();
            upload_packet.runtime.heap_free = (uint16_t)xPortGetFreeHeapSize();
            upload_packet.runtime.heap_min_free = (uint16_t)xPortGetMinimumEverFreeHeapSize();
            //填footer
            upload_packet.footer.checksum = Upload_CalcChecksum(&upload_packet);
            upload_packet.footer.tail0 = 0x0D;
            upload_packet.footer.tail1 = 0x0A;
            //发送UploadPccket_t到ESP32（通过串口）
            (void)BSP_SERIAL_SendBuffer((const uint8_t *)&upload_packet, (uint16_t)sizeof(UploadPacket_t));

        }
    }
}