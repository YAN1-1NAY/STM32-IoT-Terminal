#include "AHT30.h"

//AHT30读回的7字节原始数据:0状态 1-3湿度 3-5温度 6CRC
static uint8_t AHT30_Data[7];


//写SCL
void SCL_Write(uint8_t data){

	GPIO_WriteBit(GPIOB,GPIO_Pin_10,(BitAction) data);

}

//写SDA
void SDA_Write(uint8_t data){

	GPIO_WriteBit(GPIOB,GPIO_Pin_11,(BitAction) data);

}


//读SDA
uint8_t SDA_Read(){
	uint8_t data=GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_11);
	return data;
}
//初始I2C
void I2CModel_Init(void){
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);

	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_Out_OD;
	GPIO_InitStruct.GPIO_Pin=GPIO_Pin_10 | GPIO_Pin_11;
	GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;

	GPIO_Init(GPIOB,&GPIO_InitStruct);

	//总线空闲:SCL和SDA都为高
	SCL_Write(1);
	SDA_Write(1);
}



//起始信号
void Start(void){
	//起始信号先拉高SCL
	SCL_Write(1);
	SDA_Write(1);
	delay_by_us(5);
	//SCL为高时,SDA由高变低,即起始信号
	SDA_Write(0);
	delay_by_us(5);
	SCL_Write(0);

}

//结束信号
void Stop(void){
	//先保证SCL为低,再把SDA拉低
	SCL_Write(0);
	SDA_Write(0);
	delay_by_us(5);
	SCL_Write(1);
	delay_by_us(5);
	//SCL为高时,SDA由低变高,即结束信号
	SDA_Write(1);
	delay_by_us(5);

}

//发送字节
void SendByte(uint8_t data){
	uint8_t i;
	//I2C先发高位MSB,共8位
	for(i=0;i<8;i++){
		//SCL低电平时改变SDA
		SDA_Write((data & (0x80 >> i)) ? 1 : 0);
		delay_by_us(5);
		//SCL高电平期间从机采样SDA
		SCL_Write(1);
		delay_by_us(5);
		SCL_Write(0);
		delay_by_us(5);
	}
}




//接收字节
uint8_t ReceiveByte(void){
	uint8_t i,data=0;
	//主机先释放SDA,交给从机输出数据
	SDA_Write(1);
	//I2C先收高位MSB,共8位
	for(i=0;i<8;i++){
		SCL_Write(1);
		delay_by_us(5);
		data <<= 1;
		//SCL高电平时读取SDA
		if(SDA_Read()==1){
			data |= 0x01;
		}
		SCL_Write(0);
		delay_by_us(5);
	}
	return data;
}


//接收响应(主机发完一个字节后,在第9个时钟读从机的应答)
//返回0:收到ACK(从机应答)  返回1:NACK(从机无应答)
uint8_t ReceiveResponse(void){
	uint8_t ack;
	//1.主机释放SDA,让从机能把它拉低
	SDA_Write(1);
	delay_by_us(5);
	//2.主机产生第9个SCL脉冲
	SCL_Write(1);
	delay_by_us(5);
	//3.SCL高电平时读SDA:0为ACK,1为NACK
	ack=SDA_Read();
	//4.拉低SCL,结束这一位
	SCL_Write(0);
	delay_by_us(5);
	return ack;
}

//发送响应(主机收完一个字节后给从机回ACK,表示还要继续收)
void SendResponse(void){
	//ACK就是把SDA拉低;必须在SCL低电平时放好SDA
	SDA_Write(0);
	delay_by_us(5);
	//主机产生第9个SCL脉冲,从机在高电平期间采样到SDA=0
	SCL_Write(1);
	delay_by_us(5);
	SCL_Write(0);
	delay_by_us(5);
	//收完应答位,释放SDA
	SDA_Write(1);
}

//发送非应答(收完最后一个字节后回NACK,然后才能发Stop)
void SendNack(void){
	//NACK就是让SDA保持高
	SDA_Write(1);
	delay_by_us(5);
	//主机产生第9个SCL脉冲
	SCL_Write(1);
	delay_by_us(5);
	SCL_Write(0);
	delay_by_us(5);
}

//读取AHT30:第一次调用时先软复位并加载校准,之后每次只发测量命令0xAC 0x33 0x00,等80ms再读回7字节
void AHT30_Init(void){
	uint8_t i;
	uint8_t retry;
	static uint8_t started=0;	//只在第一次调用时做上电初始化,避免每10秒软复位一次传感器

	//首次调用:软复位后发校准初始化命令,只执行一次
	//不发这步,上电后传感器校准未就绪时测量,读回数据会是全0(温度显示成-50.0)
	if(!started){
		//上电后先等待传感器内部就绪
		delay_by_ms(40);

		Start();
		SendByte(0x70);
		while(ReceiveResponse()!=0);	//等从机ACK,返回0才是应答
		SendByte(0xBA);			//软复位命令,让传感器回到已知状态
		while(ReceiveResponse()!=0);
		Stop();
		delay_by_ms(40);		//软复位完成等待

		Start();
		SendByte(0x70);
		while(ReceiveResponse()!=0);
		SendByte(0xBE);			//初始化命令,使能内部校准
		while(ReceiveResponse()!=0);
		SendByte(0x08);
		while(ReceiveResponse()!=0);
		SendByte(0x00);
		while(ReceiveResponse()!=0);
		Stop();
		delay_by_ms(10);

		started=1;
	}

	//测量忙或读回全0时重试,避免上报-50.0/0.0这种无效数据
	for(retry=0;retry<5;retry++){
		Start();
		SendByte(0x70);
		while(ReceiveResponse()!=0);	//等从机ACK,返回0才是应答
		SendByte(0xAC);
		while(ReceiveResponse()!=0);
		SendByte(0x33);
		while(ReceiveResponse()!=0);
		SendByte(0x00);
		while(ReceiveResponse()!=0);
		Stop();
		delay_by_ms(80);		//说明书图18:测量完成需等待80ms

		Start();
		SendByte(0x71);
		while(ReceiveResponse()!=0);
		for(i=0;i<6;i++){		//前6个字节每收完一个都回ACK
			AHT30_Data[i]=ReceiveByte();
			SendResponse();
		}
		AHT30_Data[6]=ReceiveByte();	//第7个字节CRC
		SendNack();			//最后一个字节必须回NACK
		Stop();

		//状态字节bit7为0表示测量完成;再排除6字节数据全0的无效帧
		if((AHT30_Data[0]&0x80)==0
			&& !(AHT30_Data[1]==0 && AHT30_Data[2]==0
				&& AHT30_Data[3]==0 && AHT30_Data[4]==0
				&& AHT30_Data[5]==0)){
			return;
		}
		delay_by_ms(10);
	}
}

//获取相对湿度,单位%RH
float AHT30_GetHumidity(void){
	uint32_t humi;
	humi=((uint32_t)AHT30_Data[1]<<12)
	   | ((uint32_t)AHT30_Data[2]<<4)
	   | ((uint32_t)AHT30_Data[3]>>4);
	return humi*100.0f/1048576.0f;	//2的20次方=1048576
}

//获取温度,单位摄氏度
float AHT30_GetTemperature(void){
	uint32_t temp;
	temp=(((uint32_t)AHT30_Data[3]&0x0F)<<16)
	   | ((uint32_t)AHT30_Data[4]<<8)
	   | ((uint32_t)AHT30_Data[5]);
	return temp*200.0f/1048576.0f-50.0f;
}



/*
如果不做 `(uint32_t)` 强制类型转换，移位会在 `uint8_t`（8 位）里运算，移位超过 7 位直接溢出，数据直接乱掉
*/
