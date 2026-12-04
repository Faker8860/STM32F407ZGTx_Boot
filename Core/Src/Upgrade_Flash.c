/*
 * Upgrade_Flash.c
 *
 * ops 指针存取。Task 6 由目标板实现初始化并注入。
 */

#include "Upgrade_Flash.h"
#include <stddef.h>

static const UpgradeFlashOps *s_upgrade_ops = NULL;

const UpgradeFlashOps *Upgrade_FlashOps(void)
{
    return s_upgrade_ops;
}

void Upgrade_FlashSetOps(const UpgradeFlashOps *ops)
{
    s_upgrade_ops = ops;
}
