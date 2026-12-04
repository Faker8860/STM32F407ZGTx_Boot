/*
 * Upgrade_Service.c
 *
 * 0x41 子命令：01 ENTER / 02 ERASE / 03 WRITE / 04 VERIFY / 05 RUN / 06 ABORT
 */

#include "Upgrade_Service.h"
#include "Upgrade_Config.h"
#include "Upgrade_Flash.h"
#include "Upgrade_Meta.h"
#include <stddef.h>

#define UPGRADE_SUB_ENTER    0x01U
#define UPGRADE_SUB_ERASE    0x02U
#define UPGRADE_SUB_WRITE    0x03U
#define UPGRADE_SUB_VERIFY   0x04U
#define UPGRADE_SUB_RUN      0x05U
#define UPGRADE_SUB_ABORT    0x06U

/* Modbus 异常码 */
#define MB_EX_ILLEGAL_FUNCTION   1U
#define MB_EX_ILLEGAL_DATA_VALUE 3U

static UpgradeSessionState s_state = UPGRADE_S_IDLE;
static uint8_t s_jump_request = 0U;

static uint32_t BeGetU32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  |
           ((uint32_t)p[3]);
}

static void BePutU32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)(v);
}

static uint8_t KeyMatches(const uint8_t *req)
{
    return (BeGetU32(req + 2U) == UPGRADE_KEY) ? 1U : 0U;
}

void Upgrade_SessionReset(void)
{
    s_state = UPGRADE_S_IDLE;
    s_jump_request = 0U;
}

uint8_t Upgrade_SessionState(void)
{
    return (uint8_t)s_state;
}

uint8_t Upgrade_TakeJumpRequest(void)
{
    uint8_t value = s_jump_request;

    s_jump_request = 0U;
    return value;
}

static uint8_t HandleEnter(const uint8_t *req, uint16_t reqLen,
                           uint8_t *rsp, uint16_t *rspLen)
{
    if (reqLen != 6U)
    {
        return MB_EX_ILLEGAL_DATA_VALUE;
    }

    rsp[0] = UPGRADE_FUNC_CODE;
    rsp[1] = UPGRADE_SUB_ENTER;
    rsp[2] = (uint8_t)(KeyMatches(req) ? UPGRADE_OK : UPGRADE_BAD_KEY);

    if (rsp[2] == UPGRADE_OK)
    {
        s_state = UPGRADE_S_ENTERED;
    }

    rsp[3] = (uint8_t)(UPGRADE_BOOT_VERSION >> 8);
    rsp[4] = (uint8_t)(UPGRADE_BOOT_VERSION);
    BePutU32(rsp + 5, BOOT_APP_MAX_SIZE);

    *rspLen = 9U;
    return 0U;
}

static uint8_t HandleErase(const uint8_t *req, uint16_t reqLen,
                           uint8_t *rsp, uint16_t *rspLen)
{
    const UpgradeFlashOps *ops;
    uint8_t status = UPGRADE_OK;

    if (reqLen != 6U)
    {
        return MB_EX_ILLEGAL_DATA_VALUE;
    }

    if (KeyMatches(req) == 0U)
    {
        status = UPGRADE_BAD_KEY;
    }
    else if ((s_state != UPGRADE_S_ENTERED) &&
             (s_state != UPGRADE_S_ERASED) &&
             (s_state != UPGRADE_S_DOWNLOADING))
    {
        status = UPGRADE_BAD_STATE;
    }
    else
    {
        ops = Upgrade_FlashOps();
        if ((ops == NULL) || (ops->erase_meta == NULL) ||
            (ops->erase_app == NULL))
        {
            status = UPGRADE_FLASH_FAIL;
        }
        else
        {
            /* 先擦元数据：镜像立刻失效，掉电也能再进升级服务 */
            if ((ops->erase_meta() != HAL_OK) ||
                (ops->erase_app() != HAL_OK))
            {
                status = UPGRADE_FLASH_FAIL;
            }
            else
            {
                s_state = UPGRADE_S_ERASED;
            }
        }
    }

    rsp[0] = UPGRADE_FUNC_CODE;
    rsp[1] = UPGRADE_SUB_ERASE;
    rsp[2] = status;
    *rspLen = 3U;
    return 0U;
}

static uint8_t HandleAbort(const uint8_t *req, uint16_t reqLen,
                           uint8_t *rsp, uint16_t *rspLen)
{
    uint8_t status;

    if (reqLen != 6U)
    {
        return MB_EX_ILLEGAL_DATA_VALUE;
    }

    if (KeyMatches(req) == 0U)
    {
        status = UPGRADE_BAD_KEY;
    }
    else if (Upgrade_ImageValid() != 0U)
    {
        Upgrade_SessionReset();
        s_jump_request = 1U;
        status = UPGRADE_OK;
    }
    else
    {
        Upgrade_SessionReset();
        status = UPGRADE_NO_VALID_APP;
    }

    rsp[0] = UPGRADE_FUNC_CODE;
    rsp[1] = UPGRADE_SUB_ABORT;
    rsp[2] = status;
    *rspLen = 3U;
    return 0U;
}

static uint8_t HandleWrite(const uint8_t *req, uint16_t reqLen,
                           uint8_t *rsp, uint16_t *rspLen)
{
    const UpgradeFlashOps *ops;
    uint32_t offset;
    uint8_t len;
    uint8_t status = UPGRADE_OK;
    UpgradeFlashResult flash_result;

    if (reqLen < 7U)
    {
        return MB_EX_ILLEGAL_DATA_VALUE;
    }

    len = req[6];

    if (reqLen != (uint16_t)(7U + len))
    {
        return MB_EX_ILLEGAL_DATA_VALUE;
    }

    offset = BeGetU32(req + 2U);

    if ((len == 0U) || (len > UPGRADE_BLOCK_MAX) ||
        ((len & 0x03U) != 0U) || ((offset & 0x03U) != 0U) ||
        ((offset + len) > BOOT_APP_MAX_SIZE))
    {
        status = UPGRADE_BAD_PARAM;
    }
    else if ((s_state != UPGRADE_S_ERASED) &&
             (s_state != UPGRADE_S_DOWNLOADING))
    {
        status = UPGRADE_BAD_STATE;
    }
    else
    {
        ops = Upgrade_FlashOps();

        if ((ops == NULL) || (ops->write_block == NULL))
        {
            status = UPGRADE_FLASH_FAIL;
        }
        else
        {
            flash_result = ops->write_block(BOOT_APP_START_ADDR + offset,
                                            req + 7U, len);

            if (flash_result == UPGRADE_FLASH_OK)
            {
                s_state = UPGRADE_S_DOWNLOADING;
            }
            else if (flash_result == UPGRADE_FLASH_CONFLICT)
            {
                status = UPGRADE_BAD_STATE;
            }
            else
            {
                status = UPGRADE_FLASH_FAIL;
            }
        }
    }

    rsp[0] = UPGRADE_FUNC_CODE;
    rsp[1] = UPGRADE_SUB_WRITE;
    rsp[2] = status;
    BePutU32(rsp + 3, offset + len);
    *rspLen = 7U;
    return 0U;
}

static uint8_t HandleVerify(const uint8_t *req, uint16_t reqLen,
                            uint8_t *rsp, uint16_t *rspLen)
{
    uint32_t size;
    uint32_t crc;
    uint8_t status = UPGRADE_OK;

    if (reqLen != 10U)
    {
        return MB_EX_ILLEGAL_DATA_VALUE;
    }

    size = BeGetU32(req + 2U);
    crc  = BeGetU32(req + 6U);

    if ((size == 0U) || (size > BOOT_APP_MAX_SIZE) ||
        ((size & 0x03U) != 0U))
    {
        status = UPGRADE_BAD_PARAM;
    }
    else if (s_state != UPGRADE_S_DOWNLOADING)
    {
        status = UPGRADE_BAD_STATE;
    }
    else if (Upgrade_ImageVectorsValidAt(size) == 0U)
    {
        status = UPGRADE_NO_VALID_APP;
    }
    else if (Upgrade_ImageCrcAt(size) != crc)
    {
        status = UPGRADE_CRC_FAIL;
    }
    else if (Upgrade_Meta_Write(size, crc) != HAL_OK)
    {
        status = UPGRADE_FLASH_FAIL;
    }
    else
    {
        s_state = UPGRADE_S_VERIFIED;
    }

    rsp[0] = UPGRADE_FUNC_CODE;
    rsp[1] = UPGRADE_SUB_VERIFY;
    rsp[2] = status;
    *rspLen = 3U;
    return 0U;
}

static uint8_t HandleRun(const uint8_t *req, uint16_t reqLen,
                         uint8_t *rsp, uint16_t *rspLen)
{
    uint8_t status = UPGRADE_OK;

    if (reqLen != 6U)
    {
        return MB_EX_ILLEGAL_DATA_VALUE;
    }

    if (KeyMatches(req) == 0U)
    {
        status = UPGRADE_BAD_KEY;
    }
    else if (s_state != UPGRADE_S_VERIFIED)
    {
        status = UPGRADE_BAD_STATE;
    }
    else if (Upgrade_ImageValid() == 0U)
    {
        status = UPGRADE_NO_VALID_APP;
    }
    else
    {
        Upgrade_SessionReset();
        s_jump_request = 1U;
    }

    rsp[0] = UPGRADE_FUNC_CODE;
    rsp[1] = UPGRADE_SUB_RUN;
    rsp[2] = status;
    *rspLen = 3U;
    return 0U;
}

uint8_t Upgrade_HandlePdu(const uint8_t *req, uint16_t reqLen,
                          uint8_t *rsp, uint16_t *rspLen)
{
    if ((req == NULL) || (rsp == NULL) || (rspLen == NULL))
    {
        return MB_EX_ILLEGAL_DATA_VALUE;
    }

    *rspLen = 0U;

    if ((reqLen < 2U) || (req[0] != UPGRADE_FUNC_CODE))
    {
        return MB_EX_ILLEGAL_DATA_VALUE;
    }

    switch (req[1])
    {
        case UPGRADE_SUB_ENTER:
            return HandleEnter(req, reqLen, rsp, rspLen);

        case UPGRADE_SUB_ERASE:
            return HandleErase(req, reqLen, rsp, rspLen);

        case UPGRADE_SUB_ABORT:
            return HandleAbort(req, reqLen, rsp, rspLen);

        case UPGRADE_SUB_WRITE:
            return HandleWrite(req, reqLen, rsp, rspLen);

        case UPGRADE_SUB_VERIFY:
            return HandleVerify(req, reqLen, rsp, rspLen);

        case UPGRADE_SUB_RUN:
            return HandleRun(req, reqLen, rsp, rspLen);

        default:
            return MB_EX_ILLEGAL_FUNCTION;
    }
}
