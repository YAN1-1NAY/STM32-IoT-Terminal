#include "Timer.h"

uint16_t reportFLag=0;
uint8_t  secondCount=0;
//初始化定时器
void Timer_Init(void){
	//1.开时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3,ENABLE);
	
	//2.配置时钟来源，系统内部时钟，72MHZ
	TIM_InternalClockConfig(TIM3);
	
	//3.配置定时器2的时基单元
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
	TIM_TimeBaseInitStruct.TIM_ClockDivision=TIM_CKD_DIV1;//系统时钟到达时基单元后是72MHZ,预先不做分频
	TIM_TimeBaseInitStruct.TIM_CounterMode=TIM_CounterMode_Up;//向上计数，也可以向下计数
	//现在要产生1HZ<==>1s一次中断，freq=72M/(PSC+1)/(ARR+1)=1HZ
	TIM_TimeBaseInitStruct.TIM_Period=10000-1;//ARR,自动重装载寄存器
	TIM_TimeBaseInitStruct.TIM_Prescaler=7200-1;//PSC,预分频器
	TIM_TimeBaseInitStruct.TIM_RepetitionCounter=0x00;//高级定时器使用
	
	TIM_TimeBaseInit(TIM3,&TIM_TimeBaseInitStruct);
	
	//防御性编程，它确保定时器初始化完成后不会立即触发一次虚假的更新中断
	/*
		作用是清除定时器的更新事件标志位（UIF-Update Interrupt Flag）
		这个标志位在以下情况会被硬件置位
		计数器溢出（从ARR回到0）
		或者初始化时，自动重载寄存器（ARR）被影子装载后
		注意：TIM_ClearFlag 只清除状态标志位（SR）,不影响中断使能
		而TIM_ClearITPendingBit() 是专门清除中断pending位的（在NVIC层面）
	*/
	
	
	//清除标志位
	TIM_ClearFlag(TIM3,TIM_FLAG_Update);
	
	
	//配置定时器中断
	//TIM_IT_Updata: 表示更新中断，将来走中断函数
	TIM_ITConfig(TIM3,TIM_IT_Update,ENABLE);
	//配置NVIC
	NVIC_InitTypeDef NVIC_InitStruct;
	NVIC_InitStruct.NVIC_IRQChannel=TIM3_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelCmd=ENABLE;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority=1;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority=1;
	NVIC_Init(&NVIC_InitStruct);
	//启动定时器3，使能定时器3
	TIM_Cmd(TIM3,ENABLE);
}



//指定TIM3的中断函数
void TIM3_IRQHandler(void){

	if(TIM_GetITStatus(TIM3,TIM_IT_Update)==SET){
		
		TIM_ClearITPendingBit(TIM3,TIM_IT_Update);
		secondCount++;
		if(secondCount>=REPORT_INTERVAL_S){
			secondCount=0;
			reportFLag=1;
		
		}
	}



}





























