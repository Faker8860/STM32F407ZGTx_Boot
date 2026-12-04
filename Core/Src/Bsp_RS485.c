/*
 * Bsp_RS485.c
 *
 * 与 APP 的 Bsp_RS485.c 相同，Boot 侧复制使用。
 */

#include "Bsp_RS485.h"

void Bsp_RS485_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* RS485 DE：PG8，推挽输出，初始为接收（低电平） */
    __HAL_RCC_GPIOG_CLK_ENABLE();

    HAL_GPIO_WritePin(RS485_DE_GPIO_Port, RS485_DE_Pin, GPIO_PIN_RESET);

    GPIO_InitStruct.Pin   = RS485_DE_Pin;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(RS485_DE_GPIO_Port, &GPIO_InitStruct);
}

void Bsp_RS485_SetTransmit(void)
{
    HAL_GPIO_WritePin(RS485_DE_GPIO_Port, RS485_DE_Pin, GPIO_PIN_SET);
}

void Bsp_RS485_SetReceive(void)
{
    HAL_GPIO_WritePin(RS485_DE_GPIO_Port, RS485_DE_Pin, GPIO_PIN_RESET);
}

void Bsp_RS485_WriteByte(uint8_t data)
{
    huart2.Instance->DR = data;
}

uint8_t Bsp_RS485_ReadByte(void)
{
    return (uint8_t)(huart2.Instance->DR & 0xFFU);
}
