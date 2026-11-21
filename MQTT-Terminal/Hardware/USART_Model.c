#include "USART_Model.h"   

//定义环形缓冲的数组
char DMA_Buffer[BUFFER_SIZE];
//定义下一次搬运的数组的开始位置的下标
uint16_t lastPosition=0;

//定义一个MQTT 收到数据的容器
char mqtt_sub_msg[BUFFER_SIZE];
volatile uint8_t mqtt_sub_flag=0; //mqtt收到订阅数据的标志


//初始化DMA 的函数，使用DMA 来转运USART 的数据寄存器中的数据
void USART1_DMA_Init(void){
	//开时钟
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1,ENABLE);
	
	//配置DMA
	DMA_InitTypeDef DMA_InitStruct;
	
	//============外设================
	DMA_InitStruct.DMA_PeripheralBaseAddr=(uint32_t)&USART1->DR;	//USART 数据寄存器的地址
	DMA_InitStruct.DMA_PeripheralDataSize=DMA_PeripheralDataSize_Byte;	//数据项的大小，字节
	DMA_InitStruct.DMA_PeripheralInc=DMA_PeripheralInc_Disable;	//外设的地址不是自动递增
	
	//==========存储器================
	DMA_InitStruct.DMA_MemoryBaseAddr=(uint32_t)DMA_Buffer;
	DMA_InitStruct.DMA_MemoryDataSize=DMA_MemoryDataSize_Byte;	//数据项大小，字节(8bit) 字（32bit）半字（16bit）
	DMA_InitStruct.DMA_MemoryInc=DMA_MemoryInc_Enable;	//数组中元素的地址是连续
	
	//=========其他属性===============
	DMA_InitStruct.DMA_BufferSize=BUFFER_SIZE;//数据长度
	DMA_InitStruct.DMA_DIR=DMA_DIR_PeripheralSRC;	//方向，外设是源，USART1->DR ===>数组
	DMA_InitStruct.DMA_M2M=DMA_M2M_Disable;		//存储器到存储器，DMA_M2M_Disable 表示不是存储器到存储器	
	DMA_InitStruct.DMA_Mode=DMA_Mode_Circular;	//循环模式，每次计完，不会恢复成原始值，再计数器当前值的基础上继续向下计数
	DMA_InitStruct.DMA_Priority=DMA_Priority_Medium;//优先级
	
	//根据手册10.3.7,得知 使用DMA1 的通道5
	DMA_Init(DMA1_Channel5,&DMA_InitStruct);
	
	//使能DMA
	DMA_Cmd(DMA1_Channel5,ENABLE);



}





//初始化USART
void USART_Model_Init(void){
	//开时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);
	
	//配置GPIO
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_AF_PP;	//复用推挽输出
	GPIO_InitStruct.GPIO_Pin=GPIO_Pin_9 | GPIO_Pin_2;
	GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IPU;	//浮空或者上拉
	GPIO_InitStruct.GPIO_Pin=GPIO_Pin_10 | GPIO_Pin_3;
	GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	
	//配置USART 起始位 1 + 数据位 8 + 校验位无+停止位1位
	USART_InitTypeDef USART_InitStruct;
	USART_InitStruct.USART_BaudRate=115200;	//波特率
	USART_InitStruct.USART_HardwareFlowControl=USART_HardwareFlowControl_None;	//无流量控制
	USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
	USART_InitStruct.USART_Parity=USART_Parity_No;	//无校验位
	USART_InitStruct.USART_StopBits=USART_StopBits_1;	//停止位是1
	USART_InitStruct.USART_WordLength=USART_WordLength_8b;	//数据长度
	USART_Init(USART1,&USART_InitStruct);
	
	//初始化DMA 
	USART1_DMA_Init();
	//USART 请求DMA转运，USART_DMAReq_RX 接收数据
	USART_DMACmd(USART1,USART_DMAReq_Rx,ENABLE);
	
	//配置IDLE 中断，IDLE 空闲中断
	USART_ITConfig(USART1,USART_IT_IDLE,ENABLE);
	
	//配置NVIC
	NVIC_InitTypeDef NVIC_InitStruct;
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitStruct.NVIC_IRQChannel=USART1_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelCmd=ENABLE;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority=1;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority=1;
	NVIC_Init(&NVIC_InitStruct);
	
	//使能USART
	USART_Cmd(USART1,ENABLE);
}

//发送字节,timeOut表示超时时间
void Send_Byte(uint8_t data,uint32_t timeOut){
	USART_SendData(USART1,data);
	uint32_t time=0;
	
	//TXE 如果为0,表示数据尚未发送到移位寄存器，表示数据没有发出去
	while(USART_GetFlagStatus(USART1,USART_FLAG_TXE)==RESET){
		if(time<timeOut){
			//没有超时，正常继续发送数据
			time+=5;
			delay_by_ms(5);
		}
		else {
		//超时
		break;
		}
	}
	
}


//发送数组
void Send_Array(uint8_t *arr,uint16_t length){
	for(uint16_t i=0;i<length;i++){
		Send_Byte(arr[i],100);
	}
}

//发送字符串
void Send_String(char *str){
	while(*str!='\0'){
		Send_Byte(*str++,100);
	}

}



//覆盖fputc 函数
int fputc(int ch ,FILE *fp){
	Send_Byte(ch,100);
	return ch;
}


//定义字符数组
char message[BUFFER_SIZE]={0};
//定义状态表示
uint8_t flag=0;
//message 中已经累计收到的字节数
uint16_t rxIndex=0;

//清空接收内容：先关 IDLE 中断，避免清空过程中又有数据写进来
void USART_ClearRx(void){
	USART_ITConfig(USART1,USART_IT_IDLE,DISABLE);
	memset(message,0,sizeof(message));
	rxIndex=0;
	USART_ITConfig(USART1,USART_IT_IDLE,ENABLE);
}

void handleDate(void){
	//获取DMA当前写位置，必须做%环形回绕！
	//如果DMA计数器刚好到0（重装前瞬间），(200-0)%200=0，确保不会出现200这种越界值
	uint16_t currWritePos = (BUFFER_SIZE - DMA_GetCurrDataCounter(DMA1_Channel5)) % BUFFER_SIZE;

	//如果没有新数据，直接返回
	if(currWritePos == lastPosition){
		return;
	}

	//循环搬运数据，直到到达当前DMA写位置
	while(lastPosition != currWritePos){
		char ch = DMA_Buffer[lastPosition++];
		if(lastPosition >= BUFFER_SIZE){
			lastPosition = 0;
		}

		//过滤 \r \n 等控制字符，防止OLED_ShowChar越界访问字库数组
		if(ch == '\r' || ch == '\n'){
			continue;
		}
		//追加到 message 末尾，不能每次都清空，否则被拆成多个 +IPD 包的数据会丢失
		if(rxIndex < sizeof(message) - 1){
			message[rxIndex++] = ch;
			message[rxIndex] = '\0';
		}
	}

	//通知主循环，数据已就绪
	flag = 1;
	
	
	//从message 中解析出MQTT 订阅的数据 +MQTTSUBRECV:0,"stm32/led/control/STM32-001",18,{"led":2,"pwm":55}
	if(strstr(message,"+MQTTSUBRECV")!=NULL){
		strncpy(mqtt_sub_msg,message,BUFFER_SIZE-1);
		//mqtt_sub_msg[BUFFER_SIZE-1] ='\0';
		mqtt_sub_flag=1;
	}



}


void USART1_IRQHandler(void){
	if(USART_GetITStatus(USART1,USART_IT_IDLE)==SET){
		USART_ClearITPendingBit(USART1,USART_IT_IDLE);	
		uint32_t temp;
		temp=(uint32_t)USART1->SR;
		temp=(uint32_t)USART1->DR;
		(void)temp;

		//定义一个函数用来将DMA_Buffer 环形缓冲数组中的lastPosition 位置中间的元素搬到message 中
		handleDate();
		
		//清除空闲中断标志位
		USART_ClearITPendingBit(USART1,USART_IT_RXNE);
	
	}
}















/*
void USART1_IRQHandler(void){
	if(USART_GetITStatus(USART1,USART_IT_IDLE)==SET){
		USART_ClearITPendingBit(USART1,USART_IT_IDLE);	
		uint32_t temp;
		temp=(uint32_t)USART1->SR;
		temp=(uint32_t)USART1->DR;
		(void)temp;
		//=================给数组最后位置设置结束符=========
		//获取DMA 计数器的递减的值，BUFFERSIZE-cnt 的值，就是字符串结束的位置
		//DMA_GetCurrDataCounter----获取DMA 计数器的值
		uint16_t dmaCurrCnt =DMA_GetCurrDataCounter(DMA1_Channel5);
		//message 中BUFFERSIZE-dmaCurrCnt的位置设置为\0
		message[BUFFER_SIZE-dmaCurrCnt]='\0';
		flag=1;		//通知主循环数据已就绪
		//恢复DMA 的计数器的值为原始值，DMA_SetCurrDataCounter----设置当前的计数器的值
		DMA_SetCurrDataCounter(DMA1_Channel5,BUFFER_SIZE);
		USART_ClearITPendingBit(USART1,USART_IT_RXNE);
	
	}
}
	
*/	
/*
//指定中断函数
void USART1_IRQHandler(void){
	//定义数组的小标，局部变量是放栈中，静态局部变量是放在数据段中，函数执行完不会自动释放
	static uint8_t index=0;
	if(USART_GetITStatus(USART1,USART_IT_RXNE)==SET){
		uint8_t data =USART_ReceiveData(USART1);
		message[index++]=data;
		USART_ClearITPendingBit(USART1,USART_IT_RXNE);
	}
	else if(USART_GetITStatus(USART1,USART_IT_IDLE)==SET){
		USART_ClearITPendingBit(USART1,USART_IT_IDLE);	
		//在数组最后位置存放一个结束符\0
		message[index]='\0';
		//index 恢复成0
		index=0;
		//flag 设置成1
		flag=1;

		uint32_t temp;
		temp=(uint32_t)USART1->SR;
		temp=(uint32_t)USART1->DR;
		
		(void)temp;
		
		
		
	}

}


*/

































