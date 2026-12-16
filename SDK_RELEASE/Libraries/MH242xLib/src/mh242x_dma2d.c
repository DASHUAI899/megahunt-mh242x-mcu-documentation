/**
 * @file    mh242x_dma2d.c
 * @brief   2D DMA Graphic Accelerator (DMA2D) driver implementation for MH242x series MCUs.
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

#include "mh242x_dma2d.h"
#include "mh242x_rcc.h"

#define DMA2D_PFCCR_CM_MASK           (0x0FUL)
#define DMA2D_PFCCR_START             MH_BIT(5U)
#define DMA2D_PFCCR_CS_POS            (8U)
#define DMA2D_PFCCR_CS_MASK           (0xFFUL << DMA2D_PFCCR_CS_POS)
#define DMA2D_PFCCR_ALPHA_POS         (24U)
#define DMA2D_PFCCR_ALPHA_MASK        (0xFFUL << DMA2D_PFCCR_ALPHA_POS)
#define DMA2D_OPFCCR_CM_MASK          (0x07UL)
#define DMA2D_OOR_LO_MASK             (0x3FFFUL)
#define DMA2D_NLR_PL_POS              (16U)
#define DMA2D_NLR_PL_MASK             (0x3FFFUL << DMA2D_NLR_PL_POS)
#define DMA2D_AMTCR_EN                MH_BIT(0U)
#define DMA2D_AMTCR_DT_POS            (8U)
#define DMA2D_AMTCR_DT_MASK           (0xFFUL << DMA2D_AMTCR_DT_POS)
#define DMA2D_IT_TO_FLAG_SHIFT        (8U)
#define DMA2D_RGB_R_POS               (16U)
#define DMA2D_RGB_R_MASK              (0xFFUL << DMA2D_RGB_R_POS)
#define DMA2D_RGB_G_POS               (8U)
#define DMA2D_RGB_G_MASK              (0xFFUL << DMA2D_RGB_G_POS)
#define DMA2D_RGB_B_MASK              (0xFFUL)

static uint32_t dma2d_pack_output_color(const dma2d_cfg_t *cfg)
{
    switch (cfg->color_mode) {
    case DMA2D_OUT_ARGB8888:
        return ((cfg->output_alpha & 0xFFUL) << 24U) |
               ((cfg->output_red & 0xFFUL) << 16U) |
               ((cfg->output_green & 0xFFUL) << 8U) |
               (cfg->output_blue & 0xFFUL);
    case DMA2D_OUT_RGB888:
        return ((cfg->output_red & 0xFFUL) << 16U) |
               ((cfg->output_green & 0xFFUL) << 8U) |
               (cfg->output_blue & 0xFFUL);
    case DMA2D_OUT_RGB565:
        return ((cfg->output_red & 0x1FUL) << 11U) |
               ((cfg->output_green & 0x3FUL) << 5U) |
               (cfg->output_blue & 0x1FUL);
    case DMA2D_OUT_ARGB1555:
        return ((cfg->output_alpha & 0x01UL) << 15U) |
               ((cfg->output_red & 0x1FUL) << 10U) |
               ((cfg->output_green & 0x1FUL) << 5U) |
               (cfg->output_blue & 0x1FUL);
    case DMA2D_OUT_ARGB4444:
        return ((cfg->output_alpha & 0x0FUL) << 12U) |
               ((cfg->output_red & 0x0FUL) << 8U) |
               ((cfg->output_green & 0x0FUL) << 4U) |
               (cfg->output_blue & 0x0FUL);
    default:
        return 0UL;
    }
}

void dma2d_deinit(void)
{
    rcc_ahb1_reset_enable(RCC_AHB1_DMA2D);
    rcc_ahb1_reset_disable(RCC_AHB1_DMA2D);
}

void dma2d_cfg_default(dma2d_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    cfg->mode           = DMA2D_MODE_M2M;
    cfg->color_mode     = DMA2D_OUT_ARGB8888;
    cfg->output_alpha   = 0U;
    cfg->output_red     = 0U;
    cfg->output_green   = 0U;
    cfg->output_blue    = 0U;
    cfg->output_addr    = 0U;
    cfg->output_offset  = 0U;
    cfg->number_of_line = 0U;
    cfg->pixel_per_line = 0U;
}

void dma2d_init(const dma2d_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    MH_REG_MOD(DMA2D->cr, DMA2D_CR_MODE_MASK, (uint32_t)cfg->mode);
    DMA2D->opfccr = (uint32_t)cfg->color_mode & DMA2D_OPFCCR_CM_MASK;
    DMA2D->ocolr  = dma2d_pack_output_color(cfg);
    DMA2D->omar   = cfg->output_addr;
    DMA2D->oor    = (uint32_t)cfg->output_offset & DMA2D_OOR_LO_MASK;
    DMA2D->nlr    = MH_FIELD_PREP(DMA2D_NLR_PL_MASK, DMA2D_NLR_PL_POS, cfg->pixel_per_line) |
                    (uint32_t)cfg->number_of_line;
}

void dma2d_start(void)
{
    MH_REG_SET(DMA2D->cr, DMA2D_CR_START);
}

void dma2d_abort(void)
{
    MH_REG_SET(DMA2D->cr, DMA2D_CR_ABORT);
}

void dma2d_suspend_enable(void)
{
    MH_REG_SET(DMA2D->cr, DMA2D_CR_SUSP);
}

void dma2d_suspend_disable(void)
{
    MH_REG_CLR(DMA2D->cr, DMA2D_CR_SUSP);
}

void dma2d_layer_cfg_default(dma2d_layer_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    cfg->mem_addr        = 0U;
    cfg->line_offset     = 0U;
    cfg->color_mode      = DMA2D_IN_ARGB8888;
    cfg->clut_color_mode = DMA2D_CLUT_ARGB8888;
    cfg->clut_size       = 0U;
    cfg->alpha_mode      = DMA2D_ALPHA_NO_MODIF;
    cfg->alpha_value     = 0U;
    cfg->blue            = 0U;
    cfg->green           = 0U;
    cfg->red             = 0U;
    cfg->clut_addr       = 0U;
}

void dma2d_fg_config(const dma2d_layer_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    DMA2D->fgmar   = cfg->mem_addr;
    DMA2D->fgor    = (uint32_t)cfg->line_offset & DMA2D_OOR_LO_MASK;
    DMA2D->fgpfccr = MH_FIELD_PREP(DMA2D_PFCCR_ALPHA_MASK, DMA2D_PFCCR_ALPHA_POS, cfg->alpha_value) |
                     (uint32_t)cfg->alpha_mode |
                     MH_FIELD_PREP(DMA2D_PFCCR_CS_MASK, DMA2D_PFCCR_CS_POS, cfg->clut_size) |
                     (uint32_t)cfg->clut_color_mode |
                     ((uint32_t)cfg->color_mode & DMA2D_PFCCR_CM_MASK);
    DMA2D->fgcolr  = MH_FIELD_PREP(DMA2D_RGB_R_MASK, DMA2D_RGB_R_POS, cfg->red) |
                     MH_FIELD_PREP(DMA2D_RGB_G_MASK, DMA2D_RGB_G_POS, cfg->green) |
                     ((uint32_t)cfg->blue & DMA2D_RGB_B_MASK);
    DMA2D->fgcmar  = cfg->clut_addr;
}

void dma2d_bg_config(const dma2d_layer_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    DMA2D->bgmar   = cfg->mem_addr;
    DMA2D->bgor    = (uint32_t)cfg->line_offset & DMA2D_OOR_LO_MASK;
    DMA2D->bgpfccr = MH_FIELD_PREP(DMA2D_PFCCR_ALPHA_MASK, DMA2D_PFCCR_ALPHA_POS, cfg->alpha_value) |
                     (uint32_t)cfg->alpha_mode |
                     MH_FIELD_PREP(DMA2D_PFCCR_CS_MASK, DMA2D_PFCCR_CS_POS, cfg->clut_size) |
                     (uint32_t)cfg->clut_color_mode |
                     ((uint32_t)cfg->color_mode & DMA2D_PFCCR_CM_MASK);
    DMA2D->bgcolr  = MH_FIELD_PREP(DMA2D_RGB_R_MASK, DMA2D_RGB_R_POS, cfg->red) |
                     MH_FIELD_PREP(DMA2D_RGB_G_MASK, DMA2D_RGB_G_POS, cfg->green) |
                     ((uint32_t)cfg->blue & DMA2D_RGB_B_MASK);
    DMA2D->bgcmar  = cfg->clut_addr;
}

void dma2d_fg_clut_load_start(void)
{
    MH_REG_SET(DMA2D->fgpfccr, DMA2D_PFCCR_START);
}

void dma2d_bg_clut_load_start(void)
{
    MH_REG_SET(DMA2D->bgpfccr, DMA2D_PFCCR_START);
}

void dma2d_dead_time_config(uint8_t dead_time, bool enable)
{
    uint32_t val = MH_FIELD_PREP(DMA2D_AMTCR_DT_MASK, DMA2D_AMTCR_DT_POS, dead_time) |
                   (enable ? DMA2D_AMTCR_EN : 0UL);
    DMA2D->amtcr = val;
}

void dma2d_line_watermark_set(uint16_t line)
{
    DMA2D->lwr = (uint32_t)line;
}

void dma2d_it_enable(uint32_t it)
{
    MH_REG_SET(DMA2D->cr, it);
}

void dma2d_it_disable(uint32_t it)
{
    MH_REG_CLR(DMA2D->cr, it);
}

bool dma2d_flag_get(uint32_t flag)
{
    return ((DMA2D->isr & flag) != 0UL);
}

void dma2d_flag_clear(uint32_t flag)
{
    DMA2D->ifcr = flag;
}

bool dma2d_it_flag_get(uint32_t it)
{
    uint32_t flag_mask = it >> DMA2D_IT_TO_FLAG_SHIFT;
    return (((DMA2D->isr & flag_mask) != 0UL) && ((DMA2D->cr & it) != 0UL));
}

void dma2d_it_flag_clear(uint32_t it)
{
    DMA2D->ifcr = it >> DMA2D_IT_TO_FLAG_SHIFT;
}
