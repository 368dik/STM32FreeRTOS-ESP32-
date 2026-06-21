#ifndef DRV_BUZZER_H
#define DRV_BUZZER_H

#include "stm32f10x.h"

#define BUZZER_GPIO_CLK              RCC_APB2Periph_GPIOB
#define BUZZER_GPIO_PORT             GPIOB
#define BUZZER_GPIO_PIN              GPIO_Pin_10
#define BUZZER_ACTIVE_LEVEL_HIGH     1U

void Buzzer_Init(void);
void Buzzer_On(void);
void Buzzer_Off(void);
void Buzzer_Toggle(void);
void Buzzer_Beep(uint32_t on_time_ms);          // 蜂鸣器响指定时间后自动关闭
void Buzzer_Alarm(uint8_t cycles, uint32_t on_time_ms, uint32_t off_time_ms);  // 蜂鸣器循环响指定次数
void Buzzer_AirQualityAlarm(uint8_t poor_air_flag);         // 根据空气质量状态控制蜂鸣器报警，poor_air_flag为1表示空气质量差，0表示空气质量好

#endif // DRV_BUZZER_H
