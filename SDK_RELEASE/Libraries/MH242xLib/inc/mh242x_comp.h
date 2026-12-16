/**
 * @file    mh242x_comp.h
 * @brief   Analog Comparator (COMP) driver interface for MH242x series MCUs.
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

#ifndef MH242X_COMP_H
#define MH242X_COMP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

typedef enum {
    COMP_1 = 0U,
    COMP_2 = 1U,
    COMP_3 = 2U,
    COMP_4 = 3U
} comp_id_t;

/* Positive input selection (CSR bits [6:4]) */
#define COMP_INP_0          (0x00UL)
#define COMP_INP_1          (0x10UL)
#define COMP_INP_2          (0x20UL)
#define COMP_INP_3          (0x30UL)
#define COMP_INP_4          (0x40UL)
#define COMP_INP_5          (0x50UL)
#define COMP_INP_6          (0x60UL)
#define COMP_INP_7          (0x70UL)

/* Negative input selection (CTRL bits [27:24] for COMP1/3, [31:28] for COMP2/4) */
#define COMP_INN_0          (0x00000000UL)
#define COMP_INN_1          (0x01000000UL)
#define COMP_INN_2          (0x02000000UL)
#define COMP_INN_3          (0x03000000UL)
#define COMP_INN_4          (0x04000000UL)
#define COMP_INN_5          (0x05000000UL)
#define COMP_INN_6          (0x06000000UL)
#define COMP_INN_7          (0x07000000UL)
#define COMP_INN_8          (0x08000000UL)
#define COMP_INN_9          (0x09000000UL)
#define COMP_INN_10         (0x0A000000UL)
#define COMP_INN_11         (0x0B000000UL)
#define COMP_INN_12         (0x0C000000UL)
#define COMP_INN_13         (0x0D000000UL)
#define COMP_INN_14         (0x0E000000UL)
#define COMP_INN_15         (0x0F000000UL)

/* Output redirection */
#define COMP_OUT_NONE       (0x0000UL)

/* Output polarity */
#define COMP_POL_NORMAL     (0x0000UL)
#define COMP_POL_INVERTED   (0x0800UL)

/* Hysteresis */
#define COMP_HYST_NONE      (0x0000UL)
#define COMP_HYST_LOW       (0x1000UL)
#define COMP_HYST_MEDIUM    (0x2000UL)
#define COMP_HYST_HIGH      (0x3000UL)

/* Power / speed mode */
#define COMP_MODE_HIGH      (0x0000UL)
#define COMP_MODE_MEDIUM    (0x0004UL)
#define COMP_MODE_LOW       (0x0008UL)
#define COMP_MODE_ULTRALOW  (0x000CUL)

typedef struct {
    uint32_t input_p;
    uint32_t input_n;
    uint32_t output;
    uint32_t polarity;
    uint32_t hysteresis;
    uint32_t mode;
} comp_cfg_t;

/**
 * @brief  Reset COMP peripheral to its default state.
 */
void comp_deinit(void);
/**
 * @brief  Fill COMP configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void comp_cfg_default(comp_cfg_t *cfg);
/**
 * @brief  Initialize COMP peripheral according to cfg.
 * @param  comp  Parameter comp.
 * @param  cfg  Pointer to the module configuration structure.
 */
void comp_init(comp_id_t comp, const comp_cfg_t *cfg);
/**
 * @brief  Enable COMP peripheral.
 * @param  comp  Parameter comp.
 */
void comp_enable(comp_id_t comp);
/**
 * @brief  Disable COMP peripheral.
 * @param  comp  Parameter comp.
 */
void comp_disable(comp_id_t comp);
/**
 * @brief  Get COMP output.
 * @param  comp  Parameter comp.
 * @retval true if active/set, false otherwise.
 */
bool comp_output_get(comp_id_t comp);

/** @brief Select window mode for the comparator pair ending at COMP_2 or COMP_4. */
mh_status_t comp_window_config(comp_id_t upper, bool enable);
/** @brief Lock the selected comparator's control fields until reset. */
mh_status_t comp_lock(comp_id_t comp);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_COMP_H */
