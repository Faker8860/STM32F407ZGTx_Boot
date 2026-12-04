/*
 * Bootloader.c
 *
 *  Created on: 2026年10月16日
 *      Author: yufan
 */


#include "bootloader.h"
#include "Upgrade_Meta.h"

/**
 * @brief 检查 App 是否有效（元数据 + 向量表 + CRC32）
 */
uint8_t Bootloader_IsAppValid(void)
{
    return Upgrade_ImageValid();
}

/**
 * @brief 跳转到 App
 */
void Bootloader_JumpToApp(void)
{
    uint32_t appStack;
    uint32_t appResetHandler;

    appStack = *(__IO uint32_t *)BOOT_APP_START_ADDR;
    appResetHandler =
        *(__IO uint32_t *)(BOOT_APP_START_ADDR + 4U);

    /* 关闭中断 */
    __disable_irq();

    /* 关闭 SysTick */
    SysTick->CTRL = 0U;
    SysTick->LOAD = 0U;
    SysTick->VAL  = 0U;

    /* 禁用并清除 NVIC 中断 */
    for (uint32_t i = 0U; i < 8U; i++)
    {
        NVIC->ICER[i] = 0xFFFFFFFFU;
        NVIC->ICPR[i] = 0xFFFFFFFFU;
    }

    /* 清除 SysTick / PendSV 挂起位（它们不在 NVIC 中） */
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;

    /* 关闭 HAL 外设 */
    HAL_DeInit();

    /* 设置 App 中断向量表 */
    SCB->VTOR = BOOT_APP_START_ADDR;

    __DSB();
    __ISB();

    /*
     * 直接设置 MSP 并跳转。
     * 使用同一个汇编块，避免修改 MSP 后继续执行
     * 依赖原栈的 C 代码。
     *
     * 注意：前面 __disable_irq() 设置了 PRIMASK，bx 跳转不会自动恢复它。
     * 必须在跳转前执行 cpsie i，否则 App 将一直处于全局关中断状态，
     * SysTick / USART / TIM 等中断都不会触发。
     */
    __asm volatile
    (
        "msr msp, %0 \n"
        "cpsie i     \n"
        "bx  %1      \n"
        :
        : "r" (appStack), "r" (appResetHandler)
        : "memory"
    );

    /* 正常情况下不会执行到这里 */
    while (1)
    {

    }
}
