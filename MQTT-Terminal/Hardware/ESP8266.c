#include "ESP8266.h"
#include "RTC_Controller.h"



/**
	目标：发送AT指令，判断是否成功 sendATAndWait("AT\r\n","OK",500);
*/

uint8_t sendATAndWait(char *cmd , char *match,uint32_t timeOut){
	//清空message
	USART_ClearRx();
	flag=0;
	//发送指令
	Send_String(cmd);
	
	uint32_t time=0;
	while(time<timeOut){
		//判断串口是否收到放回的值
		if(strstr(message,match)!=NULL){
			return 1;
	}
		// 如果串口收到了ERROR FALL busy,直接返回0
		if(strstr(message,"ERROR")!=NULL || 
			strstr(message,"busy")!=NULL || 
		    strstr(message,"FAIL")!=NULL){
			return 0;
		}
		time+=5;
		delay_by_ms(5);
	}
	return 0;
}

/**
	AT+CWMODE=1 设置成连接WIFI 的模式
	AT+CWJAP="YOUR_WIFI_SSID","YOUR_WIFI_PASSWORD" 连接WIFI
	AT+CWJAP? 查询当前连接上的网络情况 //CWJAP:"zhangge","e2:44:99:12:d5:12",10,-43,0,1,3,0,0
*/

void closeATEAndConnectWifi(void){
	//1.关闭回显ATE0
	sendATAndWait("ATE0\r\n","OK",500);
	
	//2.判断WIFI是否已经连接---esp8266 断电后，在连接以前的wifi 的SSID 和密码是保存的
	if(sendATAndWait("AT+CWJAP?\r\n","+CWJAP:",5000)){
		OLED_ShowString(4,1,"WIFI CONNECT   ");
		return;
	}
	else{	
	//3.如果没连接上，就在循环中一直连上为止
	while(1){
		OLED_ShowString(4,1,"WIFI CONN ...");
		sendATAndWait("AT+CWMODE=1\r\n","OK",500);
		char connectWificmd[50];
		snprintf(connectWificmd,sizeof(connectWificmd),"AT+CWJAP=\"%s\",\"%s\"",WIFI_SSID,WIFI_PASSWORD);
		if(sendATAndWait(connectWificmd,"OK",20000)){
		if(sendATAndWait("AT+CWJAP?\r\n","+CWJAP:",5000))
		{
			OLED_ShowString(4,1,"WIFI CONNECT    ");
			return;
		}
	}
	OLED_ShowString(4,1,"WIFI RECONNECT   ");
	delay_by_ms(3000);
	
	}
}


}
/*
AT+MQTTCLEAN=0     断开连接，如果之前没有连接放回ERROR 执行完AT+MQTTUSERCFG 在执行会返回OK
AT+MQTTUSERCFG=0,1,"YOUR_MQTT_CLIENT_ID","YOUR_MQTT_USER","YOUR_MQTT_PASSWORD",0,0,""
AT+MQTTCONN=0,"YOUR_MQTT_SERVER",1883,0              // 等待返回 +MQTTCONNECTED
AT+MQTTSUB=0,"esp8266_rxd",1
AT+MQTTPUB=0,"esp8266_txd","{\"TEMP\": 18}",1,0

*/

//2.连接MQTT
uint8_t ConnectMqtt(void){
	//1.断开之前的连接
	sendATAndWait("AT+MQTTCLEAN=0\r\n","OK",500);
	//2.发送客户端的名字，服务端的用户名和密码
	char msg[128];
	snprintf(msg,sizeof(msg),"AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"\r\n"
		,MQTT_CLIENT_ID,MQTT_USERNAME,MQTT_PASSWORD);
	if(!sendATAndWait(msg,"OK",2000)){
		return 0;
	}
	
	//3. 建立连接
	snprintf(msg,sizeof(msg),"AT+MQTTCONN=0,\"%s\",%d,0\r\n"
		,MQTT_BROKER_IP,MQTT_BROKER_PORT);
	
	if(!sendATAndWait(msg,"+MQTTCONNECTED:",10000)){
			return 0;
		
	}
	
	//第1、2行留给主循环显示日期和时间，连接状态放第4行避免冲突
	OLED_ShowString(4,1,"MQTT success    ");

	// 初始化MQTT 成功以后，马上订阅主题
	Mqtt_Subscribe(TOPIC_TIME_UPDATE);
	Mqtt_Subscribe(TOPIC_LED_CONTROL);
	
	return 1;





}



//3.订阅主题 AT+MQTTSUB,"esp8266_rxd,1\r\n" //放回OK
uint8_t Mqtt_Subscribe(char * topic){
	char msg[128];
	snprintf(msg,sizeof(msg),"AT+MQTTSUB=0,\"%s\",1\r\n",topic);
	if(!sendATAndWait(msg,"OK",2000)){
		return 0;
	}
	return 1;
}

//4.发布消息 AT+MQTTPUBRAW=0,"esp8266_txd",10,1,0
uint8_t Mqtt_Publish(char *topic,char* message){
	char msg[128];
	snprintf(msg,sizeof(msg),"AT+MQTTPUBRAW=0,\"%s\",%d,1,0\r\n"
		,topic,strlen(message));
	if(!sendATAndWait(msg,">",2000)){
		return 0;
	}
	if(!sendATAndWait(message,"+MQTTPUB:OK",2000)){
		return 0;
	}
	return 1;
}
/*
uint8_t extrea_json(char * rxJSON , uint32_t timeOut)
{
    uint32_t time = 0;
    while(time < timeOut)
    {
        //请求带了 Connection: close，服务器发完数据会断开连接，
        //收到 CLOSED 说明整个响应（包括嵌套的 JSON）已经全部收齐
        if(strstr(message,"CLOSED") != NULL)
        {
            char * start = strchr(message ,'{');
            //最后一个 } 才是最外层 JSON 的结尾，第一个 } 只是内层 location 对象的结束
            char * end = strrchr(message ,'}');
            if(start != NULL && end != NULL && end > start)
            {
                int len = end - start + 1;
                strncpy(rxJSON , start , len);
                rxJSON[len] = '\0';   //strncpy 不保证补结束符，必须手动加，否则 cJSON 会读到乱码
                return 1;
            }
            return 0;
        }
        time+=5;
        delay_by_ms(5);
    }
    return 0;
}
*/
uint8_t extrea_json(char * rxJSON , uint32_t timeOut)
{
    uint32_t time = 0;
    while(time < timeOut)
    {
		//1.从message 中获取左{ 和 右 }
	    char * start = strchr(mqtt_sub_msg ,'{');//从mqtt_sub_msg中找到第一次出现的位置

		char * end = strrchr(mqtt_sub_msg ,'}');
		
		//如果message 里面没有JSON 等待5ms 继续
		if(start==NULL | end==NULL)
		{
			time+=5;
			delay_by_ms(5);
		}
		else{
			int len=end-start+1;
			strncpy(rxJSON,start,len);
			return 1;
		}
    }
	
    return 0;
}


//+MQTTSUBRECV:0,"stm32/time/update/STM32-001",24,{"timestamp":1793344917}
//+MQTTSUBRECV:0,"stm32/led/control/STM32-001",18,{"led":2,"pwm":55}

//5.解析收到的订阅信息
void processSuvInfo(void){
	//判断mqtt_sub_msg 里面是否含有+MQTTSUBRECV
	if(strstr(mqtt_sub_msg,"+MQTTSUBRECV")!=NULL){
		char msg[100]={0};//初始化为全0，extrea_json里strncpy不补结束符时也能保证JSON后面是'\0'
		cJSON *root;
		cJSON *timestamp;
		cJSON *led;
		cJSON *pwm;

		//从字符串解析出JSON，超时或数据不完整直接放弃本次处理
		if(!extrea_json(msg,500)){
			return;
		}
		//判断订阅的来源
		root =cJSON_Parse(msg);
		//JSON解析失败时root为NULL，继续往下取字段会跳到无效地址导致死机
		if(root == NULL){
			//清空接收缓存，避免同一条坏消息留在缓冲里被反复解析
			USART_ITConfig(USART1,USART_IT_IDLE,DISABLE);
			memset(mqtt_sub_msg,0,BUFFER_SIZE);
			USART_ClearRx();
			USART_ITConfig(USART1,USART_IT_IDLE,ENABLE);
			return;
		}
		//3.json是时间的,修改RTC时钟
		if(strstr(mqtt_sub_msg,TOPIC_TIME_UPDATE)!=NULL){

			timestamp =cJSON_GetObjectItem(root,"timestamp");
			//字段不存在时不要访问空指针
			if(timestamp != NULL){
				//设置RTC时钟（用封装好的接口，内部前后都有RTOFF等待，直接调库函数可能因上一次写未完成而丢值）
				RTC_SetTimestamp(timestamp->valueint);
			}
		}
		else{ 
			//4.json是led灯的，修改PWM
			led =cJSON_GetObjectItem(root,"led");
			pwm =cJSON_GetObjectItem(root,"pwm");
			//任意一个字段没取到就不要访问指针，否则会跳到无效地址导致死机
			if(led != NULL && pwm != NULL){
				if(led->valueint==1){
					TIM_SetCompare1(TIM2,pwm->valueint);
				}
				else{
					TIM_SetCompare2(TIM2,pwm->valueint);
				}
			}
		}
		cJSON_Delete(root);

		//处理完成后清空接收缓存，避免同一条订阅消息被重复解析执行
		USART_ITConfig(USART1,USART_IT_IDLE,DISABLE);
		memset(mqtt_sub_msg,0,BUFFER_SIZE);
		USART_ClearRx();
		USART_ITConfig(USART1,USART_IT_IDLE,ENABLE);
	}

}










uint32_t getWeather(void)
{
	char *httpReqStr="GET /v3/weather/now.json?key=S1Iqtc8x85NXDxIdh&location=beijing&language=en&unit=c HTTP/1.1\r\n"
					 "Host: api.seniverse.com\r\n"
					 "Connection: close\r\n\r\n";
	char *cipStartCmd="AT+CIPSTART=\"TCP\",\"api.seniverse.com\",80\r\n";
	//1.建立单连接AT+CIPMUX=0
	//模块里如果留着上一次的连接，这条会返回ERROR，所以不拿它当失败条件，交给下面的CIPSTART处理
	sendATAndWait("AT+CIPMUX=0\r\n","OK",5000);
	//2.连接心知天气 AT+CIPSTART="TCP","api.seniverse.com",80
	if(!sendATAndWait(cipStartCmd,"OK",5000))
	{
		//可能还连着上一次的连接，先断开再重连
		sendATAndWait("AT+CIPCLOSE\r\n","OK",1000);
		delay_by_ms(1000);
		if(!sendATAndWait(cipStartCmd,"OK",5000))
		{
			OLED_ShowString(4,1,"CIPSTART FAIL   ");
			return 0;
		}
	}
	//3.发送请求的长度 AT+CIPSEND=139
	char msg[20];
	snprintf(msg,sizeof(msg),"AT+CIPSEND=%d\r\n",strlen(httpReqStr));
	
	if(!sendATAndWait(msg,">",5000)){
		OLED_ShowString(4,1,"CIPSEND FAIL    ");
		return 0;
	}
	
	//4.发送get请求
	Send_String(httpReqStr);
	//5.获取网站响应回来的JSON  等待返回 SEND OK，然后等待接收数据 +IPD, ...，最后连接关闭 CLOSED
	char jsonStr[512];
	
	if(extrea_json(jsonStr,20000))
	{
		//6.解析JSON 获取天气
		cJSON *root=cJSON_Parse(jsonStr);
		if(root == NULL)
		{
			return 0;
		}
		cJSON *results=cJSON_GetObjectItem(root,"results");
		cJSON *result=cJSON_GetArrayItem(results,0);
		
		cJSON *now=cJSON_GetObjectItem(result,"now");
		cJSON *text=cJSON_GetObjectItem(now,"text");
		cJSON *temperature=cJSON_GetObjectItem(now,"temperature");
		//任意一层没取到就不要访问指针，否则会跳到无效地址导致死机
		if(text == NULL || temperature == NULL)
		{
			cJSON_Delete(root);
			return 0;
		}
		OLED_ShowString(3,1,text->valuestring);
		OLED_ShowString(2,1,temperature->valuestring);
		cJSON_Delete(root);
		return 1;
	}
	else{
		//等不到 +IPD 数据，或者数据和 CLOSED 一起来了
		OLED_ShowString(4,1,"NO IPD          ");
		return 0;
	}
	
	
}





















