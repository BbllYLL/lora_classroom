#ifndef __MYCONFIG_H
#define __MYCONFIG_H

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"
#include <rtthread.h>
#include "tim.h"
#include "usart.h"

//#include "app_ws2812b.h"
#include "app_lora.h"
//#include "app_sensors.h"
//#include "app_monitor.h"

// LORA_M0
#define LORA_M0_PIN         GPIO_PIN_0
#define LORA_M0_GPIO_PORT   GPIOB
// LORA_M1
#define LORA_M1_PIN         GPIO_PIN_1
#define LORA_M1_GPIO_PORT   GPIOB
// LORA_AUX
#define LORA_AUX_PIN        GPIO_PIN_8
#define LORA_AUX_GPIO_PORT  GPIOA
// LORA
#define LORA_M0(a)          HAL_GPIO_WritePin(LORA_M0_GPIO_PORT, LORA_M0_PIN, (GPIO_PinState)a)
#define LORA_M1(a)          HAL_GPIO_WritePin(LORA_M1_GPIO_PORT, LORA_M1_PIN, (GPIO_PinState)a)
#define READ_AUX            HAL_GPIO_ReadPin(LORA_AUX_GPIO_PORT, LORA_AUX_PIN)


//
#define RELAY_01_ON         	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_SET)
#define RELAY_01_OFF         	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_RESET)

#define RELAY_02_ON         	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_SET)
#define RELAY_02_OFF         	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET)

#define BUZZER_ON         		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_SET)
#define BUZZER_OFF         		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_RESET)



#define HOST_ADD    	0x0001
#define HOST_ADD_H    0x00
#define HOST_ADD_L    0x01
#define HOST_NETID  	0x02
#define HOST_CH				0x0d


#define SLAVE_ADDH			0x00
#define SLAVE_ADDL			0x03
#define SLAVE_NETID			0x02
#define SLAVE_CH				0x0d
#define SLAVE_LORA_ID		(0x0d020000 | SLAVE_ADDL)

#define DATA_NUM				8
#define RELAY_NUM				2
#define LED_NUM					2
#define BUZZER_NUM			1


#define MAX_FRAME_LEN   40


typedef enum
{
	LR_FRAME_HEAD_H = 0xff,
	LR_FRAME_HEAD_L = 0xfe,
	LR_FRAME_END_H  = 0xff,
	LR_FRAME_END_L  = 0xfd,
	
	LR_FRAME_QUERY  		= 0xaa,
	LR_FRAME_ASK_QUERY  = 0xba,
	
	LR_FRAME_SET    		= 0xad,
	LR_FRAME_ASK_SET		= 0xbd,
	
	LR_FRAME_QUERY_ALARM_VAL	  = 0xa1,
	LR_FRAME_QUERY_RELAY_STATE 	= 0xa2,
	LR_FRAME_QUERY_LED_COLOR 		= 0xa3,
	LR_FRAME_QUERY_BUZZER_STATE = 0xa4,
	LR_FRAME_QUERY_DATA_VAL			= 0xa5,
	LR_FRAME_QUERY_SLAVE_STATE		= 0xa6,
	
	
	LR_FRAME_SET_ALARM_VAL    = 0xd1,
	LR_FRAME_SET_RELAY_STATE  = 0xd2,
	LR_FRAME_SET_LED_COLOR    = 0xd3,
	LR_FRAME_SET_BUZZER_STATE = 0xd4,
	LR_FRAME_SET_DATA_ENABLE  = 0xd5,
	LR_FRAME_SET_SLAVE_STATE 	=0xd6,
															
}LR_FRAME;


typedef enum
{
	SWITCH_ON = 1,
	SWITCH_OFF = 0,
	
	
}SWITCH_STATE;


typedef enum
{
	NO_CONFIG = -1,
	SLAVE_STATE_NORMAL  = 0,
  SLAVE_STATE_DECON,
  SLAVE_STATE_CLAM,//clear alarm
	SLAVE_STATE_ALARM
}SLAVE_STATE;





typedef struct SLAVE
{
	uint32_t				lora_id;
	SWITCH_STATE		data_en[DATA_NUM];								//对应6个传感器和2个温湿度的使能
	uint16_t				data_alarm_value[DATA_NUM];				//对应阈值
	uint16_t				data_value[DATA_NUM];							//监测的数据
	SWITCH_STATE		relay_state[RELAY_NUM];						//两个继电器的状态
	uint32_t				led_color[LED_NUM];								//两个灯的颜色
	SWITCH_STATE		buzzer_state[BUZZER_NUM];					//蜂鸣器的状态

	SLAVE_STATE state;																//当前从机的状态
	
}slave_t;


extern slave_t slave_msg;


#endif

