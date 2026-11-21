//引入头文件
#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "USART_Model.h"
#include "LED.h"

#define APP_ADDRESS 0x8002000
typedef void(*pFunction)(void);	//函数指针

//执行跳转的函数
void jumpToApp(void){
	//1.告诉CPU 跳转的程序的SP
	__set_MSP(*(uint32_t *)(APP_ADDRESS));

	//2.告诉CPU 跳转的程序的PC
	pFunction pfunc =(pFunction)*(uint32_t *)(APP_ADDRESS+4);
	pfunc();
}

int main(void){
	USART_Model_Init();
	printf("hello bootloader\n");
	delay_by_ms(3000);
	
	//失能zhong断
	__disable_fiq();
	
	//跳转到APP 里面中
	jumpToApp();
	while(1){}
	
	
	}



