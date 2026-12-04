/*
 * Upgrade_Flash.h
 *
 * 升级服务的 Flash 抽象层：目标实现使用内部 Flash；
 * 自测时注入内存 mock。
 */

#ifndef INC_UPGRADE_FLASH_H_
#define INC_UPGRADE_FLASH_H_

#include "stm32f4xx_hal.h"
#include <stdint.h>

typedef enum
{
    UPGRADE_FLASH_OK = 0,
    UPGRADE_FLASH_CONFLICT,
    UPGRADE_FLASH_ERROR
} UpgradeFlashResult;

typedef struct
{
    HAL_StatusTypeDef   (*erase_app)(void);
    HAL_StatusTypeDef   (*erase_meta)(void);
    uint32_t            (*read_word)(uint32_t addr);
    UpgradeFlashResult  (*write_block)(uint32_t addr,
                                       const uint8_t *data,
                                       uint32_t len);
} UpgradeFlashOps;

const UpgradeFlashOps *Upgrade_FlashOps(void);
void Upgrade_FlashSetOps(const UpgradeFlashOps *ops);

#endif /* INC_UPGRADE_FLASH_H_ */
