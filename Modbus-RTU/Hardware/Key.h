#ifndef __KEY_H 
#define __KEY_H

#include "stm32f10x.h"                  // Device header
#include "Delay.h"

void Key_Init(void);

//获取哪个按钮被按下
uint8_t GetKeyNum(void);
	
#endif
