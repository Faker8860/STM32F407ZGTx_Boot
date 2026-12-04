/*
 * Upgrade_Modbus.c
 *
 * FreeModbus RTU 初始化、0x41 功能码注册与轮询。
 * 波特率/帧格式与 APP 的 FreeModbus 移植一致：115200, 9bit, even, stop 1。
 */

#include "Upgrade_Modbus.h"
#include "Upgrade_Config.h"
#include "Upgrade_Service.h"
#include "Bootloader.h"
#include "mb.h"
#include "mbport.h"

static eMBException Upgrade_ModbusCallback(UCHAR *pucFrame, USHORT *pusLength)
{
    uint16_t rsp_len = 0U;
    uint8_t exception;

    exception = Upgrade_HandlePdu(pucFrame,
                                  (uint16_t)*pusLength,
                                  pucFrame,
                                  &rsp_len);

    if (exception == 0U)
    {
        *pusLength = (USHORT)rsp_len;
        return MB_EX_NONE;
    }

    return (eMBException)exception;
}

void Upgrade_ModbusInit(void)
{
    (void)eMBInit(MB_RTU, 0x01U, 0x01U, 115200UL, MB_PAR_EVEN, 1U);
    (void)eMBRegisterCB(UPGRADE_FUNC_CODE, Upgrade_ModbusCallback);
    (void)eMBEnable();
}

void Upgrade_ModbusPoll(void)
{
    (void)eMBPoll();

    if (Upgrade_TakeJumpRequest() != 0U)
    {
        /*
         * FreeModbus 的响应由 USART 中断异步发送，eMBPoll() 返回时
         * 最后一帧可能尚未发完；先等发送完成（并让 DE 回到接收），
         * 再跳转，避免截断 RUN/ABORT 的响应。
         */
        HAL_Delay(20U);

        Bootloader_JumpToApp();
    }
}
