/**
 * @file    mh242x_syscfg.h
 * @brief   System Configuration Controller (SYSCFG) driver interface for MH242x series MCUs.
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

#ifndef MH242X_SYSCFG_H
#define MH242X_SYSCFG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/**
 * @brief GPIO port index for EXTI line routing.
 */
typedef enum {
    SYSCFG_EXTI_PORT_A = 0U,
    SYSCFG_EXTI_PORT_B = 1U,
    SYSCFG_EXTI_PORT_C = 2U,
    SYSCFG_EXTI_PORT_D = 3U,
    SYSCFG_EXTI_PORT_E = 4U,
    SYSCFG_EXTI_PORT_F = 5U,
    SYSCFG_EXTI_PORT_G = 6U,
    SYSCFG_EXTI_PORT_H = 7U,
    SYSCFG_EXTI_PORT_I = 8U,
    SYSCFG_EXTI_PORT_J = 9U,
    SYSCFG_EXTI_PORT_K = 10U
} syscfg_exti_port_t;

/**
 * @brief  Reset SYSCFG peripheral to its default state.
 */
void syscfg_deinit(void);
/**
 * @brief  Configure SYSCFG exti line.
 * @param  port  Parameter port.
 * @param  pin_num  Parameter pin_num.
 */
void syscfg_exti_line_config(syscfg_exti_port_t port, uint8_t pin_num);
/**
 * @brief  Set SYSCFG eth media interface.
 * @param  use_rmii  Parameter use_rmii.
 */
void syscfg_eth_media_interface_set(bool use_rmii);

typedef enum {
    SYSCFG_MEM_MAIN_FLASH = 0U,
    SYSCFG_MEM_SYSTEM_FLASH = 1U,
    SYSCFG_MEM_FSMC = 2U,
    SYSCFG_MEM_SRAM = 3U
} syscfg_mem_map_t;

/** @brief Select the memory mapped at address zero. */
void syscfg_memory_remap_set(syscfg_mem_map_t memory);

/** @brief Select swapped internal Flash bank addresses. Execute from unaffected memory. */
void syscfg_flash_bank_swap_set(bool enable);

/** @brief Enable the I/O compensation cell (SYSCFG->cmpcr.CMP_PD = 1). */
void syscfg_compensation_cell_enable(void);

/** @brief Disable the I/O compensation cell (SYSCFG->cmpcr.CMP_PD = 0). */
void syscfg_compensation_cell_disable(void);

/** @brief Check whether the I/O compensation cell is ready (SYSCFG->cmpcr.READY). */
bool syscfg_compensation_cell_ready_get(void);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_SYSCFG_H */
