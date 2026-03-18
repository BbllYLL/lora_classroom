#include "app_lora.h"

sbuffer lora_buffer;
rt_sem_t 	rt_lorabuf_sem; 
rt_mq_t 	rt_lora_recv_mq;
rt_mq_t 	rt_lora_send_mq;
rt_timer_t alarm_timer = RT_NULL;


uint8_t lora_mode_config(enum lora_mode mode)
{
    switch (mode)
    {
    case transferMode:
        LORA_M0(0);
        LORA_M1(0);
        break;
    case worMode:
        LORA_M0(1);
        LORA_M1(0);
        break;
    case configMode:
        LORA_M0(GPIO_PIN_RESET);
        LORA_M1(GPIO_PIN_SET);
        break;
    case sleepMode:
        LORA_M0(1);
        LORA_M1(1);
        break;
    }
    rt_thread_mdelay(100);
    if (READ_AUX == 1)
        return 0;
    return 1;
}

uint8_t lora_reg_config(lora_reg reg)
{
    uint8_t i = 0;
    uint8_t send[10];
    send[0] = 0xc0;
    send[1] = 0x00;
    send[2] = 0x07;
    for(i = 0; i < 7; i++)
    {
        send[3+i] = reg.word[i];
    }
    lora_send(send,10);
}

uint8_t lora_send(uint8_t *msg,uint32_t len)
{
    return (uint8_t)HAL_UART_Transmit(&huart3,msg,len,2000);
}

uint8_t buffer_write(uint8_t w,sbuffer *buf)
{
     int32_t i=(buf->wr+1)%bufMax;
     if(i!=buf->rd)
     {
         buf->buffer[buf->wr]=w;
         buf->wr=i;
			   return 1;
     }
		 return 0;
}

uint8_t buffer_read(uint8_t *r,sbuffer *buf)
 {
     if(buf->rd==buf->wr)
         return 0;
     else
     {
         *r=buf->buffer[buf->rd];
         buf->rd=(buf->rd+1)%bufMax;
         return 1;
     }
}
 
void lora_buf_write_byte(uint8_t w)
{
	static uint8_t ret;
	ret = buffer_write(w,&lora_buffer);
	if(ret)
		rt_sem_release(rt_lorabuf_sem);
}

uint8_t lora_buf_read_byte(uint8_t *r,rt_int32_t time)
{
	rt_sem_take(rt_lorabuf_sem,time);
  return buffer_read(r,&lora_buffer);
}

//单字节位序翻转
/**
 **************************************************************************************************
 * @Brief    Single byte data inversion        
 * @Param    
 *            @DesBuf: destination buffer
 *            @SrcBuf: source buffer
 * @RetVal    None
 * @Note      (MSB)0101_0101 ---> 1010_1010(LSB)
 **************************************************************************************************
 */
void InvertUint8(unsigned char *DesBuf, unsigned char *SrcBuf)
{
    unsigned char temp = 0;
 
    for (int i = 0; i < 8; i++) {
        if (SrcBuf[0] & (1 << i)) {
            temp |= 1 << (7 - i);
        }
    }
    DesBuf[0] = temp;
}
/**
 **************************************************************************************************
 * @Brief    double byte data inversion        
 * @Param    
 *            @DesBuf: destination buffer
 *            @SrcBuf: source buffer
 * @RetVal    None
 * @Note      (MSB)0101_0101_1010_1010 ---> 0101_0101_1010_1010(LSB)
 **************************************************************************************************
 */
void InvertUint16(unsigned short *DesBuf, unsigned short *SrcBuf)  
{
    unsigned short temp = 0;
 
    for (int i = 0; i < 16; i++) {
        if (SrcBuf[0] & (1 << i)) {
            temp |= 1 << (15 - i);
        }
    }
    DesBuf[0] = temp;
}

/*
1. 根据CRC16的标准选择初值CRCIn的值。

2. 将数据的第一个字节与CRCIn高8位异或。

3. 判断最高位，若该位为 0 左移一位，若为 1 左移一位再与多项式Hex码异或。

4. 重复3直至8位全部移位计算结束。

5. 重复将所有输入数据操作完成以上步骤，所得16位数即16位CRC校验码。
*/
unsigned short CRC16_CCITT(unsigned char *puchMsg, unsigned int usDataLen)
{
    unsigned short wCRCin = 0x0000;
    unsigned short wCPoly = 0x1021;
    unsigned char wChar = 0;
 
    while (usDataLen--) {
        wChar = *(puchMsg++);
        InvertUint8(&wChar, &wChar);
        wCRCin ^= (wChar << 8);
 
        for (int i = 0; i < 8; i++) {
            if (wCRCin & 0x8000) {
                wCRCin = (wCRCin << 1) ^ wCPoly;
            } else {
                wCRCin = wCRCin << 1;
            }
        }
    }
    InvertUint16(&wCRCin, &wCRCin);
    return (wCRCin);
}



#define arr_add_data(x,y) {\
            (*x) = y;\
             x++;\
        }

int tem1;
int tem2;		
void lora_query_cmd_parse(uint8_t *recv)
{
	uint8_t* lora_query_ask = (uint8_t*)rt_malloc(MAX_FRAME_LEN);
	uint8_t* lora_query_ask_start = lora_query_ask;
	uint8_t i= 0;
	/*
	lora_query_ask[0] = HOST_ADD_H;
	lora_query_ask[1] = HOST_ADD_L;
	lora_query_ask[2] = HOST_CH;
	lora_query_ask[3] = LR_FRAME_HEAD_H;
	lora_query_ask[4] = LR_FRAME_HEAD_L;
	lora_query_ask[5] = LR_FRAME_ASK_QUERY;
	lora_query_ask[6] = SLAVE_ADDH;
	lora_query_ask[7] = SLAVE_ADDL;
	lora_query_ask[8] = SLAVE_CH;
	lora_query_ask[9] = recv[1];
	lora_query_ask[10] = recv[2];
	*/
	arr_add_data(lora_query_ask,HOST_ADD_H);
	arr_add_data(lora_query_ask,HOST_ADD_L);
	arr_add_data(lora_query_ask,HOST_CH);
	arr_add_data(lora_query_ask,LR_FRAME_HEAD_H);
	arr_add_data(lora_query_ask,LR_FRAME_HEAD_L);
	arr_add_data(lora_query_ask,LR_FRAME_ASK_QUERY);
	arr_add_data(lora_query_ask,SLAVE_ADDH);
	arr_add_data(lora_query_ask,SLAVE_ADDL);
	arr_add_data(lora_query_ask,SLAVE_CH);
	arr_add_data(lora_query_ask,recv[1]);
	arr_add_data(lora_query_ask,recv[2]);
	
	/* a1 a2 a3 a4 a5 */
	switch(recv[1])
	{
		/* 0xa1 查询警报值 */
		case LR_FRAME_QUERY_ALARM_VAL:
			/* 查阅所有 */
			if(recv[2] > DATA_NUM)
			{
				for(i=0;i<DATA_NUM;i++)
				{
					//lora_query_ask[11+2*i] = slave_msg.data_alarm_value[i]>>8;
					//lora_query_ask[11+2*i+1] = slave_msg.data_alarm_value[i];
					arr_add_data(lora_query_ask,slave_msg.data_alarm_value[i]>>8);
					arr_add_data(lora_query_ask,slave_msg.data_alarm_value[i]);
				}
				
			}
			/* 查询某个 */
			else
			{
				arr_add_data(lora_query_ask,slave_msg.data_alarm_value[recv[2]-1]>>8);
				arr_add_data(lora_query_ask,slave_msg.data_alarm_value[recv[2]-1]);
				//HAL_UART_Transmit(&huart3,lora_query_ask,17,2000);
			}
			break;
		/* 0xa2 查询继电器状态 */
		case LR_FRAME_QUERY_RELAY_STATE:
			if(recv[2] > RELAY_NUM)
			{
				for(i=0;i<RELAY_NUM;i++)
				{
					arr_add_data(lora_query_ask,slave_msg.relay_state[i]);
				}
			}
			else
			{
				arr_add_data(lora_query_ask,slave_msg.relay_state[recv[2]-1]);
			}
			break;
		/* 0xa3 查询灯的颜色 */
		case LR_FRAME_QUERY_LED_COLOR:
			if(recv[2] > LED_NUM)
			{
				for(i=0;i<LED_NUM;i++)
				{
					arr_add_data(lora_query_ask,slave_msg.led_color[i]>>16);
					arr_add_data(lora_query_ask,slave_msg.led_color[i]>>8);
					arr_add_data(lora_query_ask,slave_msg.led_color[i]);
				}
			}
			else
			{
				arr_add_data(lora_query_ask,slave_msg.led_color[recv[2]-1] >> 16);
				arr_add_data(lora_query_ask,slave_msg.led_color[recv[2]-1] >> 8);
				arr_add_data(lora_query_ask,slave_msg.led_color[recv[2]-1] );
			}
			break;
		/* 0xa4 查询蜂鸣器状态 */
		case LR_FRAME_QUERY_BUZZER_STATE:
			if(recv[2] > BUZZER_NUM)
			{
				for(i=0;i<BUZZER_NUM;i++)
				{
					arr_add_data(lora_query_ask,slave_msg.buzzer_state[i]);
				}
			}
			else
			{
				arr_add_data(lora_query_ask,slave_msg.buzzer_state[recv[2]-1]);
			}
			break;
		/* 0xa4 传感器数据 */
		case LR_FRAME_QUERY_DATA_VAL:
			//rt_thread_mdelay(100);
			if(recv[2] > DATA_NUM)
			{
				for(i=0;i<DATA_NUM;i++)
				{
					//lora_query_ask[11+2*i] = slave_msg.data_alarm_value[i]>>8;
					//lora_query_ask[11+2*i+1] = slave_msg.data_alarm_value[i];
					arr_add_data(lora_query_ask,slave_msg.data_value[i]>>8);
					arr_add_data(lora_query_ask,slave_msg.data_value[i]);
				}
			}
			else
			{
				arr_add_data(lora_query_ask,slave_msg.data_value[recv[2]-1]>>8);
				arr_add_data(lora_query_ask,slave_msg.data_value[recv[2]-1]);
			}
			break;
		default:
			rt_free(lora_query_ask_start);
			return ;
			break;
 }
	
	/* crc16 */
	
	uint16_t crc16 = CRC16_CCITT(&lora_query_ask_start[5],lora_query_ask-&lora_query_ask_start[5]);
	//tem1 = lora_query_ask_start[5];
	//tem2 = (lora_query_ask-&lora_query_ask_start[5]);
	
	arr_add_data(lora_query_ask,crc16>>8);
	arr_add_data(lora_query_ask,crc16);
 
	/* 帧尾 */
	arr_add_data(lora_query_ask,LR_FRAME_END_H);
	arr_add_data(lora_query_ask,LR_FRAME_END_L);
	/* 帧尾后是帧长 */
	arr_add_data(lora_query_ask,lora_query_ask-lora_query_ask_start);
	/* 有效发送帧应该去掉帧长 */
	lora_query_ask --;
	rt_mq_send(rt_lora_send_mq,(void *)&lora_query_ask,4);
}


void lora_set_cmd_parse(uint8_t *recv)
{
	uint8_t i;
	uint8_t *arr = &recv[3];
	/* 应答包 */
	uint8_t* lora_set_ask = (uint8_t*)rt_malloc(MAX_FRAME_LEN);
	uint8_t* lora_set_ask_start = lora_set_ask;
	/* 应答包头部组成 */
	arr_add_data(lora_set_ask,HOST_ADD_H);
	arr_add_data(lora_set_ask,HOST_ADD_L);
	arr_add_data(lora_set_ask,HOST_CH);
	arr_add_data(lora_set_ask,LR_FRAME_HEAD_H);
	arr_add_data(lora_set_ask,LR_FRAME_HEAD_L);
	arr_add_data(lora_set_ask,LR_FRAME_ASK_SET);
	arr_add_data(lora_set_ask,SLAVE_ADDH);
	arr_add_data(lora_set_ask,SLAVE_ADDL);
	arr_add_data(lora_set_ask,SLAVE_CH);
	arr_add_data(lora_set_ask,recv[1]);
	arr_add_data(lora_set_ask,recv[2]);
	
	/* d1 d2 d3 d4 d5 */
	switch(recv[1])
	{
		/* d1 设置从机的警报值 */
		case LR_FRAME_SET_ALARM_VAL:
			/* 设置所有 */
			if(recv[2] > DATA_NUM)
			{
				for(i=0;i<DATA_NUM;i++)
				{
					/* 设置数据到结构体 */
					slave_msg.data_alarm_value[i] = arr[i*2];
					slave_msg.data_alarm_value[i] = slave_msg.data_alarm_value[i] << 8;
					slave_msg.data_alarm_value[i]|= arr[i*2+1];
					
					/* 应答包 */
					arr_add_data(lora_set_ask,slave_msg.data_alarm_value[i]>>8);
					arr_add_data(lora_set_ask,slave_msg.data_alarm_value[i]);
				}
			}
			/* 设置某个编号 */
			else
			{
				/* 设置数据到结构体 */
				slave_msg.data_alarm_value[recv[2]-1] = arr[0];
				slave_msg.data_alarm_value[recv[2]-1] = slave_msg.data_alarm_value[recv[2]-1] << 8;
				slave_msg.data_alarm_value[recv[2]-1] |= arr[1];
				
				/* 应答包 */
				arr_add_data(lora_set_ask,slave_msg.data_alarm_value[recv[2]-1]>>8);
				arr_add_data(lora_set_ask,slave_msg.data_alarm_value[recv[2]-1]);
			}
			
			break;
		/* d2 设置从机的继电器状态 */
		case LR_FRAME_SET_RELAY_STATE:
			if(recv[2] > RELAY_NUM)
			{
				for(i=0;i<RELAY_NUM;i++)
				{
					slave_msg.relay_state[i] = arr[i];
					arr_add_data(lora_set_ask,slave_msg.relay_state[i]);
				}
			}
			else
			{
				slave_msg.relay_state[recv[2]-1] = arr[0];
				arr_add_data(lora_set_ask,slave_msg.relay_state[recv[2]-1]);
			}
			break;
		/* 设置灯的颜色 */
		case LR_FRAME_SET_LED_COLOR:
			if(recv[2] > LED_NUM)
			{
				for(i=0;i<LED_NUM;i++)
				{
					/* */
					slave_msg.led_color[i] = arr[i*3+0];
					slave_msg.led_color[i] = slave_msg.led_color[i] << 8;
					slave_msg.led_color[i]|= arr[i*3+1];
					slave_msg.led_color[i] = slave_msg.led_color[i] << 8;
					slave_msg.led_color[i]|= arr[i*3+2];
					
					/* 应答包 */
					arr_add_data(lora_set_ask,slave_msg.led_color[i]>>16);
					arr_add_data(lora_set_ask,slave_msg.led_color[i]>>8);
					arr_add_data(lora_set_ask,slave_msg.led_color[i]);
				}
			}
			else
			{
				/* */
				slave_msg.led_color[recv[2]-1] = arr[0];
				slave_msg.led_color[recv[2]-1] = slave_msg.led_color[recv[2]-1] << 8;
				slave_msg.led_color[recv[2]-1] |= arr[1];
				slave_msg.led_color[recv[2]-1] = slave_msg.led_color[recv[2]-1] << 8;
				slave_msg.led_color[recv[2]-1] |= arr[2];
				
				/* */
				arr_add_data(lora_set_ask,slave_msg.led_color[recv[2]-1]>>16);
				arr_add_data(lora_set_ask,slave_msg.led_color[recv[2]-1]>>8);
				arr_add_data(lora_set_ask,slave_msg.led_color[recv[2]-1]);
				
			}
			break;
		/* 设置蜂鸣器的状态 */
		case LR_FRAME_SET_BUZZER_STATE:
			if(recv[2] > BUZZER_NUM)
			{
				for(i=0;i<BUZZER_NUM;i++)
				{
					slave_msg.buzzer_state[i] = arr[i];
					arr_add_data(lora_set_ask,slave_msg.buzzer_state[i]);
				}
			}
			else
			{
				slave_msg.buzzer_state[recv[2]-1] = arr[0];
				arr_add_data(lora_set_ask,slave_msg.buzzer_state[recv[2]-1]);
			}
			break;
		/* 设置传感器的使能 */
		case LR_FRAME_SET_DATA_ENABLE:
			if(recv[2] > DATA_NUM)
			{
				for(i=0;i<DATA_NUM;i++)
				{
					slave_msg.data_en[i] = arr[i];
					arr_add_data(lora_set_ask,slave_msg.data_en[i]);
				}
			}
			else
			{
				slave_msg.data_en[recv[2]-1] = arr[0];
				arr_add_data(lora_set_ask,slave_msg.data_en[recv[2]-1]);
			}
			break;
		//清楚警报命令
		case LR_FRAME_SET_SLAVE_STATE:
			slave_msg.state = arr[0];
			arr_add_data(lora_set_ask,slave_msg.state);
			
		//app_monitor_off_alarm();
			//接收到清楚警报命令 启动计时器 N分钟后取消清楚模式
			if(alarm_timer != RT_NULL)
				rt_timer_start(alarm_timer);
			
			break;
			
		default:break;
	}
	
	/* crc16 */
	uint16_t crc16 = CRC16_CCITT(&lora_set_ask[5],lora_set_ask-&lora_set_ask_start[5]);
	//tem1 = lora_query_ask_start[5];
	//tem2 = (lora_query_ask-&lora_query_ask_start[5]);
	
	arr_add_data(lora_set_ask,crc16>>8);
	arr_add_data(lora_set_ask,crc16);
	//arr_add_data(lora_set_ask,0x01);
	//arr_add_data(lora_set_ask,0x01);
	/* 帧尾 */
	arr_add_data(lora_set_ask,LR_FRAME_END_H);
	arr_add_data(lora_set_ask,LR_FRAME_END_L);
	/* 帧尾后是帧长 */
	arr_add_data(lora_set_ask,lora_set_ask-lora_set_ask_start);
	/* 有效发送帧应该去掉帧长 */
	lora_set_ask --;
	rt_mq_send(rt_lora_send_mq,(void *)&lora_set_ask,4);
	
}

void app_lora_recv_data_parse(uint8_t *recv)
{
	/* 查询命令 */
	if(*recv == LR_FRAME_QUERY)
	{
		//printf("%s",recv);
		lora_query_cmd_parse(recv);
	}
	/* 设置命令 */
	else if(*recv ==LR_FRAME_SET)
	{
		//printf("%s",recv);
		lora_set_cmd_parse(recv);
	}
	/* 其他 */
	else
	{
		
	}
	
}

void app_lora_tx_thread(void *parameter)
{
	uint8_t *send = NULL;
	uint8_t len = NULL;
	while(1)
	{
		if(rt_mq_recv(rt_lora_send_mq,(void *)&send,4,RT_WAITING_FOREVER) == RT_EOK)
		{
			//printf("%s",read);
			
			rt_thread_mdelay(60+SLAVE_ADDL*200);
			
			len = *send;
			send = send - len;
			
			rt_enter_critical();
			HAL_UART_Transmit(&huart3,send,len,5000);
			rt_exit_critical();
			
			rt_free(send);
		}
		
	}
}


void app_lora_data_parse_thread(void *parameter)
{
	uint8_t *recv;
	while(1)
	{
		if(rt_mq_recv(rt_lora_recv_mq,(void *)&recv,4,RT_WAITING_FOREVER) == RT_EOK)
		{
			//printf("%s",read);
			app_lora_recv_data_parse(recv);
			rt_free(recv);
		}
	}
}

void app_lora_rx_thread(void *parameter)
{
	uint8_t c;
	uint8_t c_pre;
	uint8_t isRec = RT_FALSE;
	uint8_t *recv = RT_NULL;
	uint8_t i = 0;;
	
	while(1)
	{
		if(lora_buf_read_byte(&c,RT_WAITING_FOREVER))
		{
			if(c == LR_FRAME_HEAD_L && c_pre == LR_FRAME_HEAD_H && !isRec)
			{
					//判断为帧头
					isRec = RT_TRUE;
					i = 0;
					recv = rt_malloc(MAX_FRAME_LEN); //单位为字节
			}else if(c == LR_FRAME_END_L && c_pre == LR_FRAME_END_H && isRec)
			{
				//判断为帧尾
				isRec = RT_FALSE;
				recv[i-1] = '\0';
				i = 0;
				rt_mq_send(rt_lora_recv_mq,(void *)&recv,4);
				recv = NULL;
				//收到尾部进行数据处理
				//printf("%s",recv);
				//rt_free(recv);
			}
			else if(isRec && i < 32)
			{
            recv[i++] = c;
			
			}else
			{
          if(isRec)rt_free(recv);
          recv = NULL;
					isRec = RT_FALSE;
					i=0;
			}	
			
			/* 记录上一个c */
			c_pre = c;
		}
	}
}






void app_lora_send_data_thread(void *parameter)
{
	
	uint8_t* lora_query_ask;
	uint8_t* lora_query_ask_start;
	uint8_t i= 0;
	
	while(1)
	{
		lora_query_ask = (uint8_t*)rt_malloc(MAX_FRAME_LEN);
		lora_query_ask_start = lora_query_ask;
		
		arr_add_data(lora_query_ask,HOST_ADD_H);
		arr_add_data(lora_query_ask,HOST_ADD_L);
		arr_add_data(lora_query_ask,HOST_CH);
		arr_add_data(lora_query_ask,LR_FRAME_HEAD_H);
		arr_add_data(lora_query_ask,LR_FRAME_HEAD_L);
		arr_add_data(lora_query_ask,LR_FRAME_ASK_QUERY);
		arr_add_data(lora_query_ask,SLAVE_ADDH);
		arr_add_data(lora_query_ask,SLAVE_ADDL);
		arr_add_data(lora_query_ask,SLAVE_CH);
		arr_add_data(lora_query_ask,0xa5);
		arr_add_data(lora_query_ask,0xaf);
		
		
		for(i=0;i<DATA_NUM;i++)
		{
					//lora_query_ask[11+2*i] = slave_msg.data_alarm_value[i]>>8;
					//lora_query_ask[11+2*i+1] = slave_msg.data_alarm_value[i];
				arr_add_data(lora_query_ask,slave_msg.data_value[i]>>8);
				arr_add_data(lora_query_ask,slave_msg.data_value[i]);
	 }
		
	/* crc16 */
	arr_add_data(lora_query_ask,0x01);
	arr_add_data(lora_query_ask,0x01);
	/* 帧尾 */
	arr_add_data(lora_query_ask,LR_FRAME_END_H);
	arr_add_data(lora_query_ask,LR_FRAME_END_L);
	/* 帧尾后是帧长 */
	arr_add_data(lora_query_ask,lora_query_ask-lora_query_ask_start);
	/* 有效发送帧应该去掉帧长 */
	lora_query_ask --;
	rt_mq_send(rt_lora_send_mq,(void *)&lora_query_ask,4);
	 
		rt_thread_mdelay(3000);
	}
	
	
}



static void clear_alarm_timeout(void *parameter)
{
	
	slave_msg.state = SLAVE_STATE_NORMAL;
}






void app_lora_init(void)
{ 

		uint8_t res[10];
		lora_buffer.rd = 0;
		lora_buffer.wr = 0;
		/* 初始化信号量 */
		rt_lorabuf_sem =  rt_sem_create("lorabuf_sem", 0, RT_IPC_FLAG_FIFO);
		rt_lora_recv_mq = rt_mq_create("lora_recv_mq",4,32,RT_IPC_FLAG_FIFO);
		rt_lora_send_mq = rt_mq_create("lora_send_mq",4,32,RT_IPC_FLAG_FIFO);
	
		rt_thread_t tid1;
		rt_thread_t tid2;
		rt_thread_t tid3;
		rt_thread_t tid4;
		
		huart3.Init.BaudRate = 9600;
		if (HAL_UART_Init(&huart3) != HAL_OK)
		{
			Error_Handler();
		}
		
    lora_reg reg;
    lora_mode_config(configMode);
    rt_thread_mdelay(100);
    reg.value.ADDH = SLAVE_ADDH;
    reg.value.ADDL = SLAVE_ADDL;
    reg.value.NETID = SLAVE_NETID;
    reg.value.REG0 = 0xe2;  //0110 0011
    reg.value.REG1 = 0;
    reg.value.REG2 = SLAVE_CH;
    reg.value.REG3 = 0x40;  //定点传输

    lora_reg_config(reg);
    rt_thread_mdelay(100);
		//c1 0 7 0 1 2 e2 0 d 40
		HAL_UART_Receive(&huart3,res,10,1000);
		
		
		
    lora_mode_config(transferMode);
		__HAL_UART_ENABLE_IT(&huart3,UART_IT_RXNE);
		rt_thread_mdelay(1000);
	
		huart3.Init.BaudRate = 115200;
		if (HAL_UART_Init(&huart3) != HAL_OK)
		{
			Error_Handler();
		}
		
    tid1 = rt_thread_create("app_lora_rx_thread",
                            app_lora_rx_thread,
                            RT_NULL,
                            512,
                            5,
                            10); //lora接收处理线程
														
		tid2 = rt_thread_create("app_lora_tx_thread",
                            app_lora_tx_thread,
                            RT_NULL,
                            512,
                            5,
                            10); //lora发送处理线程														
														
		tid3 = rt_thread_create("app_lora_data_parse_thread",
                            app_lora_data_parse_thread,
                            RT_NULL,
                            512,
                            5,
                            10); //lora数据处理线程	
														

		alarm_timer =  rt_timer_create("clear alarm",                 // 软件定时器名称       
						clear_alarm_timeout,            // 软件定时器超时函数
						RT_NULL,                    		// 超时函数参数
						1000*60*1,                       // 超时时间
						RT_TIMER_FLAG_ONE_SHOT |   
						RT_TIMER_FLAG_SOFT_TIMER);  // 软件定时器模式，一次模式

    if (tid1 != RT_NULL)
        rt_thread_startup(tid1);
		
		if (tid2 != RT_NULL)
        rt_thread_startup(tid2);
		
		if (tid3 != RT_NULL)
        rt_thread_startup(tid3);
}

/* 
1 接收线程  			接收来自LoRa的帧，通过帧头帧尾处理成一个完整的帧。
2 数据处理线程   解析一个完整的帧，是设置命令还是查询命令，执行相应设置和查询。
3 发送线程       回应设置命令/查询命令
*/
