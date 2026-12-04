/*
 * Upgrade_Entry.c
 */

#include "Upgrade_Entry.h"
#include "Upgrade_Config.h"
#include "main.h"

#define KEY0_GPIO_PORT   GPIOE
#define KEY0_GPIO_PIN    GPIO_PIN_4

void Upgrade_Entry_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOE_CLK_ENABLE();

    gpio.Pin  = KEY0_GPIO_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(KEY0_GPIO_PORT, &gpio);
}

uint8_t Upgrade_Entry_Requested(void)
{
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();

    if (RTC->BKP0R == UPGRADE_BKP_MAGIC)
    {
        RTC->BKP0R = 0U;
        return 1U;
    }

    return 0U;
}

uint8_t Upgrade_KeyDebounce(uint8_t first_low, uint8_t second_low)
{
    return ((first_low != 0U) && (second_low != 0U)) ? 1U : 0U;
}

uint8_t Upgrade_Entry_KeyForced(void)
{
    uint8_t first;
    uint8_t second;

    first = (HAL_GPIO_ReadPin(KEY0_GPIO_PORT, KEY0_GPIO_PIN) == GPIO_PIN_RESET)
            ? 1U : 0U;

    HAL_Delay(10U);

    second = (HAL_GPIO_ReadPin(KEY0_GPIO_PORT, KEY0_GPIO_PIN) == GPIO_PIN_RESET)
             ? 1U : 0U;

    return Upgrade_KeyDebounce(first, second);
}

BootDecision Upgrade_BootDecision(uint8_t request, uint8_t key,
                                  uint8_t image_valid)
{
    if ((request != 0U) || (key != 0U) || (image_valid == 0U))
    {
        return BOOT_DECISION_SERVICE;
    }

    return BOOT_DECISION_JUMP;
}
