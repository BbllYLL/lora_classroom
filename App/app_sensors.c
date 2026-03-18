#include "app_sensors.h"

uint32_t ad_value[8];
extern ADC_HandleTypeDef hadc1;

void app_sensors_adc_init()
{
	HAL_ADC_Start_DMA(&hadc1,(uint32_t*)&ad_value,6);
}



void tim2_delay_us(uint32_t us)
{
	
	rt_enter_critical();

	uint16_t i = 0;
	
    uint16_t  differ = 0xffff-us-5;
    //设置定时器2的技术初始值
  __HAL_TIM_SetCounter(&htim2,differ);
  //开启定时器
  HAL_TIM_Base_Start(&htim2);
 
  while( differ<0xffff-5 && i<1100)
    {
			i++;
        differ = __HAL_TIM_GetCounter(&htim2);
			
			
    };
 //关闭定时器
  HAL_TIM_Base_Stop(&htim2);
		
	rt_exit_critical();
}

void tim2_delay_ms(uint16_t nms)
{
    uint32_t i;
    for(i=0;i<nms;i++) tim2_delay_us(1000);
}


#define DHT11_OUT(x)		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, x)
#define DHT11_DQ_IN     HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_7)

void DHT11_IO_OUT(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

void DHT11_IO_IN(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	
}

/*-------------------------------------------------*/
/*函数名：等待DHT11的回应                          */
/*参  数：无                                       */
/*返回值：1错误 0正确                              */
/*-------------------------------------------------*/ 
char DHT11_Check(void) 	   
{   
	char timeout;                            //定义一个变量用于超时判断  
	
	timeout = 0;                             //超时变量清零    
	DHT11_IO_IN();                           //IO设置输入模式
    while((DHT11_DQ_IN == 1) && (timeout < 70))//DHT11会拉低40~50us,我们等待70us超时时间	
	{	 
		timeout++;                           //超时变量+1
		tim2_delay_us(1);                       	 //延时1us
	} 
	if(timeout >= 70)return 1;               //如果timeout>=70,说明是因为超时退出的while循环，返回1表示错误
	else timeout = 0;                        //反之，说明是因为等到了DHT11拉低IO，退出的while循环，正确并清零timeout
    while((DHT11_DQ_IN == 0) && (timeout < 70))//DHT11拉低后会再次拉高40~50us,,我们等待70us超时时间	
	{ 		
		timeout++;                           //超时变量+1
		tim2_delay_us(1);                          
	}
	if(timeout >= 70)return 2;               //如果timeout>=70,说明是因为超时退出的while循环，返回2表示错误  
	return 0;                                //反之正确，返回0
}

/*-------------------------------------------------*/
/*函数名：复位DHT11                                */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/  
void DHT11_Rst(void)	   
{                 
  DHT11_IO_OUT(); 	//设置IO输出模式
  DHT11_OUT(0); 	//拉低IO
  tim2_delay_ms(30);     //拉低至少18ms，我们拉低30
  DHT11_OUT(1); 	//拉高IO
  tim2_delay_us(30);     //主机拉高20~40us，我们拉高30us
}


/*-------------------------------------------------*/
/*函数名：读取一个位                               */
/*参  数：无                                       */
/*返回值：1或0                                     */
/*-------------------------------------------------*/ 
char DHT11_Read_Bit(void) 			 
{
 	char timeout;                          	   //定义一个变量用于超时判断  
	
	timeout = 0;                               //清零timeout	
	while((DHT11_DQ_IN == 1) && (timeout < 40))//每一位数据开始，是12~14us的低电平，我们等40us
	{   
		timeout++;                             //超时变量+1
		tim2_delay_us(1);                            
	}
	timeout = 0;                               //清零timeout	
	while((DHT11_DQ_IN == 0) && (timeout < 60))//接下来，DHT11会拉高IO，根据拉高的时间判断是0或1，我们等60us
	{  
		timeout++;                             //超时变量+1
		tim2_delay_us(1);                            
	}
	tim2_delay_us(35);                               
	if(DHT11_DQ_IN)return 1;                   //如果延时后，是高电平，那么本位接收的是1，返回1
	else return 0;		                       //反之延时后，是低电平，那么本位接收的是0，返回0
}

/*-------------------------------------------------*/
/*函数名：读取一个字节                              */
/*参  数：无                                       */
/*返回值：数据                                      */
/*-------------------------------------------------*/ 
char DHT11_Read_Byte(void)    
{        
    char i;                       			  //定义一个变量用于for循环  
	char dat;                              	  //定义一个变量用于保存数据 
	dat = 0;	                        	  //清除保存数据的变量
	for (i = 0; i < 8; i++){              	  //一个字节8位，循环8次	
   		dat <<= 1;                    		  //左移一位，腾出空位    
	    dat |= DHT11_Read_Bit();      		  //读取一位数据
    }						    
    return dat;                   			  //返回一个字节的数据
}

/*-------------------------------------------------*/
/*函数名：读取一次数据温湿度                       */
/*参  数：temp:温度值                              */
/*参  数：humi:湿度值                              */
/*返回值：1错误 0正确                              */
/*-------------------------------------------------*/ 
char buf[5];
char dht11_read_data(char *temp, char *humi)    
{        
                              //一次完整的数据有5个字节，定义一个缓冲区
	
	char i;                                   //定义一个变量用于for循环  
	DHT11_Rst();                              //复位DHT11	
	if(DHT11_Check() == 0)				      //判断DHT11回复状态=0的话，表示正确，进入if
	{
		for(i = 0; i < 5; i++){               //一次完整的数据有5个字节，循环5次		
			buf[i] = DHT11_Read_Byte();       //每次读取一个字节
		}
		if((buf[0] + buf[1] + buf[2] + buf[3]) == buf[4])//判断数据校验，前4个字节相加应该等于第5个字节，正确的话，进入if	
		{     
			//printf("%d\r\n",buf[0]); 	//数据
			//printf("%d\r\n",buf[1]);
			//printf("%d\r\n",buf[2]);	//数据
			//printf("%d\r\n",buf[3]);
			//printf("%d\r\n",buf[4]);
			temp[0] = buf[2];
			temp[1] = buf[3];
			
			humi[0] = buf[0];
			humi[1] = buf[1];
			
//			*temp =0x00;
//			*temp = buf[2];
//			*temp = (*temp)<<8;
//			*temp = *temp | (buf[3]*10);
//			
//			*humi =0x00;
//			*humi = buf[0];
//			*humi = (*humi)<<8;
//			*humi = *humi | (buf[1]*10);
		}else return 1;                       //反之，数据校验错误，直接返回1
	}else return 2;                           //反之，如果DHT11回复状态=1的话，表示错误，进入else，直接返回2
	
	return 0;	                              //读取正确返回0    
}  

/*-------------------------------------------------*/
/*函数名：初始化DHT11                              */
/*参  数：无                                       */
/*返回值：1错误 0正确                              */
/*-------------------------------------------------*/    	 
char dht11_init(void)
{

	GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	return DHT11_Check();                                 //返回DHT11的回复状态
}



void app_sensors_aht20_init()
{

	
}


float Temperature;float Humidity;
uint8_t readBuffer[6];
void sensors_aht20_to_slave()//读取温湿度的函数更新到slave msg
{
		

		/* 整数部分的整数和小数 */
		uint16_t hdata = 0;
		float hdata_f = 0.0;	
		uint16_t tdata = 0;
		float tdata_f = 0.0;
		
		char humi[2];
		char temp[2];
		dht11_read_data(temp,humi);

		hdata = humi[0]; //先得到整数部分
		hdata_f = humi[1];;
		hdata = hdata << 8;
		hdata = hdata | (uint16_t)hdata_f;
		ad_value[7] = hdata;
		
		
		tdata = (uint16_t)temp[0]; //先得到整数部分
		tdata_f = temp[1];
		tdata = tdata << 8;
		tdata = tdata | (uint16_t)tdata_f;
		ad_value[6] = tdata;


}


void sensors_adc_to_slave()
{
	static uint8_t i;
	
	for(i=0;i<DATA_NUM;i++)
	{
		if(slave_msg.data_en[i] == SWITCH_ON)
		{
			slave_msg.data_value[i] = ad_value[i];
		}else
		{
			slave_msg.data_value[i] = 0x00;
		}
		
		
	}

}


void app_sensors_to_slave_thread(void *parameter)
{
	

	while(1)
	{	
		sensors_aht20_to_slave();
		sensors_adc_to_slave();
		
		rt_thread_mdelay(800);
	}
}

void app_sensors_init(void)
{
	
	/* AD传感器初始化 */
	app_sensors_adc_init();
	/* 温湿度传感器初始化 */
	app_sensors_aht20_init();
	
	dht11_init();
	
	rt_thread_t tid1;
	tid1 = rt_thread_create("app_sensors_to_slave_thread",
                            app_sensors_to_slave_thread,
                            RT_NULL,
                            512,
                            5,
                            10); //传感器数据更新到slave_msg
	
	if (tid1 != RT_NULL)
        rt_thread_startup(tid1);
	
}


/* 
1 读取传感器和温湿度的数据，更新到slave_msg信息结构体中 

*/


