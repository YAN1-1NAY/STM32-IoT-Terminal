# STM32 物联网通信实验

三个独立的 STM32F103 / Keil 工程，分别练习 MQTT、Modbus RTU 和 Bootloader 跳转。它们不是合并后的单一固件。

| 工程 | 实现内容 | 入口 |
| --- | --- | --- |
| [MQTT-Terminal](MQTT-Terminal/) | ESP8266 联网，AHT30 温湿度 JSON 上报，订阅消息处理，RTC 和 OLED | [main.c](MQTT-Terminal/User/main.c) |
| [Modbus-RTU](Modbus-RTU/) | RS485 收发，DMA + IDLE 接收，CRC16 校验，OLED 温湿度显示 | [main.c](Modbus-RTU/User/main.c) |
| [Bootloader-IAP](Bootloader-IAP/) | 设置应用栈指针并从应用复位向量跳转 | [main.c](Bootloader-IAP/User/main.c) |

## Modbus 收发

Modbus 示例向 SHT30 发送查询帧，在 200 ms 内等待接收完成标志。收到完整帧后校验 CRC，再解析温湿度并更新显示。

- [查询及接收流程](Modbus-RTU/User/main.c)
- [CRC 校验和数据解析](Modbus-RTU/Hardware/SHT30.c)

Bootloader 目录是固定应用地址的启动跳转示例，当前公开代码不包含完整的固件接收、写 Flash 和升级校验流程。

## 编译

分别用 Keil MDK 打开各目录的 `Project.uvprojx`。根据使用的模块检查串口、引脚、网络参数和工程地址配置。个人 Wi-Fi / MQTT 账号不要提交到 GitHub。
