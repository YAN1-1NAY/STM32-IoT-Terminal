#ifndef __Timer_H 
#define __Timer_H

#include "stm32f10x.h"                  // Device header
#define REPORT_INTERVAL_S 10
//初始化定时器
void Timer_Init(void);

extern uint16_t reportFLag;

#endif
