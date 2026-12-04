/*
 * Upgrade_Crc32.h
 *
 * CRC-32/ISO-HDLC（zlib 兼容）：
 *   poly 0xEDB88320 (reflected 0x04C11DB7)
 *   init 0xFFFFFFFF, xorout 0xFFFFFFFF
 *   测试向量 "123456789" -> 0xCBF43926
 */

#ifndef INC_UPGRADE_CRC32_H_
#define INC_UPGRADE_CRC32_H_

#include <stdint.h>

uint32_t Upgrade_Crc32_Init(void);
uint32_t Upgrade_Crc32_Update(uint32_t crc, const uint8_t *data, uint32_t len);
uint32_t Upgrade_Crc32_Final(uint32_t crc);
uint32_t Upgrade_Crc32_Calc(const uint8_t *data, uint32_t len);

#endif /* INC_UPGRADE_CRC32_H_ */
