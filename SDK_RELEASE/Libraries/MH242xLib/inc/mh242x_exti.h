/**
 * @file    mh242x_exti.h
 * @brief   External Interrupt/Event Controller (EXTI) driver interface for MH242x series MCUs.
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

#ifndef MH242X_EXTI_H
#define MH242X_EXTI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* EXTI line bitmasks (0..22) */
#define EXTI_LINE_0   MH_BIT(0U)
#define EXTI_LINE_1   MH_BIT(1U)
#define EXTI_LINE_2   MH_BIT(2U)
#define EXTI_LINE_3   MH_BIT(3U)
#define EXTI_LINE_4   MH_BIT(4U)
#define EXTI_LINE_5   MH_BIT(5U)
#define EXTI_LINE_6   MH_BIT(6U)
#define EXTI_LINE_7   MH_BIT(7U)
#define EXTI_LINE_8   MH_BIT(8U)
#define EXTI_LINE_9   MH_BIT(9U)
#define EXTI_LINE_10  MH_BIT(10U)
#define EXTI_LINE_11  MH_BIT(11U)
#define EXTI_LINE_12  MH_BIT(12U)
#define EXTI_LINE_13  MH_BIT(13U)
#define EXTI_LINE_14  MH_BIT(14U)
#define EXTI_LINE_15  MH_BIT(15U)
#define EXTI_LINE_16  MH_BIT(16U)
#define EXTI_LINE_17  MH_BIT(17U)
#define EXTI_LINE_18  MH_BIT(18U)
#define EXTI_LINE_19  MH_BIT(19U)
#define EXTI_LINE_20  MH_BIT(20U)
#define EXTI_LINE_21  MH_BIT(21U)
#define EXTI_LINE_22  MH_BIT(22U)
typedef uint32_t exti_line_mask_t;
#define EXTI_LINE_23  MH_BIT(23U)
#define EXTI_LINE_24  MH_BIT(24U)
#define EXTI_LINE_25  MH_BIT(25U)
#define EXTI_LINE_26  MH_BIT(26U)  /*!< COMP4 wakeup event */

/**
 * @brief EXTI operating mode.
 */
typedef enum {
    EXTI_MODE_INTERRUPT = 0U,
    EXTI_MODE_EVENT     = 1U
} exti_mode_t;

/**
 * @brief EXTI trigger edge selection.
 */
typedef enum {
    EXTI_TRIG_RISING         = 0U,
    EXTI_TRIG_FALLING        = 1U,
    EXTI_TRIG_RISING_FALLING = 2U
} exti_trigger_t;

/**
 * @brief EXTI line configuration structure.
 */
typedef struct {
    exti_line_mask_t line;  /*!< Bitmask of EXTI_LINE_0 .. EXTI_LINE_26 */
    exti_mode_t    mode;    /*!< Interrupt or event mode */
    exti_trigger_t trigger; /*!< Rising, falling, or both edges */
    bool           enable;  /*!< Enable or disable the selected line */
} exti_cfg_t;

/**
 * @brief  Reset EXTI peripheral to its default state.
 */
void exti_deinit(void);
/**
 * @brief  Fill EXTI configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void exti_cfg_default(exti_cfg_t *cfg);
/**
 * @brief  Initialize EXTI peripheral according to cfg.
 * @param  cfg  Pointer to the module configuration structure.
 */
void exti_init(const exti_cfg_t *cfg);
/**
 * @brief  EXTI sw trigger operation.
 * @param  line  Parameter line.
 */
void exti_sw_trigger(exti_line_mask_t line);
/**
 * @brief  Check whether the specified EXTI status flag is set.
 * @param  line  Parameter line.
 * @retval true if active/set, false otherwise.
 */
bool exti_flag_get(exti_line_mask_t line);
/**
 * @brief  Clear the specified EXTI status flags.
 * @param  line  Parameter line.
 */
void exti_flag_clear(exti_line_mask_t line);
/**
 * @brief  Check whether the specified EXTI interrupt flag is active.
 * @param  line  Parameter line.
 * @retval true if active/set, false otherwise.
 */
bool exti_it_flag_get(exti_line_mask_t line);
/**
 * @brief  Clear the specified EXTI interrupt pending flags.
 * @param  line  Parameter line.
 */
void exti_it_flag_clear(exti_line_mask_t line);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_EXTI_H */
