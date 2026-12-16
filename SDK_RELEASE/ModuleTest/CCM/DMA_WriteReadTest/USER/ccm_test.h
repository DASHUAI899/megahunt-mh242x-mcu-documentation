/**
 * @file    ccm_test.h
 * @brief   CCM DMA read/write test declarations.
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

#ifndef CCM_TEST_H
#define CCM_TEST_H

#include <stdio.h>
#include <string.h>
#include "mh242x.h"

#include "bsp_delay.h"
#include "bsp_log.h"
#define START_ADDRESS_CCM  0x10000000UL
#define END_ADDRESS_CCM    0x10010000UL
#define START_ADDRESS_CCM2 0x10010000UL
#define END_ADDRESS_CCM2   0x10020000UL

typedef enum {
    BYTE_WIDTH     = 1,
    HALFWORD_WIDTH = 2,
    WORD_WIDTH     = 3
} ccm_width_t;

void CCM_Test(void);

#endif /* CCM_TEST_H */
