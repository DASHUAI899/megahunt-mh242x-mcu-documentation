/**
 * @file    mh242x_nvic.h
 * @brief   NVIC and SysTick helper driver interface for MH242x series MCUs.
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

#ifndef MH242X_NVIC_H
#define MH242X_NVIC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/**
 * @brief NVIC priority grouping modes (PRIGROUP values for Cortex-M4).
 */
typedef enum {
    NVIC_PRIO_GROUP_0 = 7U, /*!< 0 bits preemption, 4 bits subpriority */
    NVIC_PRIO_GROUP_1 = 6U, /*!< 1 bit  preemption, 3 bits subpriority */
    NVIC_PRIO_GROUP_2 = 5U, /*!< 2 bits preemption, 2 bits subpriority */
    NVIC_PRIO_GROUP_3 = 4U, /*!< 3 bits preemption, 1 bit  subpriority */
    NVIC_PRIO_GROUP_4 = 3U  /*!< 4 bits preemption, 0 bits subpriority */
} nvic_prio_group_t;

/**
 * @brief SysTick clock source selection.
 */
typedef enum {
    SYSTICK_CLK_HCLK_DIV8 = 0U, /*!< AHB clock divided by 8 */
    SYSTICK_CLK_HCLK      = 1U  /*!< Processor AHB clock */
} systick_clk_src_t;

/**
 * @brief  Set the NVIC priority grouping.
 * @param  group  Priority grouping mode.
 */
void nvic_priority_group_set(nvic_prio_group_t group);

/**
 * @brief  Configure priority and enable the specified peripheral interrupt.
 * @param  irqn          Peripheral interrupt number.
 * @param  preempt_prio  Preemption priority level.
 * @param  sub_prio      Subpriority level.
 */
void nvic_irq_enable(IRQn_Type irqn, uint8_t preempt_prio, uint8_t sub_prio);

/**
 * @brief  Disable the specified peripheral interrupt.
 * @param  irqn  Peripheral interrupt number.
 */
void nvic_irq_disable(IRQn_Type irqn);

/**
 * @brief  Configure the SysTick timer clock source.
 * @param  source  Clock source selection.
 */
void systick_clock_source_set(systick_clk_src_t source);

/** @brief Relocate the vector table to a 512-byte-aligned address.
 *  @return MH_ERR_PARAM if the address is misaligned.
 */
mh_status_t nvic_vector_table_set(uint32_t address);

/* Cortex-M4 System Control Register (SCB->SCR) low-power mode bitmasks */
#define NVIC_LP_SLEEPONEXIT SCB_SCR_SLEEPONEXIT_Msk
#define NVIC_LP_SLEEPDEEP   SCB_SCR_SLEEPDEEP_Msk
#define NVIC_LP_SEVONPEND   SCB_SCR_SEVONPEND_Msk
typedef uint32_t nvic_lp_mask_t;

/** @brief Enable selected system low-power behavior bits in SCB->SCR. */
void nvic_system_lp_enable(nvic_lp_mask_t mode);
/** @brief Disable selected system low-power behavior bits in SCB->SCR. */
void nvic_system_lp_disable(nvic_lp_mask_t mode);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_NVIC_H */
