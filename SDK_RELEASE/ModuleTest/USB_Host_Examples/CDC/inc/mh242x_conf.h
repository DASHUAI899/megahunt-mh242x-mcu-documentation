/**
 * @file    mh242x_conf.h
 * @brief   Peripheral driver selection for this example project.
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

#ifndef MH242X_CONF_H
#define MH242X_CONF_H

#include "mh242x_dma.h"
#include "mh242x_exti.h"
#include "mh242x_flash.h"
#include "mh242x_fsmc.h"
#include "mh242x_gpio.h"
#include "mh242x_i2c.h"
#include "mh242x_nvic.h"
#include "mh242x_ospi.h"
#include "mh242x_pwr.h"
#include "mh242x_rcc.h"
#include "mh242x_sdio.h"
#include "mh242x_spi.h"
#include "mh242x_syscfg.h"
#include "mh242x_tim.h"
#include "mh242x_usart.h"


#ifndef MH242X_SPL_COMPAT_TYPES
#define MH242X_SPL_COMPAT_TYPES
typedef enum { RESET = 0, SET = !RESET } FlagStatus, ITStatus;
typedef enum { DISABLE = 0, ENABLE = !DISABLE } FunctionalState;
typedef enum { ERROR = 0, SUCCESS = !ERROR } ErrorStatus;
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t  u8;
#endif

#endif /* MH242X_CONF_H */
