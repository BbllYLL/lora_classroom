#include "app_monitor.h"


extern uint8_t led_con;


void app_monitor_and_con_thread(void *parameter)
{
	uint8_t i;
	while(1)
	{
		/* 根据slave_msg做出相应控制 */
		if(slave_msg.relay_state[0] == SWITCH_OFF)RELAY_01_OFF;
		else RELAY_01_ON;	
		
		if(slave_msg.relay_state[1] == SWITCH_OFF)RELAY_02_OFF;
		else RELAY_02_ON;
		
		if(slave_msg.buzzer_state[0] == SWITCH_OFF)BUZZER_OFF;
		else BUZZER_ON;
		
		if(slave_msg.led_color[0] != 0 || slave_msg.led_color[1] != 0)
		{
			//默认led没有颜色 由从机根据状态控制 也可以自己指定颜色
			led_con = 1;
			app_ws2812b_led_set_color(slave_msg.led_color[0],slave_msg.led_color[1]);
			
		}else
		{
			//如果默认都是0  则led由从机根据状态测定
			led_con = 0;
		}
		
		if(slave_msg.state != SLAVE_STATE_CLAM)
		{
			for(i=0;i<DATA_NUM;i++)
			{
				if(slave_msg.data_en[i] == SWITCH_ON)
				{
					if(slave_msg.data_value[i] >= slave_msg.data_alarm_value[i] && slave_msg.data_alarm_value[i]!=0)
					{
						/* 超出阈值 做处理 */
						BUZZER_ON;
						
					}						
				}
			}
		}
		else
		{
			
		}
				
		rt_thread_mdelay(100);
	}
}


/* 关闭*/
void app_monitor_off_alarm()
{
	BUZZER_OFF;
	
}



void app_monitor_init()
{
	
	
	rt_thread_t tid1;
	tid1 = rt_thread_create("app_monitor_and_con_thread",
                           app_monitor_and_con_thread,
                           RT_NULL,
                           512,
                           5,
                           10); //监测数据和控制
	
	if (tid1 != RT_NULL)
        rt_thread_startup(tid1);
	
}