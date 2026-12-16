/**
 * @file    bsp_log.h
 * @brief   Leveled logging macros for MH242x board examples.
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

#ifndef BSP_LOG_H
#define BSP_LOG_H

#include <stdio.h>

#define BSP_LOG_NONE 0
#define BSP_LOG_ERR  1
#define BSP_LOG_INFO 2
#define BSP_LOG_DBG  3

#ifndef BSP_LOG_LEVEL
#define BSP_LOG_LEVEL BSP_LOG_INFO
#endif

#define bsp_log_err(...)  do { if (BSP_LOG_LEVEL >= BSP_LOG_ERR)  printf(__VA_ARGS__); } while (0)
#define bsp_log_info(...) do { if (BSP_LOG_LEVEL >= BSP_LOG_INFO) printf(__VA_ARGS__); } while (0)
#define bsp_log_dbg(...)  do { if (BSP_LOG_LEVEL >= BSP_LOG_DBG)  printf(__VA_ARGS__); } while (0)

#endif /* BSP_LOG_H */
