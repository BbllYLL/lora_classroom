#ifndef __APP_LORA_H
#define __APP_LORA_H

#ifdef __cplusplus
extern "C" {
#endif
	
#include "myconfig.h"

 #define bufMax 128
 typedef struct _buffer
 {
     uint8_t buffer[bufMax];
     int32_t rd;
     int32_t wr;
 }sbuffer;



/* 通过改变M0 M1的引脚即可配置lora */
 enum lora_mode
{
	transferMode=0,
	worMode=1,
	configMode=2,
	sleepMode=3
};


/* lora模块寄存器结构体 */
typedef union{
	struct{
		rt_uint8_t ADDH ;
		rt_uint8_t ADDL ;
		rt_uint8_t NETID ;
		rt_uint8_t REG0 ;
		rt_uint8_t REG1 ;
		rt_uint8_t REG2 ;
		rt_uint8_t REG3 ;
		rt_uint8_t CRYPT_H ;
		rt_uint8_t CRYPT_L ;
	}value;
	rt_uint8_t word[9];
}lora_reg;




uint8_t lora_send(uint8_t *msg,uint32_t len);

void app_lora_init(void);
	
	
	
	
#ifdef __cplusplus
}
#endif


#endif /* __APP_LORA_H */