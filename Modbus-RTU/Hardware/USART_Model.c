#include "USART_Model.h"

//定义字符数组
char message[BUFFER_SIZE]={0};
//定义状态表示
uint8_t flag=0;

//定义环形缓冲的数组
char DMA_Buffer[BUFFER_SIZE];
//记录下一次搬运的数组开始位置的下标
uint16_t lastPosition=0;


//初始化DMA 的函数，使用DMA 来转运USART 的数据寄存器中的数据
void USART_DMA_Init(void){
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
	DMA_InitStruct.DMA_MemoryDataSize=DMA_MemoryDataSize_Byte;	//数据项大小，字节(8bit)
	DMA_InitStruct.DMA_MemoryInc=DMA_MemoryInc_Enable;	//数组中元素的地址是连续

	//=========其他属性===============
	DMA_InitStruct.DMA_BufferSize=BUFFER_SIZE;	//数据长度
	DMA_InitStruct.DMA_DIR=DMA_DIR_PeripheralSRC;	//方向，外设是源，USART1->DR ===>数组
	DMA_InitStruct.DMA_M2M=DMA_M2M_Disable;		//非存储器到存储器
	DMA_InitStruct.DMA_Mode=DMA_Mode_Circular;	//循环模式
	DMA_InitStruct.DMA_Priority=DMA_Priority_Medium;	//优先级

	//根据手册10.3.7，使用DMA1 的通道5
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
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_AF_PP;	//复用推挽输出 PA9(TX)
	GPIO_InitStruct.GPIO_Pin=GPIO_Pin_9;
	GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStruct);

	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IPU;	//上拉输入 PA10(RX)
	GPIO_InitStruct.GPIO_Pin=GPIO_Pin_10;
	GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStruct);

	//配置USART 起始位1 + 数据位8 + 无校验位 + 停止位1位
	USART_InitTypeDef USART_InitStruct;
	USART_InitStruct.USART_BaudRate=9600;	//波特率
	USART_InitStruct.USART_HardwareFlowControl=USART_HardwareFlowControl_None;	//无流量控制
	USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;	//收发模式
	USART_InitStruct.USART_Parity=USART_Parity_No;	//无校验位
	USART_InitStruct.USART_StopBits=USART_StopBits_1;	//停止位1位
	USART_InitStruct.USART_WordLength=USART_WordLength_8b;	//数据长度8位
	USART_Init(USART1,&USART_InitStruct);
	
	//初始化DMA并打开USART1接收DMA请求
	USART_DMA_Init();
	USART_DMACmd(USART1,USART_DMAReq_Rx,ENABLE);

	//只开IDLE空闲中断判定一帧结束（DMA模式下不要开RXNE中断）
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

//发送字节，timeOut参数保留（Modbus RTU要求字节连续发送，不能在字节间延时）
void Send_Byte(uint8_t data,uint32_t timeOut){
	(void)timeOut;
	USART_SendData(USART1,data);
	//TXE 为0表示数据还没送入移位寄存器，死等保证字节之间连续紧发
	while(USART_GetFlagStatus(USART1,USART_FLAG_TXE)==RESET);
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

//IDLE中断里调用：把DMA环形缓冲中本帧新增的数据搬到message（每帧从头覆盖）
void handleData(void){
	//DMA已写入的位置（计数器剩余值换算）
	uint16_t dmaCurrCnt = BUFFER_SIZE - DMA_GetCurrDataCounter(DMA1_Channel5);
	//局部下标，每次从message[0]开始覆盖，保证拿到的是完整的一帧
	uint16_t index = 0;

	while(lastPosition != dmaCurrCnt){
		message[index++] = DMA_Buffer[lastPosition++];
		if(lastPosition >= BUFFER_SIZE){
			lastPosition = 0;
		}
	}
	//帧尾放结束符并置位标志，通知主循环解析
	message[index] = '\0';
	flag = 1;
}

//USART1空闲中断：一帧接收完成
void USART1_IRQHandler(void){
	if(USART_GetITStatus(USART1,USART_IT_IDLE)==SET){
		uint32_t temp;
		temp=(uint32_t)USART1->SR;	//读SR再读DR，清除IDLE标志
		temp=(uint32_t)USART1->DR;
		(void)temp;

		//把DMA环形缓冲本帧的数据搬到message
		handleData();

	}
}
