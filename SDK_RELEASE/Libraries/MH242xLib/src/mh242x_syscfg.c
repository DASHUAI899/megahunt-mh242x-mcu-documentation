/**
 * @file    mh242x_syscfg.c
 * @brief   System Configuration Controller (SYSCFG) driver implementation for MH242x series MCUs.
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

#include "mh242x_syscfg.h"
#include "mh242x_rcc.h"

void syscfg_deinit(void)
{
    rcc_apb2_reset_enable(RCC_APB2_SYSCFG);
    rcc_apb2_reset_disable(RCC_APB2_SYSCFG);
}

void syscfg_exti_line_config(syscfg_exti_port_t port, uint8_t pin_num)
{
    uint32_t reg_idx;
    uint32_t shift;

    MH_ASSERT(pin_num < 16U);
    if (pin_num >= 16U) {
        return;
    }

    reg_idx = (uint32_t)pin_num >> 2U;
    shift   = ((uint32_t)pin_num & 0x03U) * 4U;
    MH_REG_MOD(SYSCFG->exticr[reg_idx], (0xFUL << shift), (((uint32_t)port & 0xFUL) << shift));
}

void syscfg_eth_media_interface_set(bool use_rmii)
{
    if (use_rmii) {
        MH_REG_SET(SYSCFG->pmc, MH_BIT(23U));
    } else {
        MH_REG_CLR(SYSCFG->pmc, MH_BIT(23U));
    }
}

void syscfg_memory_remap_set(syscfg_mem_map_t memory)
{
    const uint32_t mem_mode_mask = 0x3UL;

    MH_REG_MOD(SYSCFG->memrmp, mem_mode_mask, (uint32_t)memory & mem_mode_mask);
    __DSB();
    __ISB();
}

void syscfg_flash_bank_swap_set(bool enable)
{
    const uint32_t swap_bit = 8U;
    uintptr_t offset = (uintptr_t)&SYSCFG->memrmp - PERIPH_BASE;
    __IO uint32_t *alias = (__IO uint32_t *)(PERIPH_BB_BASE + offset * 32UL + swap_bit * 4UL);

    *alias = enable ? 1UL : 0UL;
    __DSB();
    __ISB();
}

void syscfg_compensation_cell_enable(void)
{
    MH_REG_SET(SYSCFG->cmpcr, MH_BIT(0U));
}

void syscfg_compensation_cell_disable(void)
{
    MH_REG_CLR(SYSCFG->cmpcr, MH_BIT(0U));
}

bool syscfg_compensation_cell_ready_get(void)
{
    return (SYSCFG->cmpcr & MH_BIT(8U)) != 0UL;
}
