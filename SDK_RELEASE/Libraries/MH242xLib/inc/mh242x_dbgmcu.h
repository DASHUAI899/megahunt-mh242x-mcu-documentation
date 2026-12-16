/**
 * @file    mh242x_dbgmcu.h
 * @brief   Debug MCU peripheral driver interface for MH242x series MCUs.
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

#ifndef MH242X_DBGMCU_H
#define MH242X_DBGMCU_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Low-power mode debug bitmasks (DBGMCU->cr) */
#define DBGMCU_LOWPOWER_SLEEP        MH_BIT(0U)
#define DBGMCU_LOWPOWER_STOP         MH_BIT(1U)
#define DBGMCU_LOWPOWER_STANDBY      MH_BIT(2U)
typedef uint32_t dbgmcu_lowpower_mask_t;

/* APB1 peripheral freeze bitmasks (DBGMCU->apb1fz) */
#define DBGMCU_APB1_TIM2_STOP        MH_BIT(0U)
#define DBGMCU_APB1_TIM3_STOP        MH_BIT(1U)
#define DBGMCU_APB1_TIM4_STOP        MH_BIT(2U)
#define DBGMCU_APB1_TIM5_STOP        MH_BIT(3U)
#define DBGMCU_APB1_TIM6_STOP        MH_BIT(4U)
#define DBGMCU_APB1_TIM7_STOP        MH_BIT(5U)
#define DBGMCU_APB1_TIM12_STOP       MH_BIT(6U)
#define DBGMCU_APB1_TIM13_STOP       MH_BIT(7U)
#define DBGMCU_APB1_TIM14_STOP       MH_BIT(8U)
#define DBGMCU_APB1_RTC_STOP         MH_BIT(10U)
#define DBGMCU_APB1_WWDG_STOP        MH_BIT(11U)
#define DBGMCU_APB1_IWDG_STOP        MH_BIT(12U)
#define DBGMCU_APB1_I2C1_SMBUS_STOP  MH_BIT(21U)
#define DBGMCU_APB1_I2C2_SMBUS_STOP  MH_BIT(22U)
#define DBGMCU_APB1_I2C3_SMBUS_STOP  MH_BIT(23U)
#define DBGMCU_APB1_CAN1_STOP        MH_BIT(25U)
#define DBGMCU_APB1_CAN2_STOP        MH_BIT(26U)
typedef uint32_t dbgmcu_apb1_mask_t;

/* APB2 peripheral freeze bitmasks (DBGMCU->apb2fz) */
#define DBGMCU_APB2_TIM1_STOP        MH_BIT(0U)
#define DBGMCU_APB2_TIM8_STOP        MH_BIT(1U)
#define DBGMCU_APB2_TIM9_STOP        MH_BIT(16U)
#define DBGMCU_APB2_TIM10_STOP       MH_BIT(17U)
#define DBGMCU_APB2_TIM11_STOP       MH_BIT(18U)
typedef uint32_t dbgmcu_apb2_mask_t;

/**
 * @brief  Get DBGMCU rev id.
 * @retval Operation result (uint32_t).
 */
uint32_t dbgmcu_rev_id_get(void);
/**
 * @brief  Get DBGMCU dev id.
 * @retval Operation result (uint32_t).
 */
uint32_t dbgmcu_dev_id_get(void);

/**
 * @brief  Enable DBGMCU lowpower.
 * @param  mode  Parameter mode.
 */
void dbgmcu_lowpower_enable(dbgmcu_lowpower_mask_t mode);
/**
 * @brief  Disable DBGMCU lowpower.
 * @param  mode  Parameter mode.
 */
void dbgmcu_lowpower_disable(dbgmcu_lowpower_mask_t mode);

/**
 * @brief  Enable DBGMCU apb1 freeze.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void dbgmcu_apb1_freeze_enable(dbgmcu_apb1_mask_t periph);
/**
 * @brief  Disable DBGMCU apb1 freeze.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void dbgmcu_apb1_freeze_disable(dbgmcu_apb1_mask_t periph);

/**
 * @brief  Enable DBGMCU apb2 freeze.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void dbgmcu_apb2_freeze_enable(dbgmcu_apb2_mask_t periph);
/**
 * @brief  Disable DBGMCU apb2 freeze.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void dbgmcu_apb2_freeze_disable(dbgmcu_apb2_mask_t periph);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_DBGMCU_H */
