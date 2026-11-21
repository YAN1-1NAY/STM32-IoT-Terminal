#include "RTC_Controller.h"                  // Device header

//初始化RTC
void RTC_Controller_Init(void){
		
	//问题1： 系统复位后，对后备区寄存器和RTC 的访问被禁止，开始PWR和BKP 的时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_BKP,ENABLE);
	//使能BKP写入
	PWR_BackupAccessCmd(ENABLE);
	
	
	if(RTC_GetCounter()>0){
		//即使设置过CNT 的值，仍然要同步
		RTC_WaitForSynchro();
	}
	
	else{
	
	//这里代表CNT是没有值的，那么需要正常写入
	//1.开启LSE,32.768kHZ
	RCC_LSEConfig(RCC_LSE_ON);
	//等待LSE 开启成功，如果开启不成功，，一直等待
	while(RCC_GetFlagStatus(RCC_FLAG_LSERDY)==RESET);

	//2.选择LSE作为RTCCLK时钟源
	RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
	
	//使能RTCCLK
	RCC_RTCCLKCmd(ENABLE);

	//问题2：需要对RTC 和APB1 时钟频率不同，需要作用同步
	RTC_WaitForSynchro();
	
	//3.配置预分频和CNT计数器（同步）
	//问题4： 等待上一个任务结束
	RTC_WaitForLastTask();
	RTC_SetPrescaler(32768-1);
	RTC_WaitForLastTask();
	RTC_SetCounter(1792468400);//设置计数器，也就是当前时间的时间戳，一个可以通过网络传递
	RTC_WaitForLastTask();

	}
	//配置EXTI
	EXTI_InitTypeDef EXTI_InitStruct;
	EXTI_InitStruct.EXTI_Line=EXTI_Line17;	//根据闹钟外部中断，根据手册使用EXTI_Line17
	EXTI_InitStruct.EXTI_LineCmd=ENABLE;
	EXTI_InitStruct.EXTI_Mode=EXTI_Mode_Interrupt;
	EXTI_InitStruct.EXTI_Trigger=EXTI_Trigger_Rising;	//触发模式
	
	EXTI_Init(&EXTI_InitStruct);
	
	
	//配置NVIC
	NVIC_InitTypeDef NVIC_InitStruct;
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitStruct.NVIC_IRQChannel=RTCAlarm_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelCmd=ENABLE;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority=1;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority=1;
	NVIC_Init(&NVIC_InitStruct);
	
}

	//定义一个函数配置闹钟的值
void RTC_SetTimestamp(uint32_t ts){
	RTC_WaitForLastTask();
	RTC_SetCounter(ts);
	RTC_WaitForLastTask();
}
























