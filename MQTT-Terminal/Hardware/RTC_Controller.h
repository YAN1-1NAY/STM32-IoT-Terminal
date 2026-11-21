#ifndef __RTC_CONTROLLER_H 
#define __RTC_CONTROLLER_H

#include "stm32f10x.h"                  // Device header

void RTC_Controller_Init(void);


//定义一个函数配置闹钟的值
void RTC_SetTimestamp(uint32_t ts);


#endif
