#include "app_main.h"

slave_t slave_msg;

void app_main_slave_init()
{
	slave_msg.lora_id = SLAVE_LORA_ID;
	
#if SLAVE_LORA_ID == 0x0d020004
	slave_msg.data_en[0] = SWITCH_ON;			slave_msg.data_en[4] = 		SWITCH_ON;
	slave_msg.data_en[1] = SWITCH_OFF;		slave_msg.data_en[5] = 		SWITCH_OFF;
	slave_msg.data_en[2] = SWITCH_OFF;		slave_msg.data_en[6] = 		SWITCH_ON;
	slave_msg.data_en[3] = SWITCH_OFF;		slave_msg.data_en[7] = 		SWITCH_ON;
#endif
	
#if SLAVE_LORA_ID == 0x0d020003
	slave_msg.data_en[0] = SWITCH_ON;			slave_msg.data_en[4] = 		SWITCH_OFF;
	slave_msg.data_en[1] = SWITCH_ON;			slave_msg.data_en[5] = 		SWITCH_ON;
	slave_msg.data_en[2] = SWITCH_OFF;		slave_msg.data_en[6] = 		SWITCH_ON;
	slave_msg.data_en[3] = SWITCH_OFF;		slave_msg.data_en[7] = 		SWITCH_ON;
#endif

	
#if SLAVE_LORA_ID == 0x0d020002
	slave_msg.data_en[0] = SWITCH_ON;			slave_msg.data_en[4] = 		SWITCH_OFF;
	slave_msg.data_en[1] = SWITCH_OFF;		slave_msg.data_en[5] = 		SWITCH_ON;
	slave_msg.data_en[2] = SWITCH_OFF;		slave_msg.data_en[6] = 		SWITCH_ON;
	slave_msg.data_en[3] = SWITCH_ON;			slave_msg.data_en[7] = 		SWITCH_ON;
#endif
	
	slave_msg.data_alarm_value[0] = 0;			slave_msg.data_alarm_value[4] = 0;
	slave_msg.data_alarm_value[1] = 0;			slave_msg.data_alarm_value[5] = 0;
	slave_msg.data_alarm_value[2] = 0;			slave_msg.data_alarm_value[6] = 0;
	slave_msg.data_alarm_value[3] = 0;			slave_msg.data_alarm_value[7] = 0;
	
	
	slave_msg.relay_state[0] = SWITCH_OFF;	slave_msg.relay_state[1] = SWITCH_OFF;
	
	slave_msg.led_color[0] = 0;slave_msg.led_color[1] = 0;
	
	slave_msg.buzzer_state[0] = SWITCH_OFF;
	
}


void app_main(void)
{
	
	//
	
	app_main_slave_init();
	
	app_lora_init();
	
	
	app_sensors_init();
	
	
	app_ws2812b_init();
	
	app_monitor_init();
	
	
	while(1)
	{
		app_ws2812b_led_set_color(0x090000,0x0000090);
		rt_thread_delay(1000);
		app_ws2812b_led_set_color(0x000009,0x0900000);
		rt_thread_delay(1000);
	}
	
}