#ifndef __ESP8266_H
#define __ESP8266_H

#include "stm32f10x.h"                  // Device header
#include <string.h>
#include <stdio.h>
#include "Delay.h"
#include <string.h>
#include "USART_Model.h"
#include "OLED.h"
#include "cJSON.h"

#define WIFI_SSID		"YOUR_WIFI_SSID"
#define WIFI_PASSWORD	"YOUR_WIFI_PASSWORD"



//1.连接WIFI
void closeATEAndConnectWifi(void);


//把温湿度和时间上传到服务器
uint8_t uploadEnvData(float temperature, float humidity, uint32_t timestamp);


// MQTT配置
#define MQTT_BROKER_IP      "YOUR_MQTT_SERVER"
#define MQTT_BROKER_PORT    1883
#define MQTT_CLIENT_ID      "YOUR_MQTT_CLIENT_ID"
#define MQTT_USERNAME       "YOUR_MQTT_USER"
#define MQTT_PASSWORD       "YOUR_MQTT_PASSWORD"

// MQTT主题定义
#define TOPIC_TIME_UPDATE   "stm32/time/update/STM32-015"   //订阅更新单片机时间{"timestamp" : 1712341234}
#define TOPIC_LED_CONTROL   "stm32/led/control/STM32-015"   //订阅控制单片机LED灯{"led":1 , "pwm":70}
#define TOPIC_SENSOR_DATA   "stm32/sensor/aht30"  //发布温湿度的信息

//2.连接MQTT
uint8_t ConnectMqtt(void);

//3.订阅主题
uint8_t Mqtt_Subscribe(char * topic);

//4.发布消息
uint8_t Mqtt_Publish(char *topic,char* message);

//5.解析收到的订阅信息
void processSuvInfo(void);

#endif
