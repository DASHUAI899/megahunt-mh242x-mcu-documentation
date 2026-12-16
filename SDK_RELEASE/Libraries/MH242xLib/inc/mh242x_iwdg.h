/**
 * @file    mh242x_iwdg.h
 * @brief   Independent Watchdog (IWDG) driver interface for MH242x series MCUs.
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

#ifndef MH242X_IWDG_H
#define MH242X_IWDG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

typedef enum {
    IWDG_PRESCALER_4   = 0x00U,
    IWDG_PRESCALER_8   = 0x01U,
    IWDG_PRESCALER_16  = 0x02U,
    IWDG_PRESCALER_32  = 0x03U,
    IWDG_PRESCALER_64  = 0x04U,
    IWDG_PRESCALER_128 = 0x05U,
    IWDG_PRESCALER_256 = 0x06U
} iwdg_prescaler_t;

#define IWDG_FLAG_PVU    MH_BIT(0U)
#define IWDG_FLAG_RVU    MH_BIT(1U)
typedef uint32_t iwdg_flag_mask_t;

/**
 * @brief  Enable IWDG write access.
 */
void iwdg_write_access_enable(void);
/**
 * @brief  Disable IWDG write access.
 */
void iwdg_write_access_disable(void);
/**
 * @brief  Set IWDG prescaler.
 * @param  prescaler  Parameter prescaler.
 */
void iwdg_prescaler_set(iwdg_prescaler_t prescaler);
/**
 * @brief  Set IWDG reload.
 * @param  reload  12-bit reload value (0x000..0xFFF).
 */
void iwdg_reload_set(uint16_t reload);
/**
 * @brief  IWDG reload operation.
 */
void iwdg_reload(void);
/**
 * @brief  Enable IWDG peripheral.
 */
void iwdg_enable(void);
/**
 * @brief  Check whether the specified IWDG status flag is set.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool iwdg_flag_get(iwdg_flag_mask_t flag);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_IWDG_H */
