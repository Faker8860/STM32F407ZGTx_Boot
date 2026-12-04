/*
 * Upgrade_Crc32.c
 *
 * CRC-32/ISO-HDLC（zlib 兼容），16 项 nibble 查表实现：
 *   poly 0xEDB88320 (reflected 0x04C11DB7)
 *   init 0xFFFFFFFF, xorout 0xFFFFFFFF
 */

#include "Upgrade_Crc32.h"
#include <stddef.h>

static const uint32_t s_crc32_nibble[16] =
{
    0x00000000U, 0x1DB71064U, 0x3B6E20C8U, 0x26D930ACU,
    0x76DC4190U, 0x6B6B51F4U, 0x4DB26158U, 0x5005713CU,
    0xEDB88320U, 0xF00F9344U, 0xD6D6A3E8U, 0xCB61B38CU,
    0x9B64C2B0U, 0x86D3D2D4U, 0xA00AE278U, 0xBDBDF21CU
};

uint32_t Upgrade_Crc32_Init(void)
{
    return 0xFFFFFFFFU;
}

uint32_t Upgrade_Crc32_Update(uint32_t crc, const uint8_t *data, uint32_t len)
{
    if (data == NULL)
    {
        return crc;
    }

    while (len-- > 0U)
    {
        crc ^= (uint32_t)(*data++);

        /* 低 4 位 */
        crc = (crc >> 4) ^ s_crc32_nibble[crc & 0x0FU];
        /* 高 4 位 */
        crc = (crc >> 4) ^ s_crc32_nibble[crc & 0x0FU];
    }

    return crc;
}

uint32_t Upgrade_Crc32_Final(uint32_t crc)
{
    return crc ^ 0xFFFFFFFFU;
}

uint32_t Upgrade_Crc32_Calc(const uint8_t *data, uint32_t len)
{
    return Upgrade_Crc32_Final(Upgrade_Crc32_Update(Upgrade_Crc32_Init(), data, len));
}
