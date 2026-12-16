/**
 * @file    mh242x_rng.h
 * @brief   Random Number Generator (RNG) driver interface for MH242x series MCUs.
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

#ifndef MH242X_RNG_H
#define MH242X_RNG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

#define RNG_FLAG_DRDY   RNG_SR_DRDY_MASK
#define RNG_FLAG_CECS   RNG_SR_CECS_MASK
#define RNG_FLAG_SECS   RNG_SR_SECS_MASK
#define RNG_FLAG_CEIS   RNG_SR_CEIS_MASK
#define RNG_FLAG_SEIS   RNG_SR_SEIS_MASK
typedef uint32_t rng_flag_mask_t;

/**
 * @brief  Reset RNG peripheral to its default state.
 */
void     rng_deinit(void);
/**
 * @brief  Enable RNG peripheral.
 */
void     rng_enable(void);
/**
 * @brief  Disable RNG peripheral.
 */
void     rng_disable(void);
/**
 * @brief  Get RNG data.
 * @retval Operation result (uint32_t).
 */
uint32_t rng_data_get(void);
/**
 * @brief  Check whether the specified RNG status flag is set.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool     rng_flag_get(rng_flag_mask_t flag);

#define RNG_IT_DRDY RNG_SR_DRDY_MASK
#define RNG_IT_CEIS RNG_SR_CEIS_MASK
#define RNG_IT_SEIS RNG_SR_SEIS_MASK
typedef uint32_t rng_it_mask_t;

/** @brief Enable RNG interrupts. */
void rng_it_enable(void);
/** @brief Disable RNG interrupts. */
void rng_it_disable(void);
/** @brief Check whether an enabled RNG interrupt source (DRDY, CEIS, SEIS) is active. */
bool rng_it_flag_get(rng_it_mask_t it);
/** @brief Selectively clear latched RNG_IT_CEIS and/or RNG_IT_SEIS flags. Read data to clear DRDY. */
void rng_flag_clear(rng_it_mask_t flags);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_RNG_H */
