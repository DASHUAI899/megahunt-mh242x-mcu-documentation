/**
 * @file    mh242x_opamp.c
 * @brief   Operational Amplifier (OPAMP) driver implementation for MH242x series MCUs.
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

#include "mh242x_opamp.h"

#define OPAMP_CTRL_EN_MASK       MH_BIT(0U)
#define OPAMP_CTRL_SPEED_MASK    MH_BIT(1U)
#define OPAMP_CTRL_VM_MASK       (0x03UL << 21U)
#define OPAMP_CTRL_VP_MASK       (0x03UL << 23U)
#define OPAMP_CTRL_PGA_MASK      (0x1FUL << 25U)
#define OPAMP_CTRL_OUT_MASK      MH_BIT(30U)
#define OPAMP_CTRL_CFG_MASK      (OPAMP_CTRL_SPEED_MASK | OPAMP_CTRL_VM_MASK | \
                                  OPAMP_CTRL_VP_MASK | OPAMP_CTRL_PGA_MASK | OPAMP_CTRL_OUT_MASK)

void opamp_cfg_default(opamp_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->pga_gain = OPAMP_PGA_GAIN_NONINV_2;
    cfg->vp_sel   = OPAMP_VP_VINP0;
    cfg->vm_sel   = OPAMP_VM_VINM0;
    cfg->out_sel  = OPAMP_OUT_PAD;
    cfg->speed    = OPAMP_SPEED_NORMAL;
}

void opamp_init(opamp_reg_t *opamp, const opamp_cfg_t *cfg)
{
    uint32_t val;

    if ((opamp == NULL) || (cfg == NULL)) {
        return;
    }
    val = (uint32_t)cfg->vm_sel | (uint32_t)cfg->vp_sel |
          (uint32_t)cfg->speed | (uint32_t)cfg->pga_gain | (uint32_t)cfg->out_sel;
    MH_REG_MOD(opamp->ctrl, OPAMP_CTRL_CFG_MASK, val & OPAMP_CTRL_CFG_MASK);
}

void opamp_enable(opamp_reg_t *opamp)
{
    if (opamp != NULL) {
        MH_REG_SET(opamp->ctrl, OPAMP_CTRL_EN_MASK);
    }
}

void opamp_disable(opamp_reg_t *opamp)
{
    if (opamp != NULL) {
        MH_REG_CLR(opamp->ctrl, OPAMP_CTRL_EN_MASK);
    }
}

void opamp_pga_gain_set(opamp_reg_t *opamp, opamp_pga_gain_t gain)
{
    if (opamp != NULL) {
        MH_REG_MOD(opamp->ctrl, OPAMP_CTRL_PGA_MASK, (uint32_t)gain & OPAMP_CTRL_PGA_MASK);
    }
}

void opamp_vp_sel_set(opamp_reg_t *opamp, opamp_vp_sel_t vp_sel)
{
    if (opamp != NULL) {
        MH_REG_MOD(opamp->ctrl, OPAMP_CTRL_VP_MASK, (uint32_t)vp_sel & OPAMP_CTRL_VP_MASK);
    }
}

void opamp_vm_sel_set(opamp_reg_t *opamp, opamp_vm_sel_t vm_sel)
{
    if (opamp != NULL) {
        MH_REG_MOD(opamp->ctrl, OPAMP_CTRL_VM_MASK, (uint32_t)vm_sel & OPAMP_CTRL_VM_MASK);
    }
}

void opamp_out_sel_set(opamp_reg_t *opamp, opamp_out_sel_t out_sel)
{
    if (opamp != NULL) {
        MH_REG_MOD(opamp->ctrl, OPAMP_CTRL_OUT_MASK, (uint32_t)out_sel & OPAMP_CTRL_OUT_MASK);
    }
}

void opamp_speed_set(opamp_reg_t *opamp, opamp_speed_t speed)
{
    if (opamp != NULL) {
        MH_REG_MOD(opamp->ctrl, OPAMP_CTRL_SPEED_MASK, (uint32_t)speed & OPAMP_CTRL_SPEED_MASK);
    }
}
