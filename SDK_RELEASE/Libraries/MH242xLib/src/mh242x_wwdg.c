/**
 * @file    mh242x_wwdg.c
 * @brief   Window Watchdog (WWDG) driver implementation for MH242x series MCUs.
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

#include "mh242x_wwdg.h"
#include "mh242x_rcc.h"

#define WWDG_CFR_WDGTB_MASK  (0x3UL << 7U)
#define WWDG_CFR_W_MASK      (0x7FUL)
#define WWDG_CR_T_MASK       (0x7FUL)
#define WWDG_SR_EWIF_MASK    MH_BIT(0U)

void wwdg_deinit(void)
{
    rcc_apb1_reset_enable(RCC_APB1_WWDG);
    rcc_apb1_reset_disable(RCC_APB1_WWDG);
}

void wwdg_prescaler_set(wwdg_prescaler_t prescaler)
{
    MH_REG_MOD(WWDG->cfr, WWDG_CFR_WDGTB_MASK, (uint32_t)prescaler & WWDG_CFR_WDGTB_MASK);
}

void wwdg_window_set(uint8_t window)
{
    MH_REG_MOD(WWDG->cfr, WWDG_CFR_W_MASK, (uint32_t)window & WWDG_CFR_W_MASK);
}

void wwdg_counter_set(uint8_t counter)
{
    WWDG->cr = (uint32_t)counter & WWDG_CR_T_MASK;
}

void wwdg_enable(uint8_t counter)
{
    WWDG->cr = WWDG_CR_WDGA_MASK | ((uint32_t)counter & WWDG_CR_T_MASK);
}

void wwdg_ewi_enable(void)
{
    MH_REG_SET(WWDG->cfr, WWDG_CFR_EWI_MASK);
}

bool wwdg_flag_get(void)
{
    return (WWDG->sr & WWDG_SR_EWIF_MASK) != 0UL;
}

void wwdg_flag_clear(void)
{
    WWDG->sr = 0UL;
}
