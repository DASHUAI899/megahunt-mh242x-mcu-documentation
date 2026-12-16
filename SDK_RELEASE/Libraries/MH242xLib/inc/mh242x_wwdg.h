/**
 * @file    mh242x_wwdg.h
 * @brief   Window Watchdog (WWDG) driver interface for MH242x series MCUs.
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

#ifndef MH242X_WWDG_H
#define MH242X_WWDG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

typedef enum {
    WWDG_PRESCALER_1 = (0x0UL << 7U),
    WWDG_PRESCALER_2 = (0x1UL << 7U),
    WWDG_PRESCALER_4 = (0x2UL << 7U),
    WWDG_PRESCALER_8 = (0x3UL << 7U)
} wwdg_prescaler_t;

/**
 * @brief  Reset WWDG peripheral to its default state.
 */
void wwdg_deinit(void);
/**
 * @brief  Set WWDG prescaler.
 * @param  prescaler  Parameter prescaler.
 */
void wwdg_prescaler_set(wwdg_prescaler_t prescaler);
/**
 * @brief  Set WWDG window.
 * @param  window  7-bit window value (0x40..0x7F).
 */
void wwdg_window_set(uint8_t window);
/**
 * @brief  Set WWDG counter.
 * @param  counter  7-bit down-counter value (0x40..0x7F).
 */
void wwdg_counter_set(uint8_t counter);
/**
 * @brief  Enable WWDG peripheral.
 * @param  counter  7-bit down-counter value (0x40..0x7F).
 */
void wwdg_enable(uint8_t counter);
/**
 * @brief  Enable WWDG ewi.
 */
void wwdg_ewi_enable(void);
/**
 * @brief  Check whether the specified WWDG status flag is set.
 * @retval true if active/set, false otherwise.
 */
bool wwdg_flag_get(void);
/**
 * @brief  Clear the specified WWDG status flags.
 */
void wwdg_flag_clear(void);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_WWDG_H */
