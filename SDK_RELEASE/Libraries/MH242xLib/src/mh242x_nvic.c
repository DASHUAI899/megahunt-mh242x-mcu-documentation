/**
 * @file    mh242x_nvic.c
 * @brief   NVIC and SysTick helper driver implementation for MH242x series MCUs.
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

#include "mh242x_nvic.h"

void nvic_priority_group_set(nvic_prio_group_t group)
{
    NVIC_SetPriorityGrouping((uint32_t)group);
}

void nvic_irq_enable(IRQn_Type irqn, uint8_t preempt_prio, uint8_t sub_prio)
{
    uint32_t group    = NVIC_GetPriorityGrouping();
    uint32_t encoded  = NVIC_EncodePriority(group, (uint32_t)preempt_prio, (uint32_t)sub_prio);

    NVIC_SetPriority(irqn, encoded);
    NVIC_EnableIRQ(irqn);
}

void nvic_irq_disable(IRQn_Type irqn)
{
    NVIC_DisableIRQ(irqn);
}

void systick_clock_source_set(systick_clk_src_t source)
{
    if (source == SYSTICK_CLK_HCLK) {
        SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk;
    } else {
        SysTick->CTRL &= ~SysTick_CTRL_CLKSOURCE_Msk;
    }
}

#define NVIC_VECTOR_ALIGNMENT (512UL)

mh_status_t nvic_vector_table_set(uint32_t address)
{
    if ((address & (NVIC_VECTOR_ALIGNMENT - 1UL)) != 0UL) {
        return MH_ERR_PARAM;
    }

    SCB->VTOR = address;
    __DSB();
    __ISB();
    return MH_OK;
}

#define NVIC_LP_ALL_MASK (NVIC_LP_SLEEPONEXIT | NVIC_LP_SLEEPDEEP | NVIC_LP_SEVONPEND)

void nvic_system_lp_enable(nvic_lp_mask_t mode)
{
    SCB->SCR |= (mode & NVIC_LP_ALL_MASK);
}

void nvic_system_lp_disable(nvic_lp_mask_t mode)
{
    SCB->SCR &= ~(mode & NVIC_LP_ALL_MASK);
}
