/*
 * Upgrade_Config.h
 *
 * Bootloader Modbus RTU 固件升级的公共常量与类型。
 */

#ifndef INC_UPGRADE_CONFIG_H_
#define INC_UPGRADE_CONFIG_H_

#include <stdint.h>

/* App / 元数据分区 */
#define BOOT_APP_START_ADDR        0x08020000U
#define BOOT_APP_END_ADDR          0x08100000U
#define BOOT_APP_MAX_SIZE          (BOOT_APP_END_ADDR - BOOT_APP_START_ADDR)
#define BOOT_META_ADDR             0x0800C000U
#define BOOT_META_MAGIC            0x41505031U

/* 升级协议常量 */
#define UPGRADE_KEY                0x55AAB007U
#define UPGRADE_BKP_MAGIC          0xB0075A5AU
#define UPGRADE_FUNC_CODE          0x41U
#define UPGRADE_BLOCK_MAX          240U
#define UPGRADE_BOOT_VERSION       0x0100U

typedef struct
{
    uint32_t magic;        /* BOOT_META_MAGIC */
    uint32_t image_size;   /* 镜像字节数，4 字节对齐 */
    uint32_t image_crc32;  /* CRC-32/ISO-HDLC */
    uint32_t reserved;     /* 0xFFFFFFFF */
} BootImageMeta_t;

typedef enum
{
    UPGRADE_OK           = 0x00,
    UPGRADE_BAD_KEY      = 0x01,
    UPGRADE_BAD_PARAM    = 0x02,
    UPGRADE_FLASH_FAIL   = 0x03,
    UPGRADE_BAD_STATE    = 0x04,
    UPGRADE_CRC_FAIL     = 0x05,
    UPGRADE_NO_VALID_APP = 0x06
} UpgradeStatus;

#endif /* INC_UPGRADE_CONFIG_H_ */
