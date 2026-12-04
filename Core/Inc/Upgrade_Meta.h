/*
 * Upgrade_Meta.h
 *
 * 升级元数据读写与 APP 镜像有效性校验。
 */

#ifndef INC_UPGRADE_META_H_
#define INC_UPGRADE_META_H_

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include "Upgrade_Config.h"

/* 读元数据；magic 有效时返回 1 */
uint8_t Upgrade_Meta_Read(BootImageMeta_t *meta);

/* 擦除元数据区后按顺序写入 size/crc/reserved，最后写 magic。
 * magic 写成功前掉电 => 镜像无效。 */
HAL_StatusTypeDef Upgrade_Meta_Write(uint32_t size, uint32_t crc);

/* 向量表与 size 合法性（不计算 CRC）。 */
uint8_t Upgrade_ImageVectorsValidAt(uint32_t size);

/* 对 APP 区前 size 字节计算 CRC-32/ISO-HDLC（size 需 4 对齐）。 */
uint32_t Upgrade_ImageCrcAt(uint32_t size);

/* 按给定 size/crc 校验镜像（向量表 + 整包 CRC），不读元数据。 */
uint8_t Upgrade_ImageValidAt(uint32_t size, uint32_t crc);

/* 读元数据并校验：magic + size + 向量表 + CRC。 */
uint8_t Upgrade_ImageValid(void);

#endif /* INC_UPGRADE_META_H_ */
