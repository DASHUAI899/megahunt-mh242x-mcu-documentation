/**
 * @file    mh242x_dcmi.c
 * @brief   Digital Camera Interface (DCMI) driver implementation for MH242x series MCUs.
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

#include "mh242x_dcmi.h"

#define DCMI_CR_CFG_MASK      (DCMI_CR_CM | DCMI_CR_ESS | DCMI_CR_PCKPOL | \
                               DCMI_CR_HSPOL | DCMI_CR_VSPOL | DCMI_CR_FCRC_MASK | \
                               DCMI_CR_EDM_MASK)
#define DCMI_ICR_ALL_MASK     (DCMI_IT_FRAME | DCMI_IT_OVF | DCMI_IT_ERR | \
                               DCMI_IT_VSYNC | DCMI_IT_LINE)
#define DCMI_CROP_VERT_POS    (16U)
#define DCMI_ESCR_LSC_POS     (8U)
#define DCMI_ESCR_LEC_POS     (16U)
#define DCMI_ESCR_FEC_POS     (24U)

void dcmi_deinit(void)
{
    DCMI->cr      = 0UL;
    DCMI->ier     = 0UL;
    DCMI->icr     = DCMI_ICR_ALL_MASK;
    DCMI->escr    = 0UL;
    DCMI->esur    = 0UL;
    DCMI->cwstrtr = 0UL;
    DCMI->cwsizer = 0UL;
}

void dcmi_cfg_default(dcmi_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    cfg->capture_mode   = DCMI_CAPTURE_CONTINUOUS;
    cfg->synchro_mode   = DCMI_SYNCHRO_HARDWARE;
    cfg->pck_polarity   = DCMI_PCK_FALLING;
    cfg->vsync_polarity = DCMI_VSYNC_LOW;
    cfg->hsync_polarity = DCMI_HSYNC_LOW;
    cfg->capture_rate   = DCMI_RATE_ALL_FRAME;
    cfg->data_width     = DCMI_DATA_WIDTH_8B;
}

void dcmi_init(const dcmi_cfg_t *cfg)
{
    uint32_t cr;

    if (cfg == NULL) {
        return;
    }

    MH_REG_CLR(DCMI->cr, DCMI_CR_ENABLE | DCMI_CR_CAPTURE);

    cr = DCMI->cr & ~DCMI_CR_CFG_MASK;
    cr |= ((uint32_t)cfg->capture_mode | (uint32_t)cfg->synchro_mode |
           (uint32_t)cfg->pck_polarity | (uint32_t)cfg->vsync_polarity |
           (uint32_t)cfg->hsync_polarity | (uint32_t)cfg->capture_rate |
           (uint32_t)cfg->data_width);
    DCMI->cr = cr;
}

void dcmi_enable(void)
{
    MH_REG_SET(DCMI->cr, DCMI_CR_ENABLE);
}

void dcmi_disable(void)
{
    MH_REG_CLR(DCMI->cr, DCMI_CR_ENABLE);
}

void dcmi_capture_enable(void)
{
    MH_REG_SET(DCMI->cr, DCMI_CR_CAPTURE);
}

void dcmi_capture_disable(void)
{
    MH_REG_CLR(DCMI->cr, DCMI_CR_CAPTURE);
}

void dcmi_crop_config(const dcmi_crop_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    DCMI->cwstrtr = (uint32_t)cfg->horizontal_offset |
                    ((uint32_t)cfg->vertical_start_line << DCMI_CROP_VERT_POS);
    DCMI->cwsizer = (uint32_t)cfg->capture_count |
                    ((uint32_t)cfg->vertical_line_count << DCMI_CROP_VERT_POS);
}

void dcmi_crop_enable(void)
{
    MH_REG_SET(DCMI->cr, DCMI_CR_CROP);
}

void dcmi_crop_disable(void)
{
    MH_REG_CLR(DCMI->cr, DCMI_CR_CROP);
}

void dcmi_sync_codes_set(const dcmi_sync_codes_t *codes)
{
    if (codes == NULL) {
        return;
    }

    DCMI->escr = (uint32_t)codes->frame_start |
                 ((uint32_t)codes->line_start << DCMI_ESCR_LSC_POS) |
                 ((uint32_t)codes->line_end << DCMI_ESCR_LEC_POS) |
                 ((uint32_t)codes->frame_end << DCMI_ESCR_FEC_POS);
}

void dcmi_jpeg_enable(void)
{
    MH_REG_SET(DCMI->cr, DCMI_CR_JPEG);
}

void dcmi_jpeg_disable(void)
{
    MH_REG_CLR(DCMI->cr, DCMI_CR_JPEG);
}

uint32_t dcmi_data_recv(void)
{
    return DCMI->dr;
}

void dcmi_it_enable(uint32_t it)
{
    MH_REG_SET(DCMI->ier, it);
}

void dcmi_it_disable(uint32_t it)
{
    MH_REG_CLR(DCMI->ier, it);
}

bool dcmi_status_get(uint32_t status_flag)
{
    return ((DCMI->sr & status_flag) != 0UL);
}

bool dcmi_flag_get(uint32_t flag)
{
    return ((DCMI->risr & flag) != 0UL);
}

void dcmi_flag_clear(uint32_t flag)
{
    DCMI->icr = flag;
}

bool dcmi_it_flag_get(uint32_t it)
{
    return ((DCMI->misr & it) != 0UL);
}

void dcmi_it_flag_clear(uint32_t it)
{
    DCMI->icr = it;
}
