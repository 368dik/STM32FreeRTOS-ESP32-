#include "stm32f10x.h"                  // Device header
#include "FreeRTOS.h"
#include "task.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "FreeRTOS_test.h"
#include "bsp_serial.h"
#include "bsp_serial.h"


int main(void)
{
	ST7789_Init();
	BME280_Init();
	MQ135_Init();
	Buzzer_Init();
	BSP_KEY_Init();
	BSP_SERIAL_Init();
	FreeRTOS_Start();
	while(1)
	{
		
	}
}

