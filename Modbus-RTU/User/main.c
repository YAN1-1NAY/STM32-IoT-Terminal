//引入头文件
#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "USART_Model.h"
#include "SHT30.h"

//等待一帧数据接收完成（flag由IDLE中断置1），最长等待timeOut毫秒
void timeOutFunction(uint16_t timeOut){
	uint16_t time=0;
	while(flag==0 && time< timeOut)
	{
		time++;
		delay_by_ms(1);
	}
}

SHT_DATA_t sht30;

int main(void){
	//初始化OLED
	OLED_Init();
	//初始化SHT30（内部已完成USART1、DMA接收、IDLE中断和PA8方向脚初始化）
	SHT30_Init();

	char disPlayBuf[16];

	//先显示固定标签
	OLED_Clear();
	OLED_ShowString(1,1,"T:");
	OLED_ShowString(2,1,"H:");

	while(1){
		//1.发送Modbus查询指令（发完自动切回接收模式）
		SHT30_SendData();
		//2.等待IDLE中断把一帧数据搬进message并置flag，最长200ms
		timeOutFunction(200);

		//3.收到完整一帧后解析并显示
		if(flag==1){
			flag=0;
			if(SHT30_ParseData(&sht30)){
				snprintf(disPlayBuf,sizeof(disPlayBuf),"%.1f   ",sht30.temp);
				OLED_ShowString(1,3,disPlayBuf);
				snprintf(disPlayBuf,sizeof(disPlayBuf),"%.1f   ",sht30.humi);
				OLED_ShowString(2,3,disPlayBuf);
			}
		}

		//采样间隔
		delay_by_ms(300);
	}
}
