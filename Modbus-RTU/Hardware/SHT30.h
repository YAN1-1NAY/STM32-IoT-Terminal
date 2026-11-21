#ifndef __SHT30_H 
#define __SHT30_H

#include "stm32f10x.h"                  // Device header
#include "USART_Model.h"
#define MODBUS_RE_DE_PORT  GPIOA
#define MODBUS_RE_DE_PIN   GPIO_Pin_8

typedef struct{
    float temp;
    float humi;
} SHT_DATA_t;



//初始化
void SHT30_Init(void);

//发送指令
void SHT30_SendData(void);

//解析收到的数据
uint8_t SHT30_ParseData(SHT_DATA_t* shtData);

#endif
