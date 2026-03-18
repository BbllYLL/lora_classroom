#include "myconfig.h"

#define WS_NUM 2 // 灯的数量
#define WS_BIT0 23
#define WS_BIT1 66

uint32_t ws_rgb_arr[WS_NUM * 24] = {0};


rt_mailbox_t  led_col_mb;



uint8_t led_con = 0;





uint32_t ws2812_color(uint8_t red, uint8_t green, uint8_t blue)
{
    return green << 16 | red << 8 | blue;
}






void ws2812b_set_pixel_color(uint16_t n, uint32_t GRBColor)
{
    uint8_t i;
    if (n < WS_NUM)
    {
        for (i = 0; i < 24; ++i)
            ws_rgb_arr[24 * n + i] = (((GRBColor << i) & 0X800000) ? WS_BIT1 : WS_BIT0);
    }
}


void app_ws2812b_led_set_color(uint32_t c1,uint32_t c2)
{
	
	uint32_t col1 = ws2812_color(c1>>16,(c1>>8)&0xff,c1&0xff);
	uint32_t col2 = ws2812_color(c2>>16,(c2>>8)&0xff,c2&0xff);
	
	
	 ws2812b_set_pixel_color(0,col1);
	 ws2812b_set_pixel_color(1,col2);
	
	
		HAL_TIM_PWM_Start_DMA(&htim4, TIM_CHANNEL_3, (uint32_t *)ws_rgb_arr, (WS_NUM * 24 + 1));
}

void app_ws2812b_led_set_RGBcolor(uint8_t i,uint8_t r,uint8_t g,uint8_t b)
{
		ws2812b_set_pixel_color(i,ws2812_color(r,g,b));
		
	
	
}





void app_ws2812b_thread(void *parameter)
{
		int i;
	
    while (1)
    {
			
			/* 两种发光方式 一种是按照自己的警报去发光/一种是接收上位机的颜色 */
			if(led_con == 0)
			{
				//默认是按照自己的方式发光
				if(slave_msg.state == SLAVE_STATE_NORMAL)
				{
					app_ws2812b_led_set_color(0x000a00,0x000a00);
				}else if(slave_msg.state == SLAVE_STATE_ALARM)
				{
					app_ws2812b_led_set_color(0xff0000,0xff0000);
				}else if(slave_msg.state == SLAVE_STATE_CLAM)
				{
					app_ws2812b_led_set_color(0x00000a,0x00000a);
				}
			}
			
			
			
			
			rt_thread_mdelay(3000);
    }
}



void app_ws2812b_init(void)
{
	
		led_col_mb = rt_mb_create("led_col_mb",32,RT_IPC_FLAG_FIFO);
		
	
    /* ui处理线程 */
    rt_thread_t tid1;
    tid1 = rt_thread_create("app_ws2812b_tid1",
                            app_ws2812b_thread,
                            RT_NULL,
                            128,
                            5,
                            5); // led处理线程
    if (tid1 != RT_NULL)
        rt_thread_startup(tid1);

		
}




void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim)
{
    HAL_TIM_PWM_Stop_DMA(&htim4, TIM_CHANNEL_3);
    // HAL_GPIO_WritePin(GPIOB,GPIO_PIN_8,0);
}