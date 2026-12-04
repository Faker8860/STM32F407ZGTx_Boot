/*
 * Boot_Flash.h
 *
 *  Created on: 2026年10月16日
 *      Author: yufan
 */

#ifndef INC_BOOT_FLASH_H_
#define INC_BOOT_FLASH_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <string.h>

/* ======================== 内部 Flash 分区 ======================== */

/* STM32F407ZGT6：内部 Flash 共 1 MB */
#define BOOT_FLASH_BASE_ADDR       0x08000000U
#define BOOT_FLASH_END_ADDR        0x08100000U

/* Bootloader 分区：128 KB */
#define BOOT_FLASH_BOOT_START      0x08000000U
#define BOOT_FLASH_BOOT_END        0x08020000U

/* App 分区：896 KB */
#define BOOT_FLASH_APP_START       0x08020000U
#define BOOT_FLASH_APP_END         0x08100000U
#define BOOT_FLASH_APP_SIZE        (BOOT_FLASH_APP_END - BOOT_FLASH_APP_START)

/* STM32F407 内部 Flash 按 32 位字编程 */
#define BOOT_FLASH_PROGRAM_SIZE    4U

/* ======================== API 接口 ======================== */

/**
 * @brief  擦除整个 App 分区
 * @retval HAL_OK：成功
 * @retval HAL_ERROR：失败
 */
HAL_StatusTypeDef BootFlash_EraseApp(void);

/**
 * @brief  向内部 Flash 写入数据
 * @param  address 目标地址，必须 4 字节对齐
 * @param  data    数据缓冲区
 * @param  length  写入长度，必须是 4 的倍数
 * @retval HAL_OK：成功
 */
HAL_StatusTypeDef BootFlash_Write(uint32_t address,  const uint8_t *data, uint32_t length);

/**
 * @brief  从内部 Flash 读取数据
 * @param  address 源地址
 * @param  data    输出缓冲区
 * @param  length  读取长度
 * @retval HAL_OK：成功
 */
HAL_StatusTypeDef BootFlash_Read(uint32_t address, uint8_t *data, uint32_t length);

/**
 * @brief  校验内部 Flash 与指定数据是否一致
 * @param  address Flash 地址
 * @param  data    期望的数据
 * @param  length  校验长度
 * @retval HAL_OK：校验成功
 * @retval HAL_ERROR：数据不一致或参数非法
 */
HAL_StatusTypeDef BootFlash_Verify(uint32_t address, const uint8_t *data, uint32_t length);

#ifdef __cplusplus
}
#endif


#endif /* INC_BOOT_FLASH_H_ */
