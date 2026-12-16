/**
 * @file    mh242x_ltdc.c
 * @brief   LCD-TFT Display Controller (LTDC) driver implementation for MH242x series MCUs.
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

#include "mh242x_ltdc.h"
#include "mh242x_rcc.h"

#define LTDC_GCR_POL_MASK            (LTDC_GCR_HSPOL | LTDC_GCR_VSPOL | LTDC_GCR_DEPOL | LTDC_GCR_PCPOL)
#define LTDC_GCR_DBW_POS             (4U)
#define LTDC_GCR_DBW_MASK            (0x07UL << LTDC_GCR_DBW_POS)
#define LTDC_GCR_DGW_POS             (8U)
#define LTDC_GCR_DGW_MASK            (0x07UL << LTDC_GCR_DGW_POS)
#define LTDC_GCR_DRW_POS             (12U)
#define LTDC_GCR_DRW_MASK            (0x07UL << LTDC_GCR_DRW_POS)
#define LTDC_RCC_CR3_CLKDIV_MASK     (0x7UL << 24U)

#define LTDC_TIMING_H_POS            (16U)
#define LTDC_TIMING_H_MASK           (0x0FFFUL << LTDC_TIMING_H_POS)
#define LTDC_TIMING_V_POS            (0U)
#define LTDC_TIMING_V_MASK           (0x07FFUL << LTDC_TIMING_V_POS)
#define LTDC_COLOR_A_POS             (24U)
#define LTDC_COLOR_A_MASK            (0xFFUL << LTDC_COLOR_A_POS)
#define LTDC_COLOR_R_POS             (16U)
#define LTDC_COLOR_R_MASK            (0xFFUL << LTDC_COLOR_R_POS)
#define LTDC_COLOR_G_POS             (8U)
#define LTDC_COLOR_G_MASK            (0xFFUL << LTDC_COLOR_G_POS)
#define LTDC_COLOR_B_POS             (0U)
#define LTDC_COLOR_B_MASK            (0xFFUL << LTDC_COLOR_B_POS)
#define LTDC_CPSR_X_POS              (16U)
#define LTDC_CPSR_X_MASK             (0xFFFFUL << LTDC_CPSR_X_POS)
#define LTDC_CPSR_Y_POS              (0U)
#define LTDC_CPSR_Y_MASK             (0xFFFFUL << LTDC_CPSR_Y_POS)
#define LTDC_WHPCR_START_MASK        (0x0FFFUL)
#define LTDC_WHPCR_STOP_POS          (16U)
#define LTDC_WHPCR_STOP_MASK         (0x0FFFUL << LTDC_WHPCR_STOP_POS)
#define LTDC_WVPCR_START_MASK        (0x07FFUL)
#define LTDC_WVPCR_STOP_POS          (16U)
#define LTDC_WVPCR_STOP_MASK         (0x07FFUL << LTDC_WVPCR_STOP_POS)
#define LTDC_PFCR_PF_MASK            (0x07UL)
#define LTDC_CFBLR_LEN_MASK          (0x1FFFUL)
#define LTDC_CFBLR_PITCH_POS         (16U)
#define LTDC_CFBLR_PITCH_MASK        (0x1FFFUL << LTDC_CFBLR_PITCH_POS)
#define LTDC_CFBLNR_MASK             (0x07FFUL)

static uint32_t ltdc_bytes_per_pixel(ltdc_pixel_fmt_t fmt)
{
    switch (fmt) {
    case LTDC_PIXEL_ARGB8888:
        return 4U;
    case LTDC_PIXEL_RGB888:
        return 3U;
    case LTDC_PIXEL_RGB565:
    case LTDC_PIXEL_ARGB1555:
    case LTDC_PIXEL_ARGB4444:
    case LTDC_PIXEL_AL88:
        return 2U;
    default:
        return 1U;
    }
}

void ltdc_deinit(void)
{
    rcc_ahb4_reset_enable(RCC_AHB4_LTDC);
    rcc_ahb4_reset_disable(RCC_AHB4_LTDC);
}

void ltdc_cfg_default(ltdc_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    cfg->hsync_pol    = LTDC_HSYNC_LOW;
    cfg->vsync_pol    = LTDC_VSYNC_LOW;
    cfg->de_pol       = LTDC_DE_LOW;
    cfg->pc_pol       = LTDC_PC_IPC;
    cfg->hsync        = 0U;
    cfg->vsync        = 0U;
    cfg->acc_hbp      = 0U;
    cfg->acc_vbp      = 0U;
    cfg->acc_active_w = 0U;
    cfg->acc_active_h = 0U;
    cfg->total_w      = 0U;
    cfg->total_h      = 0U;
    cfg->bg_red       = 0U;
    cfg->bg_green     = 0U;
    cfg->bg_blue      = 0U;
}

void ltdc_init(const ltdc_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    LTDC->sscr = MH_FIELD_PREP(LTDC_TIMING_H_MASK, LTDC_TIMING_H_POS, cfg->hsync) |
                 MH_FIELD_PREP(LTDC_TIMING_V_MASK, LTDC_TIMING_V_POS, cfg->vsync);
    LTDC->bpcr = MH_FIELD_PREP(LTDC_TIMING_H_MASK, LTDC_TIMING_H_POS, cfg->acc_hbp) |
                 MH_FIELD_PREP(LTDC_TIMING_V_MASK, LTDC_TIMING_V_POS, cfg->acc_vbp);
    LTDC->awcr = MH_FIELD_PREP(LTDC_TIMING_H_MASK, LTDC_TIMING_H_POS, cfg->acc_active_w) |
                 MH_FIELD_PREP(LTDC_TIMING_V_MASK, LTDC_TIMING_V_POS, cfg->acc_active_h);
    LTDC->twcr = MH_FIELD_PREP(LTDC_TIMING_H_MASK, LTDC_TIMING_H_POS, cfg->total_w) |
                 MH_FIELD_PREP(LTDC_TIMING_V_MASK, LTDC_TIMING_V_POS, cfg->total_h);

    MH_REG_MOD(LTDC->gcr, LTDC_GCR_POL_MASK,
               (uint32_t)cfg->hsync_pol | (uint32_t)cfg->vsync_pol |
               (uint32_t)cfg->de_pol | (uint32_t)cfg->pc_pol);

    LTDC->bccr = MH_FIELD_PREP(LTDC_COLOR_R_MASK, LTDC_COLOR_R_POS, cfg->bg_red) |
                 MH_FIELD_PREP(LTDC_COLOR_G_MASK, LTDC_COLOR_G_POS, cfg->bg_green) |
                 MH_FIELD_PREP(LTDC_COLOR_B_MASK, LTDC_COLOR_B_POS, cfg->bg_blue);
}

void ltdc_enable(void)
{
    MH_REG_SET(LTDC->gcr, LTDC_GCR_LTDCEN);
}

void ltdc_disable(void)
{
    MH_REG_CLR(LTDC->gcr, LTDC_GCR_LTDCEN);
}

void ltdc_dither_enable(void)
{
    MH_REG_SET(LTDC->gcr, LTDC_GCR_DEN);
}

void ltdc_dither_disable(void)
{
    MH_REG_CLR(LTDC->gcr, LTDC_GCR_DEN);
}

void ltdc_clock_div_set(ltdc_clk_div_t div)
{
    MH_REG_MOD(RCC->cr3, LTDC_RCC_CR3_CLKDIV_MASK, (uint32_t)div);
}

void ltdc_line_it_pos_set(uint32_t line)
{
    LTDC->lipcr = line & LTDC_TIMING_V_MASK;
}

void ltdc_reload_config(uint32_t reload_mode)
{
    LTDC->srcr = reload_mode;
}

ltdc_rgb_t ltdc_rgb_width_get(void)
{
    ltdc_rgb_t rgb;
    uint32_t   gcr = LTDC->gcr;

    rgb.blue  = (uint8_t)MH_FIELD_GET(LTDC_GCR_DBW_MASK, LTDC_GCR_DBW_POS, gcr);
    rgb.green = (uint8_t)MH_FIELD_GET(LTDC_GCR_DGW_MASK, LTDC_GCR_DGW_POS, gcr);
    rgb.red   = (uint8_t)MH_FIELD_GET(LTDC_GCR_DRW_MASK, LTDC_GCR_DRW_POS, gcr);
    return rgb;
}

ltdc_pos_t ltdc_pos_get(void)
{
    ltdc_pos_t pos;
    uint32_t   cpsr = LTDC->cpsr;

    pos.pos_x = (uint16_t)MH_FIELD_GET(LTDC_CPSR_X_MASK, LTDC_CPSR_X_POS, cpsr);
    pos.pos_y = (uint16_t)MH_FIELD_GET(LTDC_CPSR_Y_MASK, LTDC_CPSR_Y_POS, cpsr);
    return pos;
}

bool ltdc_cd_status_get(uint32_t cd_flag)
{
    return ((LTDC->cdsr & cd_flag) != 0UL);
}

void ltdc_layer_cfg_default(ltdc_layer_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    cfg->h_start       = 0U;
    cfg->h_stop        = 0U;
    cfg->v_start       = 0U;
    cfg->v_stop        = 0U;
    cfg->pixel_format  = LTDC_PIXEL_ARGB8888;
    cfg->const_alpha   = 0xFFU;
    cfg->default_alpha = 0U;
    cfg->default_red   = 0U;
    cfg->default_green = 0U;
    cfg->default_blue  = 0U;
    cfg->blend_f1      = LTDC_BF1_PAXCA;
    cfg->blend_f2      = LTDC_BF2_PAXCA;
    cfg->fb_addr       = 0U;
    cfg->fb_line_len   = 0U;
    cfg->fb_pitch      = 0U;
    cfg->fb_line_num   = 0U;
}

void ltdc_layer_init(ltdc_layer_reg_t *layer, const ltdc_layer_cfg_t *cfg)
{
    MH_ASSERT(LTDC_LAYER_VALID(layer));
    MH_ASSERT(cfg != NULL);
    if ((layer == NULL) || (cfg == NULL)) {
        return;
    }

    layer->whpcr  = MH_FIELD_PREP(LTDC_WHPCR_STOP_MASK, LTDC_WHPCR_STOP_POS, cfg->h_stop) |
                    (cfg->h_start & LTDC_WHPCR_START_MASK);
    layer->wvpcr  = MH_FIELD_PREP(LTDC_WVPCR_STOP_MASK, LTDC_WVPCR_STOP_POS, cfg->v_stop) |
                    (cfg->v_start & LTDC_WVPCR_START_MASK);
    layer->pfcr   = (uint32_t)cfg->pixel_format & LTDC_PFCR_PF_MASK;
    layer->dccr   = MH_FIELD_PREP(LTDC_COLOR_A_MASK, LTDC_COLOR_A_POS, cfg->default_alpha) |
                    MH_FIELD_PREP(LTDC_COLOR_R_MASK, LTDC_COLOR_R_POS, cfg->default_red) |
                    MH_FIELD_PREP(LTDC_COLOR_G_MASK, LTDC_COLOR_G_POS, cfg->default_green) |
                    MH_FIELD_PREP(LTDC_COLOR_B_MASK, LTDC_COLOR_B_POS, cfg->default_blue);
    layer->cacr   = (uint32_t)cfg->const_alpha;
    layer->bfcr   = (uint32_t)cfg->blend_f1 | (uint32_t)cfg->blend_f2;
    layer->cfbar  = cfg->fb_addr;
    layer->cfblr  = MH_FIELD_PREP(LTDC_CFBLR_PITCH_MASK, LTDC_CFBLR_PITCH_POS, cfg->fb_pitch) |
                    (cfg->fb_line_len & LTDC_CFBLR_LEN_MASK);
    layer->cfblnr = (uint32_t)cfg->fb_line_num & LTDC_CFBLNR_MASK;
}

void ltdc_layer_enable(ltdc_layer_reg_t *layer)
{
    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if (layer != NULL) {
        MH_REG_SET(layer->cr, LTDC_LXCR_LEN);
    }
}

void ltdc_layer_disable(ltdc_layer_reg_t *layer)
{
    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if (layer != NULL) {
        MH_REG_CLR(layer->cr, LTDC_LXCR_LEN);
    }
}

void ltdc_layer_colorkey_set(ltdc_layer_reg_t *layer, const ltdc_rgb_t *color)
{
    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if ((layer == NULL) || (color == NULL)) {
        return;
    }

    layer->ckcr = ((uint32_t)color->red << 16U) |
                  ((uint32_t)color->green << 8U) |
                  (uint32_t)color->blue;
}

void ltdc_layer_colorkey_enable(ltdc_layer_reg_t *layer)
{
    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if (layer != NULL) {
        MH_REG_SET(layer->cr, LTDC_LXCR_COLKEN);
    }
}

void ltdc_layer_colorkey_disable(ltdc_layer_reg_t *layer)
{
    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if (layer != NULL) {
        MH_REG_CLR(layer->cr, LTDC_LXCR_COLKEN);
    }
}

void ltdc_layer_clut_write(ltdc_layer_reg_t *layer, const ltdc_clut_cfg_t *entry)
{
    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if ((layer == NULL) || (entry == NULL)) {
        return;
    }

    layer->clutwr = ((uint32_t)entry->addr << 24U) |
                    ((uint32_t)entry->red << 16U) |
                    ((uint32_t)entry->green << 8U) |
                    (uint32_t)entry->blue;
}

void ltdc_layer_clut_enable(ltdc_layer_reg_t *layer)
{
    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if (layer != NULL) {
        MH_REG_SET(layer->cr, LTDC_LXCR_CLUTEN);
    }
}

void ltdc_layer_clut_disable(ltdc_layer_reg_t *layer)
{
    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if (layer != NULL) {
        MH_REG_CLR(layer->cr, LTDC_LXCR_CLUTEN);
    }
}

void ltdc_layer_pos_set(ltdc_layer_reg_t *layer, uint16_t offset_x, uint16_t offset_y)
{
    uint32_t h_start;
    uint32_t v_start;
    uint32_t h_stop;
    uint32_t v_stop;
    uint32_t bpp;
    uint32_t width;
    uint32_t height;

    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if (layer == NULL) {
        return;
    }

    bpp    = ltdc_bytes_per_pixel((ltdc_pixel_fmt_t)(layer->pfcr & 0x07UL));
    width  = ((layer->cfblr & 0x1FFFUL) > 3U) ? (((layer->cfblr & 0x1FFFUL) - 3U) / bpp) : 0U;
    height = layer->cfblnr & 0x07FFUL;

    h_start = (uint32_t)offset_x + ((LTDC->bpcr >> 16U) & 0x0FFFUL) + 1U;
    v_start = (uint32_t)offset_y + (LTDC->bpcr & 0x07FFUL) + 1U;
    h_stop  = (width > 0U) ? (h_start + width - 1U) : h_start;
    v_stop  = (height > 0U) ? (v_start + height - 1U) : v_start;

    layer->whpcr = ((h_stop & 0x0FFFUL) << 16U) | (h_start & 0x0FFFUL);
    layer->wvpcr = ((v_stop & 0x07FFUL) << 16U) | (v_start & 0x07FFUL);
}

void ltdc_layer_alpha_set(ltdc_layer_reg_t *layer, uint8_t alpha)
{
    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if (layer != NULL) {
        layer->cacr = (uint32_t)alpha;
    }
}

void ltdc_layer_addr_set(ltdc_layer_reg_t *layer, uint32_t addr)
{
    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if (layer != NULL) {
        layer->cfbar = addr;
    }
}

void ltdc_layer_size_set(ltdc_layer_reg_t *layer, uint32_t width, uint32_t height)
{
    uint32_t h_start;
    uint32_t v_start;
    uint32_t h_stop;
    uint32_t v_stop;
    uint32_t bpp;
    uint32_t pitch;

    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if (layer == NULL) {
        return;
    }

    h_start = layer->whpcr & 0x0FFFUL;
    v_start = layer->wvpcr & 0x07FFUL;
    h_stop  = (width > 0U) ? (h_start + width - 1U) : h_start;
    v_stop  = (height > 0U) ? (v_start + height - 1U) : v_start;

    bpp   = ltdc_bytes_per_pixel((ltdc_pixel_fmt_t)(layer->pfcr & 0x07UL));
    pitch = width * bpp;

    layer->whpcr  = ((h_stop & 0x0FFFUL) << 16U) | h_start;
    layer->wvpcr  = ((v_stop & 0x07FFUL) << 16U) | v_start;
    layer->cfblr  = ((pitch & 0x1FFFUL) << 16U) | ((pitch + 3U) & 0x1FFFUL);
    layer->cfblnr = height & 0x07FFUL;
}

void ltdc_layer_pixel_format_set(ltdc_layer_reg_t *layer, ltdc_pixel_fmt_t fmt)
{
    uint32_t old_bpp;
    uint32_t new_bpp;
    uint32_t width;
    uint32_t new_pitch;

    MH_ASSERT(LTDC_LAYER_VALID(layer));
    if (layer == NULL) {
        return;
    }

    old_bpp   = ltdc_bytes_per_pixel((ltdc_pixel_fmt_t)(layer->pfcr & 0x07UL));
    new_bpp   = ltdc_bytes_per_pixel(fmt);
    width     = ((layer->cfblr & 0x1FFFUL) > 3U) ? (((layer->cfblr & 0x1FFFUL) - 3U) / old_bpp) : 0U;
    new_pitch = width * new_bpp;

    layer->pfcr  = (uint32_t)fmt & 0x07UL;
    layer->cfblr = ((new_pitch & 0x1FFFUL) << 16U) | ((new_pitch + 3U) & 0x1FFFUL);
}

void ltdc_it_enable(uint32_t it)
{
    MH_REG_SET(LTDC->ier, it);
}

void ltdc_it_disable(uint32_t it)
{
    MH_REG_CLR(LTDC->ier, it);
}

bool ltdc_flag_get(uint32_t flag)
{
    return ((LTDC->isr & flag) != 0UL);
}

void ltdc_flag_clear(uint32_t flag)
{
    LTDC->icr = flag;
}

bool ltdc_it_flag_get(uint32_t it)
{
    return (((LTDC->isr & it) != 0UL) && ((LTDC->ier & it) != 0UL));
}

void ltdc_it_flag_clear(uint32_t it)
{
    LTDC->icr = it;
}
