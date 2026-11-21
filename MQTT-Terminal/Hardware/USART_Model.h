#ifndef __USART_MODEL_H 
#define __USART_MODEL_H

#include "stm32f10x.h"                  // Device header
#include <string.h>
#include <stdio.h>
#include "Delay.h"

#define BUFFER_SIZE 1024
//DMA 环形缓冲（USART1 收到的数据由 DMA 自动搬到这里，两个模块共用）
extern char DMA_Buffer[BUFFER_SIZE];
//USART_Model 自己的 DMA 搬运下标
extern uint16_t lastPosition;

//定义字符数组
extern char message[BUFFER_SIZE];

//定义状态表示
extern uint8_t flag;

//message 中已经累计收到的字节数
extern uint16_t rxIndex;

//初始化DMA 的函数，使用DMA 来转运USART 的数据寄存器中的数据
void USART_DMA_Init(void);

//初始化USART
void USART_Model_Init(void);

//发送字节
void Send_Byte(uint8_t data,uint32_t timeOut);

//发送数组
void Send_Array(uint8_t *arr,uint16_t length);

//定义一个MQTT 收到数据的容器
extern char mqtt_sub_msg[BUFFER_SIZE];
extern volatile uint8_t mqtt_sub_flag; //mqtt收到订阅数据的标志

//发送字符串
void Send_String(char *str);

//清空接收到的串口数据（发送新AT指令前调用）
void USART_ClearRx(void);

#endif
