//引入头文件
#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "USART_Model.h"
#include "ESP8266.h"
#include "LED.h"
#include "cJSON.h"
#include <stdlib.h>
#include "Key.h"
#include "RTC_Controller.h"
#include "AHT30.h"
#include <time.h>
#include "Timer.h"
#include "PWM.h"

/**
目标：  1.连接WIFI
		2.连接MQTT
		3.订阅主题：更新时间 PWM-灯
		4.发布温度

*/
#define DRIVER_ID "STM32-015"

time_t time_long;//1970-1-1 00:00:00:00
struct tm *time_tm;//日期时间的详细信息
char time_str[32];//格式化后的日期时间的字符串
int main(void){

	//初始化OLED 屏幕
	OLED_Init();

	//初始化串口
	USART_Model_Init();

	//初始化RTC（开启PWR/BKP时钟、使能备份域写入、启动LSE，否则收到时间戳也写不进CNT）
	RTC_Controller_Init();

	//关闭回显，连接wifi
	closeATEAndConnectWifi();

	//2.连接MQTT
	while(!ConnectMqtt());

	//初始化AHT30
	I2CModel_Init();
	//初始化定时器-TIM2
	Timer_Init();
	//初始化PWM
	PWM_Init();

	//=============每10秒采集一次温湿度，并上传到服务器	============
	while(1){
	//表示过了10秒的 标志位
		if(reportFLag){
		reportFLag=0;
		//读取一次AHT30
		AHT30_Init();
		float hum=AHT30_GetHumidity();
		float tem=AHT30_GetTemperature();
		
	//		{ "DEVICEID": "STM32-001","temp": 17,"humi": 20.01}               		
		char msg[128];
		snprintf(msg,sizeof(msg),"{\"DEVICEID\": \"%s\",\"temp\": %.2f,\"humi\": %.2f}",DRIVER_ID,tem,hum);
		Mqtt_Publish(TOPIC_SENSOR_DATA, msg);	
	}
	//====================== 处理MQTT订阅信息的标志位==================
	if(mqtt_sub_flag){
		//清楚MQTT收到新的订阅信息的标志位
		mqtt_sub_flag=0;
		processSuvInfo();
	}
	//======================显示时间===================
	time_long=RTC_GetCounter()+8*3600;
	time_tm=localtime(&time_long);

	strftime(time_str,sizeof(time_str),"%Y-%m-%d",time_tm);
	OLED_ShowString(1,1,time_str);
	
	strftime(time_str,sizeof(time_str),"%H-%M-%S",time_tm);
	OLED_ShowString(2,1,time_str);




}

}












