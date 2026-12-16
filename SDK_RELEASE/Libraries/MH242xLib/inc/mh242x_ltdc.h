/**
 * @file    mh242x_ltdc.h
 * @brief   LCD-TFT Display Controller (LTDC) driver interface for MH242x series MCUs.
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

#ifndef MH242X_LTDC_H
#define MH242X_LTDC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Valid LTDC layer instances */
#define LTDC_LAYER_VALID(x)           (((x) == LTDC_LAYER1) || ((x) == LTDC_LAYER2))

/* Global control register bits (LTDC->gcr) */
#define LTDC_GCR_LTDCEN               MH_BIT(0U)
#define LTDC_GCR_DEN                  MH_BIT(16U)
#define LTDC_GCR_PCPOL                MH_BIT(28U)
#define LTDC_GCR_DEPOL                MH_BIT(29U)
#define LTDC_GCR_VSPOL                MH_BIT(30U)
#define LTDC_GCR_HSPOL                (1UL << 31U)

/* Layer control register bits (layer->cr) */
#define LTDC_LXCR_LEN                 MH_BIT(0U)
#define LTDC_LXCR_COLKEN              MH_BIT(1U)
#define LTDC_LXCR_CLUTEN              MH_BIT(4U)

/* Shadow reload modes (LTDC->srcr) */
#define LTDC_RELOAD_IMMEDIATE         MH_BIT(0U)
#define LTDC_RELOAD_VERTICAL_BLANK    MH_BIT(1U)
typedef uint32_t ltdc_reload_mask_t;

/* Current display status flags (LTDC->cdsr) */
#define LTDC_CD_VDES                  MH_BIT(0U)
#define LTDC_CD_HDES                  MH_BIT(1U)
#define LTDC_CD_VSYNCS                MH_BIT(2U)
#define LTDC_CD_HSYNCS                MH_BIT(3U)
typedef uint32_t ltdc_cd_mask_t;

/* Interrupt & flag bitmasks (combinable with bitwise OR) */
#define LTDC_IT_LI                    MH_BIT(0U)
#define LTDC_IT_FU                    MH_BIT(1U)
#define LTDC_IT_TERR                  MH_BIT(2U)
#define LTDC_IT_RR                    MH_BIT(3U)
typedef uint32_t ltdc_it_mask_t;

#define LTDC_FLAG_LI                  MH_BIT(0U)
#define LTDC_FLAG_FU                  MH_BIT(1U)
#define LTDC_FLAG_TERR                MH_BIT(2U)
#define LTDC_FLAG_RR                  MH_BIT(3U)
typedef uint32_t ltdc_flag_mask_t;

typedef enum {
    LTDC_HSYNC_LOW  = 0x00000000UL,
    LTDC_HSYNC_HIGH = LTDC_GCR_HSPOL
} ltdc_hsync_pol_t;

typedef enum {
    LTDC_VSYNC_LOW  = 0x00000000UL,
    LTDC_VSYNC_HIGH = LTDC_GCR_VSPOL
} ltdc_vsync_pol_t;

typedef enum {
    LTDC_DE_LOW  = 0x00000000UL,
    LTDC_DE_HIGH = LTDC_GCR_DEPOL
} ltdc_de_pol_t;

typedef enum {
    LTDC_PC_IPC  = 0x00000000UL,
    LTDC_PC_IIPC = LTDC_GCR_PCPOL
} ltdc_pc_pol_t;

typedef enum {
    LTDC_PIXEL_ARGB8888 = 0x00UL,
    LTDC_PIXEL_RGB888   = 0x01UL,
    LTDC_PIXEL_RGB565   = 0x02UL,
    LTDC_PIXEL_ARGB1555 = 0x03UL,
    LTDC_PIXEL_ARGB4444 = 0x04UL,
    LTDC_PIXEL_L8       = 0x05UL,
    LTDC_PIXEL_AL44     = 0x06UL,
    LTDC_PIXEL_AL88     = 0x07UL
} ltdc_pixel_fmt_t;

typedef enum {
    LTDC_BF1_CA    = 0x00000400UL,
    LTDC_BF1_PAXCA = 0x00000600UL
} ltdc_blend_f1_t;

typedef enum {
    LTDC_BF2_CA    = 0x00000005UL,
    LTDC_BF2_PAXCA = 0x00000007UL
} ltdc_blend_f2_t;

typedef enum {
    LTDC_CLK_DIV2  = (0x0UL << 24U),
    LTDC_CLK_DIV4  = (0x1UL << 24U),
    LTDC_CLK_DIV6  = (0x2UL << 24U),
    LTDC_CLK_DIV8  = (0x3UL << 24U),
    LTDC_CLK_DIV10 = (0x4UL << 24U),
    LTDC_CLK_DIV12 = (0x5UL << 24U),
    LTDC_CLK_DIV14 = (0x6UL << 24U),
    LTDC_CLK_DIV16 = (0x7UL << 24U)
} ltdc_clk_div_t;

typedef struct {
    ltdc_hsync_pol_t hsync_pol;
    ltdc_vsync_pol_t vsync_pol;
    ltdc_de_pol_t    de_pol;
    ltdc_pc_pol_t    pc_pol;
    uint16_t         hsync;
    uint16_t         vsync;
    uint16_t         acc_hbp;
    uint16_t         acc_vbp;
    uint16_t         acc_active_w;
    uint16_t         acc_active_h;
    uint16_t         total_w;
    uint16_t         total_h;
    uint8_t          bg_red;
    uint8_t          bg_green;
    uint8_t          bg_blue;
} ltdc_cfg_t;

typedef struct {
    uint16_t         h_start;
    uint16_t         h_stop;
    uint16_t         v_start;
    uint16_t         v_stop;
    ltdc_pixel_fmt_t pixel_format;
    uint8_t          const_alpha;
    uint8_t          default_alpha;
    uint8_t          default_red;
    uint8_t          default_green;
    uint8_t          default_blue;
    ltdc_blend_f1_t  blend_f1;
    ltdc_blend_f2_t  blend_f2;
    uint32_t         fb_addr;
    uint16_t         fb_line_len;
    uint16_t         fb_pitch;
    uint16_t         fb_line_num;
} ltdc_layer_cfg_t;

typedef struct {
    uint8_t blue;
    uint8_t green;
    uint8_t red;
} ltdc_rgb_t;

typedef struct {
    uint16_t pos_x;
    uint16_t pos_y;
} ltdc_pos_t;

typedef struct {
    uint8_t addr;
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} ltdc_clut_cfg_t;

/**
 * @brief  Reset LTDC peripheral to its default state.
 */
void       ltdc_deinit(void);
/**
 * @brief  Fill LTDC configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void       ltdc_cfg_default(ltdc_cfg_t *cfg);
/**
 * @brief  Initialize LTDC peripheral according to cfg.
 * @param  cfg  Pointer to the module configuration structure.
 */
void       ltdc_init(const ltdc_cfg_t *cfg);
/**
 * @brief  Enable LTDC peripheral.
 */
void       ltdc_enable(void);
/**
 * @brief  Disable LTDC peripheral.
 */
void       ltdc_disable(void);
/**
 * @brief  Enable LTDC dither.
 */
void       ltdc_dither_enable(void);
/**
 * @brief  Disable LTDC dither.
 */
void       ltdc_dither_disable(void);
/**
 * @brief  Set LTDC clock div.
 * @param  div  Parameter div.
 */
void       ltdc_clock_div_set(ltdc_clk_div_t div);
/**
 * @brief  Set LTDC line it pos.
 * @param  line  Parameter line.
 */
void       ltdc_line_it_pos_set(uint32_t line);
/**
 * @brief  Configure LTDC reload.
 * @param  reload_mode  Parameter reload_mode.
 */
void       ltdc_reload_config(ltdc_reload_mask_t reload_mode);
/**
 * @brief  Get LTDC rgb width.
 * @retval Operation result (ltdc_rgb_t).
 */
ltdc_rgb_t ltdc_rgb_width_get(void);
/**
 * @brief  Get LTDC pos.
 * @retval Operation result (ltdc_pos_t).
 */
ltdc_pos_t ltdc_pos_get(void);
/**
 * @brief  Get LTDC cd status.
 * @param  cd_flag  Parameter cd_flag.
 * @retval true if active/set, false otherwise.
 */
bool       ltdc_cd_status_get(ltdc_cd_mask_t cd_flag);

/**
 * @brief  Fill LTDC configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void       ltdc_layer_cfg_default(ltdc_layer_cfg_t *cfg);
/**
 * @brief  LTDC layer init operation.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 * @param  cfg  Pointer to the module configuration structure.
 */
void       ltdc_layer_init(ltdc_layer_reg_t *layer, const ltdc_layer_cfg_t *cfg);
/**
 * @brief  Enable LTDC layer.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 */
void       ltdc_layer_enable(ltdc_layer_reg_t *layer);
/**
 * @brief  Disable LTDC layer.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 */
void       ltdc_layer_disable(ltdc_layer_reg_t *layer);
/**
 * @brief  Set LTDC layer colorkey.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 * @param  color  Parameter color.
 */
void       ltdc_layer_colorkey_set(ltdc_layer_reg_t *layer, const ltdc_rgb_t *color);
/**
 * @brief  Enable LTDC layer colorkey.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 */
void       ltdc_layer_colorkey_enable(ltdc_layer_reg_t *layer);
/**
 * @brief  Disable LTDC layer colorkey.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 */
void       ltdc_layer_colorkey_disable(ltdc_layer_reg_t *layer);
/**
 * @brief  LTDC layer clut write operation.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 * @param  entry  Parameter entry.
 */
void       ltdc_layer_clut_write(ltdc_layer_reg_t *layer, const ltdc_clut_cfg_t *entry);
/**
 * @brief  Enable LTDC layer clut.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 */
void       ltdc_layer_clut_enable(ltdc_layer_reg_t *layer);
/**
 * @brief  Disable LTDC layer clut.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 */
void       ltdc_layer_clut_disable(ltdc_layer_reg_t *layer);
/**
 * @brief  Set LTDC layer pos.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 * @param  offset_x  Parameter offset_x.
 * @param  offset_y  Parameter offset_y.
 */
void       ltdc_layer_pos_set(ltdc_layer_reg_t *layer, uint16_t offset_x, uint16_t offset_y);
/**
 * @brief  Set LTDC layer alpha.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 * @param  alpha  Parameter alpha.
 */
void       ltdc_layer_alpha_set(ltdc_layer_reg_t *layer, uint8_t alpha);
/**
 * @brief  Set LTDC layer addr.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 * @param  addr  Target address.
 */
void       ltdc_layer_addr_set(ltdc_layer_reg_t *layer, uint32_t addr);
/**
 * @brief  Set LTDC layer size.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 * @param  width  Parameter width.
 * @param  height  Parameter height.
 */
void       ltdc_layer_size_set(ltdc_layer_reg_t *layer, uint32_t width, uint32_t height);
/**
 * @brief  Set LTDC layer pixel format.
 * @param  layer  LTDC layer instance (LTDC_LAYER1 or LTDC_LAYER2).
 * @param  fmt  Parameter fmt.
 */
void       ltdc_layer_pixel_format_set(ltdc_layer_reg_t *layer, ltdc_pixel_fmt_t fmt);

/**
 * @brief  Enable LTDC interrupt sources.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void       ltdc_it_enable(ltdc_it_mask_t it);
/**
 * @brief  Disable LTDC interrupt sources.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void       ltdc_it_disable(ltdc_it_mask_t it);
/**
 * @brief  Check whether the specified LTDC status flag is set.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool       ltdc_flag_get(ltdc_flag_mask_t flag);
/**
 * @brief  Clear the specified LTDC status flags.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 */
void       ltdc_flag_clear(ltdc_flag_mask_t flag);
/**
 * @brief  Check whether the specified LTDC interrupt flag is active.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 * @retval true if active/set, false otherwise.
 */
bool       ltdc_it_flag_get(ltdc_it_mask_t it);
/**
 * @brief  Clear the specified LTDC interrupt pending flags.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void       ltdc_it_flag_clear(ltdc_it_mask_t it);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_LTDC_H */
