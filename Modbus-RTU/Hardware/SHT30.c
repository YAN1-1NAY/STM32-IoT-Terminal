#include "SHT30.h"


//CRC16校验（Modbus RTU 协议，多项式0xA001，初始值0xFFFF）
static uint16_t CRC16_Check(uint8_t *data, uint16_t len){
	uint16_t crc = 0xFFFF;
	uint16_t i, j;
	for(i = 0; i < len; i++){
		crc ^= data[i];
		for(j = 0; j < 8; j++){
			if(crc & 0x0001){
				crc = (crc >> 1) ^ 0xA001;
			}else{
				crc >>= 1;
			}
		}
	}
	return crc;
}


//初始化
void SHT30_Init(void){
	//初始化串口（内部已配置DMA接收和IDLE中断）
	USART_Model_Init();

	// 开时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_Out_PP;	//通用推挽输出（485方向控制脚）
	GPIO_InitStruct.GPIO_Pin=GPIO_Pin_8;
	GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStruct);

	//初始化的时候默认接收，接收不可控
	GPIO_ResetBits(MODBUS_RE_DE_PORT,MODBUS_RE_DE_PIN);
}

//发送指令
void SHT30_SendData(void){
	//1.准备好要发送的数据（Modbus RTU 二进制字节，不是ASCII字符串）
	uint8_t cmd[] = {0x01, 0x04, 0x00, 0x00, 0x00, 0x02, 0x71, 0xCB};
	//2.拉高PA8（发送模式）
	GPIO_SetBits(MODBUS_RE_DE_PORT,MODBUS_RE_DE_PIN);
	//3.发送数据
	Send_Array(cmd, sizeof(cmd));
	//4.等待最后一个字节发送完成（TC标志），确保数据完全发出去再切换方向
	while(USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
	//5.拉低PA8（接收模式）
	GPIO_ResetBits(MODBUS_RE_DE_PORT,MODBUS_RE_DE_PIN);
}


//解析收到的数据（数据由DMA+IDLE中断搬到message中，这里直接解析）
uint8_t SHT30_ParseData(SHT_DATA_t* shtData){
	//1.判断传感器回复的CRC和我们计算的是否一样（Modbus CRC低字节在前）
	uint16_t receiveCRC = ((uint16_t)(uint8_t)message[8] << 8) | (uint8_t)message[7];
	uint16_t calcCRC = CRC16_Check((uint8_t*)message, 7);
	if(receiveCRC != calcCRC){
		return 0;
	}

	//2.提取温湿度原始值（高字节在前）
	uint16_t temp_raw = ((uint16_t)(uint8_t)message[3] << 8) | (uint8_t)message[4];
	uint16_t humi_raw = ((uint16_t)(uint8_t)message[5] << 8) | (uint8_t)message[6];

	//3.数据换算后放到shtData
	if(temp_raw < 10000){
		shtData->temp = 0.1f * temp_raw;
	}
	else{
		shtData->temp = -0.1f * (temp_raw - 10000);
	}
	shtData->humi = 0.1f * humi_raw;

	return 1;
}
