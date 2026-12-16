/**
 * @file    mh242x_iwdg.c
 * @brief   Independent Watchdog (IWDG) driver implementation for MH242x series MCUs.
 *
 * Copyright (c) 2026 Megahunt Microelectronics Co., Ltd.
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 */

#include "mh242x_iwdg.h"

#define IWDG_KEY_WRITE_ENABLE   (0x5555UL)
#define IWDG_KEY_WRITE_DISABLE  (0x0000UL)
#define IWDG_KEY_RELOAD         (0xAAAAUL)
#define IWDG_KEY_ENABLE         (0xCCCCUL)

void iwdg_write_access_enable(void)
{
    IWDG->kr = IWDG_KEY_WRITE_ENABLE;
}

void iwdg_write_access_disable(void)
{
    IWDG->kr = IWDG_KEY_WRITE_DISABLE;
}

void iwdg_prescaler_set(iwdg_prescaler_t prescaler)
{
    IWDG->pr = (uint32_t)prescaler & 0x07UL;
}

void iwdg_reload_set(uint16_t reload)
{
    IWDG->rlr = (uint32_t)reload & 0x0FFFUL;
}

void iwdg_reload(void)
{
    IWDG->kr = IWDG_KEY_RELOAD;
}

void iwdg_enable(void)
{
    IWDG->kr = IWDG_KEY_ENABLE;
}

bool iwdg_flag_get(uint32_t flag)
{
    return (IWDG->sr & flag) != 0UL;
}
