/*
 * Upgrade_FlashTarget.c
 *
 * 目标板 Flash 操作：
 *   - APP 区：Sector 5~11
 *   - 元数据区：Sector 3（0x0800C000，16KB，仅用前 16 字节）
 *   - 写入采用「读-比较-写」以保证 WRITE 幂等
 */

#include "Upgrade_FlashTarget.h"
#include "Upgrade_Flash.h"
#include "Upgrade_Config.h"
#include "Boot_Flash.h"
#include <stddef.h>
#include <string.h>

#define BOOT_META_USE_SIZE   16U

static uint8_t Target_InRange(uint32_t addr, uint32_t len,
                              uint32_t start, uint32_t end)
{
    if (addr < start)
    {
        return 0U;
    }

    if (len > (end - addr))
    {
        return 0U;
    }

    return 1U;
}

static uint8_t Target_RangeOk(uint32_t addr, uint32_t len)
{
    if (Target_InRange(addr, len, BOOT_APP_START_ADDR, BOOT_APP_END_ADDR) != 0U)
    {
        return 1U;
    }

    if (Target_InRange(addr, len, BOOT_META_ADDR,
                       BOOT_META_ADDR + BOOT_META_USE_SIZE) != 0U)
    {
        return 1U;
    }

    return 0U;
}

static HAL_StatusTypeDef Target_EraseApp(void)
{
    return BootFlash_EraseApp();
}

static HAL_StatusTypeDef Target_EraseMeta(void)
{
    HAL_StatusTypeDef status;
    FLASH_EraseInitTypeDef erase_init = {0};
    uint32_t sector_error = 0U;

    status = HAL_FLASH_Unlock();
    if (status != HAL_OK)
    {
        return status;
    }

    erase_init.TypeErase    = FLASH_TYPEERASE_SECTORS;
    erase_init.Sector       = FLASH_SECTOR_3;
    erase_init.NbSectors    = 1U;
    erase_init.VoltageRange = FLASH_VOLTAGE_RANGE_3;

    status = HAL_FLASHEx_Erase(&erase_init, &sector_error);

    if (HAL_FLASH_Lock() != HAL_OK)
    {
        status = HAL_ERROR;
    }

    return status;
}

static uint32_t Target_ReadWord(uint32_t addr)
{
    if (Target_RangeOk(addr, 4U) == 0U)
    {
        return 0xFFFFFFFFU;
    }

    return *(__IO uint32_t *)addr;
}

static UpgradeFlashResult Target_WriteBlock(uint32_t addr,
                                            const uint8_t *data,
                                            uint32_t len)
{
    uint32_t i;
    uint32_t cur;
    uint32_t target;
    HAL_StatusTypeDef status;

    if ((data == NULL) || (len == 0U) || ((addr & 3U) != 0U) ||
        ((len & 3U) != 0U) || (Target_RangeOk(addr, len) == 0U))
    {
        return UPGRADE_FLASH_ERROR;
    }

    status = HAL_FLASH_Unlock();
    if (status != HAL_OK)
    {
        return UPGRADE_FLASH_ERROR;
    }

    for (i = 0U; i < len; i += 4U)
    {
        cur = *(__IO uint32_t *)(addr + i);
        memcpy(&target, data + i, 4U);

        if (cur == 0xFFFFFFFFU)
        {
            if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,
                                  addr + i, target) != HAL_OK)
            {
                (void)HAL_FLASH_Lock();
                return UPGRADE_FLASH_ERROR;
            }
        }
        else if (cur != target)
        {
            (void)HAL_FLASH_Lock();
            return UPGRADE_FLASH_CONFLICT;
        }
        else
        {
            /* 已写入且一致：跳过 */
        }
    }

    if (HAL_FLASH_Lock() != HAL_OK)
    {
        return UPGRADE_FLASH_ERROR;
    }

    return UPGRADE_FLASH_OK;
}

static const UpgradeFlashOps s_target_ops =
{
    Target_EraseApp,
    Target_EraseMeta,
    Target_ReadWord,
    Target_WriteBlock
};

void Upgrade_FlashTarget_Init(void)
{
    Upgrade_FlashSetOps(&s_target_ops);
}
