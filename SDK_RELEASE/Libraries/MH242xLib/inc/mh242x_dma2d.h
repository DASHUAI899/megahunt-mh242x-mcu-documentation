/**
 * @file    mh242x_dma2d.h
 * @brief   2D DMA Graphic Accelerator (DMA2D) driver interface for MH242x series MCUs.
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

#ifndef MH242X_DMA2D_H
#define MH242X_DMA2D_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Control register bits (DMA2D->cr) */
#define DMA2D_CR_START                MH_BIT(0U)
#define DMA2D_CR_SUSP                 MH_BIT(1U)
#define DMA2D_CR_ABORT                MH_BIT(2U)
#define DMA2D_CR_MODE_MASK            (0x3UL << 16U)

/* Interrupt enable bitmasks in DMA2D->cr (bits [13:8], combinable with bitwise OR) */
#define DMA2D_IT_TE                   MH_BIT(8U)
#define DMA2D_IT_TC                   MH_BIT(9U)
#define DMA2D_IT_TW                   MH_BIT(10U)
#define DMA2D_IT_CAE                  MH_BIT(11U)
#define DMA2D_IT_CTC                  MH_BIT(12U)
#define DMA2D_IT_CE                   MH_BIT(13U)
typedef uint32_t dma2d_it_mask_t;

/* Status & clear flag bitmasks in DMA2D->isr / DMA2D->ifcr (bits [5:0], combinable) */
#define DMA2D_FLAG_TE                 MH_BIT(0U)
#define DMA2D_FLAG_TC                 MH_BIT(1U)
#define DMA2D_FLAG_TW                 MH_BIT(2U)
#define DMA2D_FLAG_CAE                MH_BIT(3U)
#define DMA2D_FLAG_CTC                MH_BIT(4U)
#define DMA2D_FLAG_CE                 MH_BIT(5U)
typedef uint32_t dma2d_flag_mask_t;

typedef enum {
    DMA2D_MODE_M2M       = (0x0UL << 16U),
    DMA2D_MODE_M2M_PFC   = (0x1UL << 16U),
    DMA2D_MODE_M2M_BLEND = (0x2UL << 16U),
    DMA2D_MODE_R2M       = (0x3UL << 16U)
} dma2d_mode_t;

typedef enum {
    DMA2D_OUT_ARGB8888 = 0x00UL,
    DMA2D_OUT_RGB888   = 0x01UL,
    DMA2D_OUT_RGB565   = 0x02UL,
    DMA2D_OUT_ARGB1555 = 0x03UL,
    DMA2D_OUT_ARGB4444 = 0x04UL
} dma2d_out_cm_t;

typedef enum {
    DMA2D_IN_ARGB8888 = 0x00UL,
    DMA2D_IN_RGB888   = 0x01UL,
    DMA2D_IN_RGB565   = 0x02UL,
    DMA2D_IN_ARGB1555 = 0x03UL,
    DMA2D_IN_ARGB4444 = 0x04UL,
    DMA2D_IN_L8       = 0x05UL,
    DMA2D_IN_AL44     = 0x06UL,
    DMA2D_IN_AL88     = 0x07UL,
    DMA2D_IN_L4       = 0x08UL,
    DMA2D_IN_A8       = 0x09UL,
    DMA2D_IN_A4       = 0x0AUL
} dma2d_in_cm_t;

typedef enum {
    DMA2D_CLUT_ARGB8888 = 0x00UL,
    DMA2D_CLUT_RGB888   = MH_BIT(4U)
} dma2d_clut_cm_t;

typedef enum {
    DMA2D_ALPHA_NO_MODIF = (0x0UL << 16U),
    DMA2D_ALPHA_REPLACE  = (0x1UL << 16U),
    DMA2D_ALPHA_COMBINE  = (0x2UL << 16U)
} dma2d_alpha_mode_t;

typedef struct {
    dma2d_mode_t   mode;
    dma2d_out_cm_t color_mode;
    uint32_t       output_alpha;
    uint32_t       output_red;
    uint32_t       output_green;
    uint32_t       output_blue;
    uint32_t       output_addr;
    uint16_t       output_offset;
    uint16_t       number_of_line;
    uint16_t       pixel_per_line;
} dma2d_cfg_t;

typedef struct {
    uint32_t           mem_addr;
    uint16_t           line_offset;
    dma2d_in_cm_t      color_mode;
    dma2d_clut_cm_t    clut_color_mode;
    uint8_t            clut_size;
    dma2d_alpha_mode_t alpha_mode;
    uint8_t            alpha_value;
    uint8_t            blue;
    uint8_t            green;
    uint8_t            red;
    uint32_t           clut_addr;
} dma2d_layer_cfg_t;

/**
 * @brief  Reset DMA2D peripheral to its default state.
 */
void dma2d_deinit(void);
/**
 * @brief  Fill DMA2D configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void dma2d_cfg_default(dma2d_cfg_t *cfg);
/**
 * @brief  Initialize DMA2D peripheral according to cfg.
 * @param  cfg  Pointer to the module configuration structure.
 */
void dma2d_init(const dma2d_cfg_t *cfg);
/**
 * @brief  DMA2D start operation.
 */
void dma2d_start(void);
/**
 * @brief  DMA2D abort operation.
 */
void dma2d_abort(void);
/**
 * @brief  Enable DMA2D suspend.
 */
void dma2d_suspend_enable(void);
/**
 * @brief  Disable DMA2D suspend.
 */
void dma2d_suspend_disable(void);

/**
 * @brief  Fill DMA2D configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void dma2d_layer_cfg_default(dma2d_layer_cfg_t *cfg);
/**
 * @brief  Configure DMA2D fg.
 * @param  cfg  Pointer to the module configuration structure.
 */
void dma2d_fg_config(const dma2d_layer_cfg_t *cfg);
/**
 * @brief  Configure DMA2D bg.
 * @param  cfg  Pointer to the module configuration structure.
 */
void dma2d_bg_config(const dma2d_layer_cfg_t *cfg);
/**
 * @brief  DMA2D fg clut load start operation.
 */
void dma2d_fg_clut_load_start(void);
/**
 * @brief  DMA2D bg clut load start operation.
 */
void dma2d_bg_clut_load_start(void);

/**
 * @brief  Configure DMA2D dead time.
 * @param  dead_time  Parameter dead_time.
 * @param  enable  Parameter enable.
 */
void dma2d_dead_time_config(uint8_t dead_time, bool enable);
/**
 * @brief  Set DMA2D line watermark.
 * @param  line  Parameter line.
 */
void dma2d_line_watermark_set(uint16_t line);

/**
 * @brief  Enable DMA2D interrupt sources.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void dma2d_it_enable(dma2d_it_mask_t it);
/**
 * @brief  Disable DMA2D interrupt sources.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void dma2d_it_disable(dma2d_it_mask_t it);
/**
 * @brief  Check whether the specified DMA2D status flag is set.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool dma2d_flag_get(dma2d_flag_mask_t flag);
/**
 * @brief  Clear the specified DMA2D status flags.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 */
void dma2d_flag_clear(dma2d_flag_mask_t flag);
/**
 * @brief  Check whether the specified DMA2D interrupt flag is active.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 * @retval true if active/set, false otherwise.
 */
bool dma2d_it_flag_get(dma2d_it_mask_t it);
/**
 * @brief  Clear the specified DMA2D interrupt pending flags.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void dma2d_it_flag_clear(dma2d_it_mask_t it);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_DMA2D_H */
