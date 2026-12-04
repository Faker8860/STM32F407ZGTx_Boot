/*
 * Bsp_RS485.h
 *
 * RS485 方向控制与 USART2 单字节收发。
 * Boot 的 USART2 配置（115200, 9bit, even）与 APP 的 FreeModbus 移植一致。
 */

#ifndef INC_BSP_RS485_H_
#define INC_BSP_RS485_H_

#include "gpio.h"
#include "main.h"
#include "usart.h"

/* RS485 方向控制引脚（高电平发送，低电平接收） */
#define RS485_DE_Pin          GPIO_PIN_8
#define RS485_DE_GPIO_Port    GPIOG

void Bsp_RS485_Init(void);
void Bsp_RS485_SetTransmit(void);
void Bsp_RS485_SetReceive(void);
void Bsp_RS485_WriteByte(uint8_t data);
uint8_t Bsp_RS485_ReadByte(void);

#endif /* INC_BSP_RS485_H_ */
