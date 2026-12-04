/*
 * Bootloader.h
 *
 *  Created on: 2026年10月16日
 *      Author: andyn
 */

#ifndef INC_BOOTLOADER_H_
#define INC_BOOTLOADER_H_

#include "stdint.h"
#include "main.h"

/* App 分区配置 */
#define BOOT_APP_START_ADDR    0x08020000U
#define BOOT_APP_END_ADDR      0x08100000U

/**
 * @brief 检查 App 的栈指针和复位入口是否合法
 * @retval 1：入口地址合法
 * @retval 0：入口地址非法
 */
uint8_t Bootloader_IsAppValid(void);

/**
 * @brief 跳转到 App
 *
 * 注意：只有 App 校验通过后才能调用。
 */
void Bootloader_JumpToApp(void);


#endif /* INC_BOOTLOADER_H_ */
