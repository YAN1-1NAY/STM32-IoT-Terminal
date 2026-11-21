#include "Key.h"


void Key_Init(void){
	//开时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	
	//配置GPIO
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IPU;//上拉输入，高电平
	GPIO_InitStruct.GPIO_Pin=GPIO_Pin_1 | GPIO_Pin_11;
	
	//初始化
	GPIO_Init(GPIOB,&GPIO_InitStruct);
	
	
}

//获取哪个按钮被按下
uint8_t GetKeyNum(void){
	uint8_t num = 0; //如何不赋值，灯会不受控制
	//读取PB1和PB2的高低电平
	//PB1
	if(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_1)==Bit_RESET){
	//模拟按键第一次被按住的状态
		delay_by_ms(20);
	while(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_1)==Bit_RESET){
		//模拟按键被松开
		delay_by_ms(20);
		num=1;
	
	}

	}
	
//读取PB1和PB11的高低电平
//PB11
	if(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_11)==Bit_RESET){
	//模拟按键第一次被按住的状态
		delay_by_ms(20);
	while(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_11)==Bit_RESET){
		//模拟按键被松开
		delay_by_ms(20);
		num=2;
	
	}
	}
	return num;
}



