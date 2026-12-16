/**
 * @file    mh242x_it.c
 * @brief   Cortex-M4 exception handlers with fault logging for MPU example.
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

#include "mh242x_it.h"
#include "bsp_delay.h"
#include "bsp_log.h"

void NMI_Handler(void) {}
void HardFault_Handler(void) { bsp_log_err("%s\n", __func__); while (1) {} }
void MemManage_Handler(void) { bsp_log_info("%s\n", __func__); while (1) {} }
void BusFault_Handler(void)  { bsp_log_err("%s\n", __func__); while (1) {} }
void UsageFault_Handler(void){ while (1) {} }
void SVC_Handler(void) {}
void DebugMon_Handler(void) {}
void PendSV_Handler(void) {}
void SysTick_Handler(void) {}
