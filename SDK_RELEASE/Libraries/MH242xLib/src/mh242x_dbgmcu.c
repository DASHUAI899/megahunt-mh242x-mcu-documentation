/**
 * @file    mh242x_dbgmcu.c
 * @brief   Debug MCU peripheral driver implementation for MH242x series MCUs.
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

#include "mh242x_dbgmcu.h"

#define DBGMCU_DEVID_MASK            (0x00000FFFUL)

uint32_t dbgmcu_rev_id_get(void)
{
    return (DBGMCU->idcode >> 16U);
}

uint32_t dbgmcu_dev_id_get(void)
{
    return (DBGMCU->idcode & DBGMCU_DEVID_MASK);
}

void dbgmcu_lowpower_enable(uint32_t mode)
{
    MH_REG_SET(DBGMCU->cr, mode);
}

void dbgmcu_lowpower_disable(uint32_t mode)
{
    MH_REG_CLR(DBGMCU->cr, mode);
}

void dbgmcu_apb1_freeze_enable(uint32_t periph)
{
    MH_REG_SET(DBGMCU->apb1fz, periph);
}

void dbgmcu_apb1_freeze_disable(uint32_t periph)
{
    MH_REG_CLR(DBGMCU->apb1fz, periph);
}

void dbgmcu_apb2_freeze_enable(uint32_t periph)
{
    MH_REG_SET(DBGMCU->apb2fz, periph);
}

void dbgmcu_apb2_freeze_disable(uint32_t periph)
{
    MH_REG_CLR(DBGMCU->apb2fz, periph);
}
