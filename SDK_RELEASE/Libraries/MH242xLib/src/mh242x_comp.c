/**
 * @file    mh242x_comp.c
 * @brief   Analog Comparator (COMP) driver implementation for MH242x series MCUs.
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

#include "mh242x_comp.h"

#define COMP_CSR_CFG_MASK      (0x00003FFEUL)
#define COMP_OUT_MASK_LOW      (0x00000700UL)
#define COMP_OUT_HI_POS        (11U)
#define COMP_OUT_MASK_HIGH     (0x00001800UL)
#define COMP_OUT_LEVEL_BIT     (0x00004000UL)
#define COMP_CSR_EVEN_SHIFT    (16U)
#define COMP_CTRL_OUT1_POS     (6U)
#define COMP_CTRL_OUT1_MASK    (0x3UL << COMP_CTRL_OUT1_POS)
#define COMP_CTRL_OUT2_POS     (8U)
#define COMP_CTRL_OUT2_MASK    (0x3UL << COMP_CTRL_OUT2_POS)
#define COMP_CTRL_INN1_POS     (24U)
#define COMP_CTRL_INN1_MASK    (0xFUL << COMP_CTRL_INN1_POS)
#define COMP_CTRL_INN2_POS     (28U)
#define COMP_CTRL_INN2_MASK    (0xFUL << COMP_CTRL_INN2_POS)
#define COMP_CTRL_INN2_SHIFT   (COMP_CTRL_INN2_POS - COMP_CTRL_INN1_POS)

void comp_deinit(void)
{
    COMP->csr0  = 0UL;
    COMP->ctrl0 = 0UL;
    COMP->csr1  = 0UL;
    COMP->ctrl1 = 0UL;
}

void comp_cfg_default(comp_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    cfg->input_p    = COMP_INP_0;
    cfg->input_n    = COMP_INN_0;
    cfg->output     = COMP_OUT_NONE;
    cfg->polarity   = COMP_POL_NORMAL;
    cfg->hysteresis = COMP_HYST_NONE;
    cfg->mode       = COMP_MODE_ULTRALOW;
}

void comp_init(comp_id_t comp, const comp_cfg_t *cfg)
{
    __IO uint32_t *csr;
    __IO uint32_t *ctrl;
    uint32_t       csr_shift;
    uint32_t       csr_bits;
    uint32_t       out_hi;
    uint32_t       ctrl_clr;
    uint32_t       ctrl_set;

    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    if ((comp == COMP_1) || (comp == COMP_2)) {
        csr       = &COMP->csr0;
        ctrl      = &COMP->ctrl0;
        csr_shift = (comp == COMP_2) ? 16U : 0U;
    } else {
        csr       = &COMP->csr1;
        ctrl      = &COMP->ctrl1;
        csr_shift = (comp == COMP_4) ? 16U : 0U;
    }

    csr_bits = cfg->input_p | (cfg->output & COMP_OUT_MASK_LOW) | cfg->polarity | cfg->hysteresis |
               cfg->mode;
    MH_REG_MOD(*csr, (COMP_CSR_CFG_MASK << csr_shift), (csr_bits << csr_shift));

    out_hi = MH_FIELD_GET(COMP_OUT_MASK_HIGH, COMP_OUT_HI_POS, cfg->output);
    if ((comp == COMP_1) || (comp == COMP_3)) {
        ctrl_clr = COMP_CTRL_OUT1_MASK | COMP_CTRL_INN1_MASK;
        ctrl_set = MH_FIELD_PREP(COMP_CTRL_OUT1_MASK, COMP_CTRL_OUT1_POS, out_hi) |
                   (cfg->input_n & COMP_CTRL_INN1_MASK);
    } else {
        ctrl_clr = COMP_CTRL_OUT2_MASK | COMP_CTRL_INN2_MASK;
        ctrl_set = MH_FIELD_PREP(COMP_CTRL_OUT2_MASK, COMP_CTRL_OUT2_POS, out_hi) |
                   ((cfg->input_n & COMP_CTRL_INN1_MASK) << COMP_CTRL_INN2_SHIFT);
    }
    MH_REG_MOD(*ctrl, ctrl_clr, ctrl_set);
}

void comp_enable(comp_id_t comp)
{
    if ((comp == COMP_1) || (comp == COMP_2)) {
        MH_REG_SET(COMP->csr0, MH_BIT((comp == COMP_2) ? 16U : 0U));
    } else {
        MH_REG_SET(COMP->csr1, MH_BIT((comp == COMP_4) ? 16U : 0U));
    }
}

void comp_disable(comp_id_t comp)
{
    if ((comp == COMP_1) || (comp == COMP_2)) {
        MH_REG_CLR(COMP->csr0, MH_BIT((comp == COMP_2) ? 16U : 0U));
    } else {
        MH_REG_CLR(COMP->csr1, MH_BIT((comp == COMP_4) ? 16U : 0U));
    }
}

bool comp_output_get(comp_id_t comp)
{
    if ((comp == COMP_1) || (comp == COMP_2)) {
        uint32_t shift = (comp == COMP_2) ? 16U : 0U;
        return (COMP->csr0 & (COMP_OUT_LEVEL_BIT << shift)) != 0UL;
    } else {
        uint32_t shift = (comp == COMP_4) ? 16U : 0U;
        return (COMP->csr1 & (COMP_OUT_LEVEL_BIT << shift)) != 0UL;
    }
}

#define COMP_CSR_LOCK_LOW    MH_BIT(15U)
#define COMP_CSR_LOCK_HIGH   MH_BIT(31U)
#define COMP_CSR_WINDOW_MASK MH_BIT(23U)

mh_status_t comp_window_config(comp_id_t upper, bool enable)
{
    __IO uint32_t *csr;

    if ((upper != COMP_2) && (upper != COMP_4)) {
        return MH_ERR_PARAM;
    }

    csr = (upper == COMP_2) ? &COMP->csr0 : &COMP->csr1;
    if ((*csr & (COMP_CSR_LOCK_LOW | COMP_CSR_LOCK_HIGH)) != 0UL) {
        return MH_ERR_BUSY;
    }

    MH_REG_MOD(*csr, COMP_CSR_WINDOW_MASK, enable ? COMP_CSR_WINDOW_MASK : 0UL);
    return MH_OK;
}

mh_status_t comp_lock(comp_id_t comp)
{
    __IO uint32_t *csr;
    uint32_t mask;

    if ((uint32_t)comp > COMP_4) {
        return MH_ERR_PARAM;
    }

    csr = (comp <= COMP_2) ? &COMP->csr0 : &COMP->csr1;
    mask = (((uint32_t)comp & 1UL) != 0UL) ? COMP_CSR_LOCK_HIGH : COMP_CSR_LOCK_LOW;
    MH_REG_SET(*csr, mask);
    return MH_OK;
}
