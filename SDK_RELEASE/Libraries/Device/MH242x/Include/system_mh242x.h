/**
 * @file    system_mh242x.h
 * @brief   CMSIS Cortex-M4 system initialization interface for MH242x series MCUs.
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

#ifndef SYSTEM_MH242X_H
#define SYSTEM_MH242X_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

extern uint32_t SystemCoreClock; /*!< Current system core clock frequency in Hz */

/**
 * @brief  Initialize the FPU, reset RCC registers, and configure vector table offset.
 */
void SystemInit(void);

/**
 * @brief  Recompute SystemCoreClock from the active RCC register settings.
 */
void SystemCoreClockUpdate(void);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_MH242X_H */
