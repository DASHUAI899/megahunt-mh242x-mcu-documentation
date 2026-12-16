/**
 * @file    mh242x_opamp.h
 * @brief   Operational Amplifier (OPAMP) driver interface for MH242x series MCUs.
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

#ifndef MH242X_OPAMP_H
#define MH242X_OPAMP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

typedef enum {
    OPAMP_PGA_GAIN_NONINV_2         = (0x00UL << 25U),
    OPAMP_PGA_GAIN_NONINV_4         = (0x01UL << 25U),
    OPAMP_PGA_GAIN_NONINV_8         = (0x02UL << 25U),
    OPAMP_PGA_GAIN_NONINV_16        = (0x03UL << 25U),
    OPAMP_PGA_GAIN_NONINV_32        = (0x04UL << 25U),
    OPAMP_PGA_GAIN_NONINV_64        = (0x05UL << 25U),
    OPAMP_PGA_GAIN_INV_1            = (0x08UL << 25U),
    OPAMP_PGA_GAIN_INV_3            = (0x09UL << 25U),
    OPAMP_PGA_GAIN_INV_7            = (0x0AUL << 25U),
    OPAMP_PGA_GAIN_INV_15           = (0x0BUL << 25U),
    OPAMP_PGA_GAIN_INV_31           = (0x0CUL << 25U),
    OPAMP_PGA_GAIN_INV_63           = (0x0DUL << 25U),
    OPAMP_PGA_GAIN_NONINV_FILTER_2  = (0x10UL << 25U),
    OPAMP_PGA_GAIN_NONINV_FILTER_4  = (0x11UL << 25U),
    OPAMP_PGA_GAIN_NONINV_FILTER_8  = (0x12UL << 25U),
    OPAMP_PGA_GAIN_NONINV_FILTER_16 = (0x13UL << 25U),
    OPAMP_PGA_GAIN_NONINV_FILTER_32 = (0x14UL << 25U),
    OPAMP_PGA_GAIN_NONINV_FILTER_64 = (0x15UL << 25U),
    OPAMP_PGA_GAIN_INV_FILTER_1     = (0x18UL << 25U),
    OPAMP_PGA_GAIN_INV_FILTER_3     = (0x19UL << 25U),
    OPAMP_PGA_GAIN_INV_FILTER_7     = (0x1AUL << 25U),
    OPAMP_PGA_GAIN_INV_FILTER_15    = (0x1BUL << 25U),
    OPAMP_PGA_GAIN_INV_FILTER_31    = (0x1CUL << 25U),
    OPAMP_PGA_GAIN_INV_FILTER_63    = (0x1DUL << 25U)
} opamp_pga_gain_t;

typedef enum {
    OPAMP_VP_VINP0 = (0x00UL << 23U),
    OPAMP_VP_VINP1 = (0x01UL << 23U),
    OPAMP_VP_DAC   = (0x02UL << 23U)
} opamp_vp_sel_t;

typedef enum {
    OPAMP_VM_VINM0    = (0x00UL << 21U),
    OPAMP_VM_VINM1    = (0x01UL << 21U),
    OPAMP_VM_PGA      = (0x02UL << 21U),
    OPAMP_VM_FOLLOWER = (0x03UL << 21U)
} opamp_vm_sel_t;

typedef enum {
    OPAMP_OUT_PAD    = (0x00UL << 30U),
    OPAMP_OUT_BYPASS = (0x01UL << 30U)
} opamp_out_sel_t;

typedef enum {
    OPAMP_SPEED_NORMAL = (0x00UL << 1U),
    OPAMP_SPEED_HIGH   = (0x01UL << 1U)
} opamp_speed_t;

typedef struct {
    opamp_pga_gain_t pga_gain;
    opamp_vp_sel_t   vp_sel;
    opamp_vm_sel_t   vm_sel;
    opamp_out_sel_t  out_sel;
    opamp_speed_t    speed;
} opamp_cfg_t;

/**
 * @brief  Fill OPAMP configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void opamp_cfg_default(opamp_cfg_t *cfg);
/**
 * @brief  Initialize OPAMP peripheral according to cfg.
 * @param  opamp  Parameter opamp.
 * @param  cfg  Pointer to the module configuration structure.
 */
void opamp_init(opamp_reg_t *opamp, const opamp_cfg_t *cfg);
/**
 * @brief  Enable OPAMP peripheral.
 * @param  opamp  Parameter opamp.
 */
void opamp_enable(opamp_reg_t *opamp);
/**
 * @brief  Disable OPAMP peripheral.
 * @param  opamp  Parameter opamp.
 */
void opamp_disable(opamp_reg_t *opamp);
/**
 * @brief  Set OPAMP pga gain.
 * @param  opamp  Parameter opamp.
 * @param  gain  Parameter gain.
 */
void opamp_pga_gain_set(opamp_reg_t *opamp, opamp_pga_gain_t gain);
/**
 * @brief  Set OPAMP vp sel.
 * @param  opamp  Parameter opamp.
 * @param  vp_sel  Parameter vp_sel.
 */
void opamp_vp_sel_set(opamp_reg_t *opamp, opamp_vp_sel_t vp_sel);
/**
 * @brief  Set OPAMP vm sel.
 * @param  opamp  Parameter opamp.
 * @param  vm_sel  Parameter vm_sel.
 */
void opamp_vm_sel_set(opamp_reg_t *opamp, opamp_vm_sel_t vm_sel);
/**
 * @brief  Set OPAMP out sel.
 * @param  opamp  Parameter opamp.
 * @param  out_sel  Parameter out_sel.
 */
void opamp_out_sel_set(opamp_reg_t *opamp, opamp_out_sel_t out_sel);
/**
 * @brief  Set OPAMP speed.
 * @param  opamp  Parameter opamp.
 * @param  speed  Parameter speed.
 */
void opamp_speed_set(opamp_reg_t *opamp, opamp_speed_t speed);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_OPAMP_H */
