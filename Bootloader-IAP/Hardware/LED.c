#include "LED.h"
#include "stm32f10x.h"                  // Device header

//初始化LED
void LED_Init(void){
	//开时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	
	//配置GPIO
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_Out_PP;
	GPIO_InitStruct.GPIO_Pin=GPIO_Pin_0 | GPIO_Pin_1;
	GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
	
	//初始化
	GPIO_Init(GPIOA,&GPIO_InitStruct);
}
//LED1亮
void LED1_On(void){
	GPIO_SetBits(GPIOA,GPIO_Pin_0);
}

//LED1不亮
void LED1_Off(void){
	GPIO_ResetBits(GPIOA,GPIO_Pin_0);

}

//LED1切换
void LED1_Turn(void){
	//首先读取引脚的电平
	uint8_t data =GPIO_ReadOutputDataBit(GPIOA,GPIO_Pin_0);
	if(data==Bit_SET){
//	//高电平，引脚输出低电平
//		GPIO_ResetBits(GPIOA,GPIO_Pin_0);
		LED1_Off();
	}
	else{
//		//低电平，引脚输出高电平
//		GPIO_SetBits(GPIOA,GPIO_Pin_0);
		LED1_On();
	}	

}

//=======================LED 灯2======================
//LED2亮
void LED2_On(void){
	GPIO_SetBits(GPIOA,GPIO_Pin_1);
}

//LED2不亮
void LED2_Off(void){
	GPIO_ResetBits(GPIOA,GPIO_Pin_1);
}
//LED2切换
void LED2_Turn(void){
	//首先读取引脚的电平
	uint8_t data =GPIO_ReadOutputDataBit(GPIOA,GPIO_Pin_1);
	if(data==Bit_SET){
	//高电平，引脚输出低电平
		GPIO_ResetBits(GPIOA,GPIO_Pin_1);
	}
	else{
		//低电平，引脚输出高电平
		GPIO_SetBits(GPIOA,GPIO_Pin_1);
	}	

}



