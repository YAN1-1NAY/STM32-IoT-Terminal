#ifndef __AHT30_H
#define __AHT30_H

#include "stm32f10x.h"                  // Device header
#include "Delay.h"

//初始I2C
void I2CModel_Init(void);

//起始信号
void Start(void);

//结束信号
void Stop(void);

//发送字节
void SendByte(uint8_t data);

//接收字节
uint8_t ReceiveByte(void);

//发送响应
void SendResponse(void);

//发送非应答
void SendNack(void);

//接收响应
uint8_t  ReceiveResponse(void);

//读取AHT30一次测量结果（首次调用自动完成软复位+校准）
void AHT30_Init(void);

//获取相对湿度,单位%RH
float AHT30_GetHumidity(void);

//获取温度,单位摄氏度
float AHT30_GetTemperature(void);

#endif
