/**
 * @file    mh242x_rng.c
 * @brief   Random Number Generator (RNG) driver implementation for MH242x series MCUs.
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

#include "mh242x_rng.h"
#include "mh242x_rcc.h"

void rng_deinit(void)
{
    rcc_ahb2_reset_enable(RCC_AHB2_RNG);
    rcc_ahb2_reset_disable(RCC_AHB2_RNG);
}

void rng_enable(void)
{
    MH_REG_SET(RNG->cr, RNG_CR_RNGEN_MASK);
}

void rng_disable(void)
{
    MH_REG_CLR(RNG->cr, RNG_CR_RNGEN_MASK);
}

uint32_t rng_data_get(void)
{
    return RNG->dr;
}

bool rng_flag_get(uint32_t flag)
{
    return (RNG->sr & flag) != 0UL;
}

void rng_it_enable(void)
{
    MH_REG_SET(RNG->cr, RNG_CR_IE_MASK);
}

void rng_it_disable(void)
{
    MH_REG_CLR(RNG->cr, RNG_CR_IE_MASK);
}

bool rng_it_flag_get(rng_it_mask_t it)
{
    return ((RNG->cr & RNG_CR_IE_MASK) != 0UL) &&
           ((RNG->sr & it & (RNG_IT_DRDY | RNG_IT_CEIS | RNG_IT_SEIS)) != 0UL);
}

void rng_flag_clear(rng_it_mask_t flags)
{
    uint32_t mask = flags & (RNG_IT_CEIS | RNG_IT_SEIS);

    if (mask != 0UL) {
        /* CEIS and SEIS are cleared by writing 0; write 1 to preserve the unselected bit */
        RNG->sr = (~mask) & (RNG_IT_CEIS | RNG_IT_SEIS);
    }
}
