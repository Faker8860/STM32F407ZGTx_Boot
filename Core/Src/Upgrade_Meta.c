/*
 * Upgrade_Meta.c
 */

#include "Upgrade_Meta.h"
#include "Upgrade_Flash.h"
#include "Upgrade_Crc32.h"
#include <stddef.h>
#include <string.h>

#define BOOT_SP_MIN   0x20000000U
#define BOOT_SP_MAX   0x20020000U

static uint32_t Upgrade_Meta_WordAddr(uint32_t offset)
{
    return BOOT_META_ADDR + offset;
}

uint8_t Upgrade_Meta_Read(BootImageMeta_t *meta)
{
    const UpgradeFlashOps *ops = Upgrade_FlashOps();

    if ((ops == NULL) || (meta == NULL) || (ops->read_word == NULL))
    {
        return 0U;
    }

    meta->magic      = ops->read_word(Upgrade_Meta_WordAddr(0U));
    meta->image_size = ops->read_word(Upgrade_Meta_WordAddr(4U));
    meta->image_crc32 = ops->read_word(Upgrade_Meta_WordAddr(8U));
    meta->reserved   = ops->read_word(Upgrade_Meta_WordAddr(12U));

    return (meta->magic == BOOT_META_MAGIC) ? 1U : 0U;
}

HAL_StatusTypeDef Upgrade_Meta_Write(uint32_t size, uint32_t crc)
{
    const UpgradeFlashOps *ops = Upgrade_FlashOps();
    uint32_t words[4];
    uint32_t offsets[4] = { 4U, 8U, 12U, 0U };
    uint32_t i;

    if ((ops == NULL) || (ops->erase_meta == NULL) ||
        (ops->write_block == NULL))
    {
        return HAL_ERROR;
    }

    if (ops->erase_meta() != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* 顺序：image_size(+4) -> image_crc32(+8) -> reserved(+12) -> magic(+0) */
    words[0] = size;
    words[1] = crc;
    words[2] = 0xFFFFFFFFU;
    words[3] = BOOT_META_MAGIC;

    for (i = 0U; i < 4U; i++)
    {
        UpgradeFlashResult ret = ops->write_block(
            Upgrade_Meta_WordAddr(offsets[i]),
            (const uint8_t *)&words[i],
            4U);

        if (ret != UPGRADE_FLASH_OK)
        {
            return HAL_ERROR;
        }
    }

    return HAL_OK;
}

uint8_t Upgrade_ImageVectorsValidAt(uint32_t size)
{
    const UpgradeFlashOps *ops = Upgrade_FlashOps();
    uint32_t sp;
    uint32_t reset_handler;

    if ((ops == NULL) || (ops->read_word == NULL))
    {
        return 0U;
    }

    if ((size == 0U) || (size > BOOT_APP_MAX_SIZE) ||
        ((size & 0x03U) != 0U))
    {
        return 0U;
    }

    sp = ops->read_word(BOOT_APP_START_ADDR);
    if ((sp < BOOT_SP_MIN) || (sp > BOOT_SP_MAX))
    {
        return 0U;
    }

    reset_handler = ops->read_word(BOOT_APP_START_ADDR + 4U);
    if ((reset_handler & 1U) == 0U)
    {
        return 0U;
    }

    reset_handler &= ~1U;
    if ((reset_handler < BOOT_APP_START_ADDR) ||
        (reset_handler >= (BOOT_APP_START_ADDR + size)))
    {
        return 0U;
    }

    return 1U;
}

uint32_t Upgrade_ImageCrcAt(uint32_t size)
{
    const UpgradeFlashOps *ops = Upgrade_FlashOps();
    uint32_t image_crc;
    uint32_t offset;
    uint32_t word;
    uint8_t bytes[4];

    if ((ops == NULL) || (ops->read_word == NULL))
    {
        return 0U;
    }

    image_crc = Upgrade_Crc32_Init();
    for (offset = 0U; offset < size; offset += 4U)
    {
        word = ops->read_word(BOOT_APP_START_ADDR + offset);
        memcpy(bytes, &word, 4U);
        image_crc = Upgrade_Crc32_Update(image_crc, bytes, 4U);
    }

    return Upgrade_Crc32_Final(image_crc);
}

uint8_t Upgrade_ImageValidAt(uint32_t size, uint32_t crc)
{
    if (Upgrade_ImageVectorsValidAt(size) == 0U)
    {
        return 0U;
    }

    return (Upgrade_ImageCrcAt(size) == crc) ? 1U : 0U;
}

uint8_t Upgrade_ImageValid(void)
{
    BootImageMeta_t meta;

    if (Upgrade_Meta_Read(&meta) == 0U)
    {
        return 0U;
    }

    return Upgrade_ImageValidAt(meta.image_size, meta.image_crc32);
}
