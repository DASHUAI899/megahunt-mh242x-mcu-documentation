/**
 * @file    bsp_delay.h
 * @brief   SysTick-based blocking delay helper interface.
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

#ifndef BSP_DELAY_H
#define BSP_DELAY_H

#include "mh242x.h"

void delay_init(void);
void delay_us(uint32_t us);
void delay_ms(uint16_t ms);

#endif /* BSP_DELAY_H */
