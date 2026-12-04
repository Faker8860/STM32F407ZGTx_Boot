/*
 * Boot_Flash.c
 *
 *  Created on: 2026年10月16日
 *      Author: yufan
 */
#include "boot_flash.h"

/* ======================== 内部函数 ======================== */

/**
 * @brief 检查地址范围是否合法
 *
 * 使用减法进行范围检查，避免 address + length 溢出。
 */
static uint8_t BootFlash_IsRangeValid(uint32_t address,
                                      uint32_t length)
{
    if (address < BOOT_FLASH_APP_START)
    {
        return 0U;
    }

    if (address > BOOT_FLASH_APP_END)
    {
        return 0U;
    }

    if (length > (BOOT_FLASH_APP_END - address))
    {
        return 0U;
    }

    return 1U;
}


/* ======================== App 分区擦除 ======================== */

/**
 * @brief 擦除 App 所在的全部内部 Flash 扇区
 *
 * STM32F407ZGT6：
 *
 * Sector 5 : 0x08020000，128 KB
 * Sector 6 : 0x08040000，128 KB
 * Sector 7 : 0x08060000，128 KB
 * Sector 8 : 0x08080000，128 KB
 * Sector 9 : 0x080A0000，128 KB
 * Sector 10: 0x080C0000，128 KB
 * Sector 11: 0x080E0000，128 KB
 *
 * 注意：绝不擦除 Sector 0～4。
 */
HAL_StatusTypeDef BootFlash_EraseApp(void)
{
    HAL_StatusTypeDef status;
    FLASH_EraseInitTypeDef eraseInit = {0};
    uint32_t sectorError = 0U;

    /* 解锁内部 Flash */
    status = HAL_FLASH_Unlock();

    if (status != HAL_OK)
    {
        return status;
    }

    /* 配置擦除范围 */
    eraseInit.TypeErase    = FLASH_TYPEERASE_SECTORS;
    eraseInit.Sector       = FLASH_SECTOR_5;
    eraseInit.NbSectors    = 7U;
    eraseInit.VoltageRange = FLASH_VOLTAGE_RANGE_3;

    /* 擦除 Sector 5～11 */
    status = HAL_FLASHEx_Erase(&eraseInit, &sectorError);

    /* 无论成功与否，都尝试重新锁定 Flash */
    if (HAL_FLASH_Lock() != HAL_OK)
    {
        status = HAL_ERROR;
    }

    return status;
}


/* ======================== Flash 写入 ======================== */

/**
 * @brief 向内部 Flash 写入数据
 *
 * 限制：
 * 1. 只能写入 App 分区。
 * 2. 起始地址必须 4 字节对齐。
 * 3. 写入长度必须是 4 的倍数。
 * 4. 写入前必须确保对应扇区已经擦除。
 *
 * STM32F407 使用 32 位字编程。
 */
HAL_StatusTypeDef BootFlash_Write(uint32_t address, const uint8_t *data, uint32_t length)
{
    HAL_StatusTypeDef status = HAL_OK;
    uint32_t i;
    uint32_t word;

    /* 检查缓冲区 */
    if ((data == NULL) && (length != 0U))
    {
        return HAL_ERROR;
    }

    /* 检查地址范围 */
    if (BootFlash_IsRangeValid(address, length) == 0U)
    {
        return HAL_ERROR;
    }

    /* 检查 32 位编程对齐 */
    if ((address & 0x03U) != 0U)
    {
        return HAL_ERROR;
    }

    /* 长度必须为 4 的倍数 */
    if ((length & 0x03U) != 0U)
    {
        return HAL_ERROR;
    }

    if (length == 0U)
    {
        return HAL_OK;
    }

    /* 解锁 Flash */
    status = HAL_FLASH_Unlock();

    if (status != HAL_OK)
    {
        return status;
    }

    for (i = 0U; i < length; i += 4U)
    {
        /*
         * 按小端格式组装 32 位数据。
         *
         * 例如：
         * data = 12 34 56 78
         * word = 0x78563412
         *
         * Flash 中读取回来的字节仍是：
         * 12 34 56 78
         */
        word = ((uint32_t)data[i])
             | ((uint32_t)data[i + 1U] << 8U)
             | ((uint32_t)data[i + 2U] << 16U)
             | ((uint32_t)data[i + 3U] << 24U);

        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,
                                   address + i,
                                   word);

        if (status != HAL_OK)
        {
            break;
        }
    }

    /* 重新锁定 Flash */
    if (HAL_FLASH_Lock() != HAL_OK)
    {
        status = HAL_ERROR;
    }

    return status;
}


/* ======================== Flash 读取 ======================== */

/**
 * @brief 从内部 Flash 读取数据
 *
 * 读取不需要解锁 Flash。
 * 支持非 4 字节对齐地址及任意长度。
 */
HAL_StatusTypeDef BootFlash_Read(uint32_t address, uint8_t *data, uint32_t length)
{
    if ((data == NULL) && (length != 0U))
    {
        return HAL_ERROR;
    }

    if (BootFlash_IsRangeValid(address, length) == 0U)
    {
        return HAL_ERROR;
    }

    if (length == 0U)
    {
        return HAL_OK;
    }

    memcpy(data, (const void *)address, length);

    return HAL_OK;
}


/* ======================== Flash 校验 ======================== */

/**
 * @brief 逐字节比较 Flash 内容与预期数据
 */
HAL_StatusTypeDef BootFlash_Verify(uint32_t address, const uint8_t *data, uint32_t length)
{
    const uint8_t *flashData;
    uint32_t i;

    if ((data == NULL) && (length != 0U))
    {
        return HAL_ERROR;
    }

    if (BootFlash_IsRangeValid(address, length) == 0U)
    {
        return HAL_ERROR;
    }

    if (length == 0U)
    {
        return HAL_OK;
    }

    flashData = (const uint8_t *)address;

    for (i = 0U; i < length; i++)
    {
        if (flashData[i] != data[i])
        {
            return HAL_ERROR;
        }
    }

    return HAL_OK;
}


