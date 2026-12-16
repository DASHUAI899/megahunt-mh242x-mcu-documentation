/**
 * @file    system_mh242x.c
 * @brief   CMSIS Cortex-M4 system initialization implementation for MH242x series MCUs.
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

#include "mh242x.h"

#ifndef VECT_TAB_OFFSET
#define VECT_TAB_OFFSET (0x00UL) /*!< Must be a multiple of 0x200 */
#endif

static const uint8_t s_ahb_presc_shift[16] = {
    0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U,
    1U, 2U, 3U, 4U, 6U, 7U, 8U, 9U
};

uint32_t SystemCoreClock = 168000000UL;

void SystemInit(void)
{
#if (__FPU_PRESENT == 1U) && (__FPU_USED == 1U)
    /* Grant full access to CP10 and CP11 for FPU */
    SCB->CPACR |= ((3UL << 20U) | (3UL << 22U));
#endif

    /* Enable HSI and restore default clock tree state */
    RCC->cr |= RCC_CR_HSION_MASK;
    RCC->cfgr = 0x00000000UL;
    RCC->cr &= ~(RCC_CR_HSEON_MASK | RCC_CR_CSSON_MASK | RCC_CR_PLLON_MASK);
    RCC->pllcfgr = 0x24003010UL;
    RCC->cr &= ~RCC_CR_HSEBYP_MASK;
    RCC->cir = 0x00000000UL;

#ifdef VECT_TAB_SRAM
    SCB->VTOR = SRAM_BASE | VECT_TAB_OFFSET;
#else
    SCB->VTOR = FLASH_BASE | VECT_TAB_OFFSET;
#endif
}

void SystemCoreClockUpdate(void)
{
    uint32_t sws = (RCC->cfgr & RCC_CFGR_SWS_MASK) >> RCC_CFGR_SWS_POS;
    uint32_t hpre_idx;

    switch (sws) {
    case 0U: /* HSI */
        SystemCoreClock = HSI_VALUE;
        break;
    case 1U: /* HSE */
        SystemCoreClock = HSE_VALUE;
        break;
    case 2U: /* PLL */
    {
        uint32_t pll_src = (RCC->pllcfgr & RCC_PLLCFGR_PLLSRC_MASK) >> RCC_PLLCFGR_PLLSRC_POS;
        uint32_t pll_m   = (RCC->pllcfgr & RCC_PLLCFGR_PLLM_MASK) >> RCC_PLLCFGR_PLLM_POS;
        uint32_t pll_n   = (RCC->pllcfgr & RCC_PLLCFGR_PLLN_MASK) >> RCC_PLLCFGR_PLLN_POS;
        uint32_t pll_p   = (((RCC->pllcfgr & RCC_PLLCFGR_PLLP_MASK) >> RCC_PLLCFGR_PLLP_POS) + 1UL) * 2UL;
        uint32_t vco_in  = (pll_src != 0UL) ? HSE_VALUE : HSI_VALUE;

        if (pll_m == 0UL) {
            pll_m = 1UL;
        }
        SystemCoreClock = (uint32_t)(((uint64_t)vco_in * (uint64_t)pll_n) /
                                     ((uint64_t)pll_m * (uint64_t)pll_p));
        break;
    }
    default:
        SystemCoreClock = HSI_VALUE;
        break;
    }

    hpre_idx = (RCC->cfgr & RCC_CFGR_HPRE_MASK) >> RCC_CFGR_HPRE_POS;
    SystemCoreClock >>= s_ahb_presc_shift[hpre_idx];
}
