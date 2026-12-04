/*
 * Upgrade_Service.h
 *
 * 升级会话状态机与 0x41 PDU 处理（与 Modbus 传输层解耦）。
 */

#ifndef INC_UPGRADE_SERVICE_H_
#define INC_UPGRADE_SERVICE_H_

#include <stdint.h>

typedef enum
{
    UPGRADE_S_IDLE = 0,
    UPGRADE_S_ENTERED,
    UPGRADE_S_ERASED,
    UPGRADE_S_DOWNLOADING,
    UPGRADE_S_VERIFIED
} UpgradeSessionState;

void Upgrade_SessionReset(void);
uint8_t Upgrade_SessionState(void);

/* 读并清零跳转请求 */
uint8_t Upgrade_TakeJumpRequest(void);

/*
 * 处理一个 0x41 PDU。
 * 返回 0 表示正常（rsp/rspLen 已填充）；
 * 返回非 0 表示应发送 Modbus 异常码（1=非法功能，3=非法数据值），
 * 此时不填充 rsp。
 */
uint8_t Upgrade_HandlePdu(const uint8_t *req, uint16_t reqLen,
                          uint8_t *rsp, uint16_t *rspLen);

#endif /* INC_UPGRADE_SERVICE_H_ */
