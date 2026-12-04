/*
 * Upgrade_Entry.h
 *
 * 进入升级服务的判定：
 *   - APP 运行态写入的备份寄存器请求
 *   - 上电按住 KEY0（PE4）
 *   - APP 有效性
 */

#ifndef INC_UPGRADE_ENTRY_H_
#define INC_UPGRADE_ENTRY_H_

#include <stdint.h>

typedef enum
{
    BOOT_DECISION_JUMP = 0,
    BOOT_DECISION_SERVICE = 1
} BootDecision;

/* 初始化 KEY0（PE4，输入上拉） */
void Upgrade_Entry_Init(void);

/* 读取并清零 RTC->BKP0R 的升级请求 magic */
uint8_t Upgrade_Entry_Requested(void);

/* PE4 去抖：两次采样都为低返回 1 */
uint8_t Upgrade_KeyDebounce(uint8_t first_low, uint8_t second_low);

/* 采样 KEY0（间隔 10ms 两次） */
uint8_t Upgrade_Entry_KeyForced(void);

/* 纯判定函数 */
BootDecision Upgrade_BootDecision(uint8_t request, uint8_t key,
                                  uint8_t image_valid);

#endif /* INC_UPGRADE_ENTRY_H_ */
