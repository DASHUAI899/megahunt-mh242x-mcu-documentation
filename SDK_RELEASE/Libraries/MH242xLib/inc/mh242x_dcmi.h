/**
 * @file    mh242x_dcmi.h
 * @brief   Digital Camera Interface (DCMI) driver interface for MH242x series MCUs.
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

#ifndef MH242X_DCMI_H
#define MH242X_DCMI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* DCMI CR control bits */
#define DCMI_CR_CAPTURE              MH_BIT(0U)
#define DCMI_CR_CM                   MH_BIT(1U)
#define DCMI_CR_CROP                 MH_BIT(2U)
#define DCMI_CR_JPEG                 MH_BIT(3U)
#define DCMI_CR_ESS                  MH_BIT(4U)
#define DCMI_CR_PCKPOL               MH_BIT(5U)
#define DCMI_CR_HSPOL                MH_BIT(6U)
#define DCMI_CR_VSPOL                MH_BIT(7U)
#define DCMI_CR_FCRC_MASK            (0x3UL << 8U)
#define DCMI_CR_EDM_MASK             (0x3UL << 10U)
#define DCMI_CR_ENABLE               MH_BIT(14U)

/* Interrupt bitmasks (combinable with bitwise OR) */
#define DCMI_IT_FRAME                MH_BIT(0U)
#define DCMI_IT_OVF                  MH_BIT(1U)
#define DCMI_IT_ERR                  MH_BIT(2U)
#define DCMI_IT_VSYNC                MH_BIT(3U)
#define DCMI_IT_LINE                 MH_BIT(4U)
typedef uint32_t dcmi_it_mask_t;

/* Raw interrupt / clearable flag bitmasks (DCMI->risr / DCMI->icr) */
#define DCMI_FLAG_FRAME_RAW          MH_BIT(0U)
#define DCMI_FLAG_OVF_RAW            MH_BIT(1U)
#define DCMI_FLAG_ERR_RAW            MH_BIT(2U)
#define DCMI_FLAG_VSYNC_RAW          MH_BIT(3U)
#define DCMI_FLAG_LINE_RAW           MH_BIT(4U)
typedef uint32_t dcmi_flag_mask_t;

/* Status register flag bitmasks (DCMI->sr) */
#define DCMI_SR_HSYNC                MH_BIT(0U)
#define DCMI_SR_VSYNC                MH_BIT(1U)
#define DCMI_SR_FNE                  MH_BIT(2U)
typedef uint32_t dcmi_status_mask_t;

typedef enum {
    DCMI_CAPTURE_CONTINUOUS = 0x0000UL,
    DCMI_CAPTURE_SNAPSHOT   = DCMI_CR_CM
} dcmi_capture_mode_t;

typedef enum {
    DCMI_SYNCHRO_HARDWARE = 0x0000UL,
    DCMI_SYNCHRO_EMBEDDED = DCMI_CR_ESS
} dcmi_synchro_mode_t;

typedef enum {
    DCMI_PCK_FALLING = 0x0000UL,
    DCMI_PCK_RISING  = DCMI_CR_PCKPOL
} dcmi_pck_pol_t;

typedef enum {
    DCMI_HSYNC_LOW  = 0x0000UL,
    DCMI_HSYNC_HIGH = DCMI_CR_HSPOL
} dcmi_hsync_pol_t;

typedef enum {
    DCMI_VSYNC_LOW  = 0x0000UL,
    DCMI_VSYNC_HIGH = DCMI_CR_VSPOL
} dcmi_vsync_pol_t;

typedef enum {
    DCMI_RATE_ALL_FRAME  = (0x0UL << 8U),
    DCMI_RATE_1OF2_FRAME = (0x1UL << 8U),
    DCMI_RATE_1OF4_FRAME = (0x2UL << 8U)
} dcmi_capture_rate_t;

typedef enum {
    DCMI_DATA_WIDTH_8B  = (0x0UL << 10U),
    DCMI_DATA_WIDTH_10B = (0x1UL << 10U),
    DCMI_DATA_WIDTH_12B = (0x2UL << 10U),
    DCMI_DATA_WIDTH_14B = (0x3UL << 10U)
} dcmi_data_width_t;

typedef struct {
    dcmi_capture_mode_t capture_mode;
    dcmi_synchro_mode_t synchro_mode;
    dcmi_pck_pol_t      pck_polarity;
    dcmi_vsync_pol_t    vsync_polarity;
    dcmi_hsync_pol_t    hsync_polarity;
    dcmi_capture_rate_t capture_rate;
    dcmi_data_width_t   data_width;
} dcmi_cfg_t;

typedef struct {
    uint16_t vertical_start_line;
    uint16_t horizontal_offset;
    uint16_t vertical_line_count;
    uint16_t capture_count;
} dcmi_crop_cfg_t;

typedef struct {
    uint8_t frame_start;
    uint8_t line_start;
    uint8_t line_end;
    uint8_t frame_end;
} dcmi_sync_codes_t;

/**
 * @brief  Reset DCMI peripheral to its default state.
 */
void     dcmi_deinit(void);
/**
 * @brief  Fill DCMI configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     dcmi_cfg_default(dcmi_cfg_t *cfg);
/**
 * @brief  Initialize DCMI peripheral according to cfg.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     dcmi_init(const dcmi_cfg_t *cfg);
/**
 * @brief  Enable DCMI peripheral.
 */
void     dcmi_enable(void);
/**
 * @brief  Disable DCMI peripheral.
 */
void     dcmi_disable(void);
/**
 * @brief  Enable DCMI capture.
 */
void     dcmi_capture_enable(void);
/**
 * @brief  Disable DCMI capture.
 */
void     dcmi_capture_disable(void);
/**
 * @brief  Configure DCMI crop.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     dcmi_crop_config(const dcmi_crop_cfg_t *cfg);
/**
 * @brief  Enable DCMI crop.
 */
void     dcmi_crop_enable(void);
/**
 * @brief  Disable DCMI crop.
 */
void     dcmi_crop_disable(void);
/**
 * @brief  Set DCMI sync codes.
 * @param  codes  Parameter codes.
 */
void     dcmi_sync_codes_set(const dcmi_sync_codes_t *codes);
/**
 * @brief  Enable DCMI jpeg.
 */
void     dcmi_jpeg_enable(void);
/**
 * @brief  Disable DCMI jpeg.
 */
void     dcmi_jpeg_disable(void);
/**
 * @brief  DCMI data recv operation.
 * @retval Operation result (uint32_t).
 */
uint32_t dcmi_data_recv(void);

/**
 * @brief  Enable DCMI interrupt sources.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void     dcmi_it_enable(dcmi_it_mask_t it);
/**
 * @brief  Disable DCMI interrupt sources.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void     dcmi_it_disable(dcmi_it_mask_t it);
/**
 * @brief  Get DCMI status.
 * @param  status_flag  Parameter status_flag.
 * @retval true if active/set, false otherwise.
 */
bool     dcmi_status_get(dcmi_status_mask_t status_flag);
/**
 * @brief  Check whether the specified DCMI status flag is set.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool     dcmi_flag_get(dcmi_flag_mask_t flag);
/**
 * @brief  Clear the specified DCMI status flags.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 */
void     dcmi_flag_clear(dcmi_flag_mask_t flag);
/**
 * @brief  Check whether the specified DCMI interrupt flag is active.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 * @retval true if active/set, false otherwise.
 */
bool     dcmi_it_flag_get(dcmi_it_mask_t it);
/**
 * @brief  Clear the specified DCMI interrupt pending flags.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void     dcmi_it_flag_clear(dcmi_it_mask_t it);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_DCMI_H */
