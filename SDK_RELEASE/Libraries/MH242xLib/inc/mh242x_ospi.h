/**
 * @file    mh242x_ospi.h
 * @brief   Octal-SPI (OSPI) driver interface for MH242x series MCUs.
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

#ifndef MH242X_OSPI_H
#define MH242X_OSPI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Sample shift & clock mode */
#define OSPI_SSHIFT_NONE          (0x00000000UL)
#define OSPI_SSHIFT_HALF_CYCLE    MH_BIT(4U)
#define OSPI_CKMODE_0             (0x00000000UL)
#define OSPI_CKMODE_3             MH_BIT(0U)

/* Chip-select high time */
#define OSPI_CSHT_1CYCLE          (0x0UL << 8U)
#define OSPI_CSHT_2CYCLE          (0x1UL << 8U)
#define OSPI_CSHT_3CYCLE          (0x2UL << 8U)
#define OSPI_CSHT_4CYCLE          (0x3UL << 8U)
#define OSPI_CSHT_5CYCLE          (0x4UL << 8U)
#define OSPI_CSHT_6CYCLE          (0x5UL << 8U)
#define OSPI_CSHT_7CYCLE          (0x6UL << 8U)
#define OSPI_CSHT_8CYCLE          (0x7UL << 8U)

/* Functional mode */
#define OSPI_FMODE_INDIRECT_WRITE (0x0UL << 26U)
#define OSPI_FMODE_INDIRECT_READ  (0x1UL << 26U)
#define OSPI_FMODE_AUTO_POLLING   (0x2UL << 26U)
#define OSPI_FMODE_MEMORY_MAPPED  (0x3UL << 26U)

/* Line modes */
#define OSPI_IMODE_NONE           (0x0UL << 8U)
#define OSPI_IMODE_1LINE          (0x1UL << 8U)
#define OSPI_IMODE_2LINE          (0x2UL << 8U)
#define OSPI_IMODE_4LINE          (0x3UL << 8U)

#define OSPI_ADMODE_NONE          (0x0UL << 10U)
#define OSPI_ADMODE_1LINE         (0x1UL << 10U)
#define OSPI_ADMODE_2LINE         (0x2UL << 10U)
#define OSPI_ADMODE_4LINE         (0x3UL << 10U)

#define OSPI_ADSIZE_8BIT          (0x0UL << 12U)
#define OSPI_ADSIZE_16BIT         (0x1UL << 12U)
#define OSPI_ADSIZE_24BIT         (0x2UL << 12U)
#define OSPI_ADSIZE_32BIT         (0x3UL << 12U)

#define OSPI_ABMODE_NONE          (0x0UL << 14U)
#define OSPI_ABMODE_1LINE         (0x1UL << 14U)
#define OSPI_ABMODE_2LINE         (0x2UL << 14U)
#define OSPI_ABMODE_4LINE         (0x3UL << 14U)

#define OSPI_ABSIZE_8BIT          (0x0UL << 16U)
#define OSPI_ABSIZE_16BIT         (0x1UL << 16U)
#define OSPI_ABSIZE_24BIT         (0x2UL << 16U)
#define OSPI_ABSIZE_32BIT         (0x3UL << 16U)

#define OSPI_DMODE_NONE           (0x0UL << 24U)
#define OSPI_DMODE_1LINE          (0x1UL << 24U)
#define OSPI_DMODE_2LINE          (0x2UL << 24U)
#define OSPI_DMODE_4LINE          (0x3UL << 24U)

/* CCR options */
#define OSPI_SIOO_DISABLE         (0x00000000UL)
#define OSPI_SIOO_ENABLE          MH_BIT(28U)
#define OSPI_DHHC_DISABLE         (0x00000000UL)
#define OSPI_DHHC_ENABLE          MH_BIT(30U)
#define OSPI_DDR_DISABLE          (0x00000000UL)
#define OSPI_DDR_ENABLE           MH_BIT(31U)

/* Auto-polling match mode */
#define OSPI_PMM_AND              (0x00000000UL)
#define OSPI_PMM_OR               MH_BIT(23U)

/* Status flags */
#define OSPI_FLAG_TE              MH_BIT(0U)
#define OSPI_FLAG_TC              MH_BIT(1U)
#define OSPI_FLAG_FT              MH_BIT(2U)
#define OSPI_FLAG_SM              MH_BIT(3U)
#define OSPI_FLAG_TO              MH_BIT(4U)
#define OSPI_FLAG_BUSY            MH_BIT(5U)
typedef uint32_t ospi_flag_mask_t;

/* Memory-mapped timeout modes */
#define OSPI_MMAP_TIMEOUT_NONE    (0UL)
#define OSPI_MMAP_TIMEOUT_CS_LOW  (1UL)
#define OSPI_MMAP_TIMEOUT_SINGLE  (2UL)
typedef uint32_t ospi_mmap_timeout_mode_t;

/* Boundary crossing values (CR0[31:27]) */
#define OSPI_BOUNDARY_NONE        (0x00UL << 27U)
#define OSPI_BOUNDARY_1K          (0x0AUL << 27U)
#define OSPI_BOUNDARY_2K          (0x0BUL << 27U)
typedef uint32_t ospi_boundary_t;

/* Dual-flash & flash select */
#define OSPI_FSELECT_1            (0x00000000UL)
#define OSPI_FSELECT_2            MH_BIT(7U)
#define OSPI_DFLASH_DISABLE       (0x00000000UL)
#define OSPI_DFLASH_ENABLE        MH_BIT(6U)

#define OSPI_CR_DFM_MASK          MH_BIT(6U)
#define OSPI_CR1_PRE_DATA_MASK    (0x20000000UL)

typedef struct {
    uint32_t sample_shift;
    uint32_t prescaler;
    uint32_t clock_mode;
    uint32_t cs_high_time;
    uint32_t flash_size;
    uint32_t flash_select;
    uint32_t dual_flash;
} ospi_cfg_t;

typedef struct {
    uint32_t fmode;
    uint32_t ddr_mode;
    uint32_t dhhc;
    uint32_t sioo_mode;
    uint32_t dmode;
    uint32_t dummy_cycles;
    uint32_t ab_size;
    uint32_t ab_mode;
    uint32_t ad_size;
    uint32_t ad_mode;
    uint32_t imode;
    uint32_t instruction;
} ospi_cmd_cfg_t;

/**
 * @brief  Reset OSPI peripheral to its default state.
 */
void     ospi_deinit(void);
/**
 * @brief  Fill OSPI configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     ospi_cfg_default(ospi_cfg_t *cfg);
/**
 * @brief  Initialize OSPI peripheral according to cfg.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     ospi_init(const ospi_cfg_t *cfg);
/**
 * @brief  Fill OSPI configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     ospi_cmd_cfg_default(ospi_cmd_cfg_t *cfg);
/**
 * @brief  Configure OSPI cmd.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     ospi_cmd_config(const ospi_cmd_cfg_t *cfg);
/**
 * @brief  Configure OSPI write cmd.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     ospi_write_cmd_config(const ospi_cmd_cfg_t *cfg);
/**
 * @brief  Enable OSPI peripheral.
 */
void     ospi_enable(void);
/**
 * @brief  Disable OSPI peripheral.
 */
void     ospi_disable(void);
/**
 * @brief  OSPI abort operation.
 */
void     ospi_abort(void);
/**
 * @brief  Set OSPI fifo threshold.
 * @param  threshold  Parameter threshold.
 */
void     ospi_fifo_threshold_set(uint32_t threshold);
/**
 * @brief  Set OSPI data length.
 * @param  length  Parameter length.
 */
void     ospi_data_length_set(uint32_t length);
/**
 * @brief  Set OSPI address.
 * @param  addr  Target address.
 */
void     ospi_address_set(uint32_t addr);
/**
 * @brief  Set OSPI alternate bytes.
 * @param  alt_bytes  Parameter alt_bytes.
 */
void     ospi_alternate_bytes_set(uint32_t alt_bytes);
/**
 * @brief  Configure OSPI auto polling.
 * @param  match  Parameter match.
 * @param  mask  Parameter mask.
 * @param  match_mode  Parameter match_mode.
 */
void     ospi_auto_polling_config(uint32_t match, uint32_t mask, uint32_t match_mode);
/**
 * @brief  Set OSPI auto polling interval.
 * @param  interval  Parameter interval.
 */
void     ospi_auto_polling_interval_set(uint32_t interval);
/**
 * @brief  Enable OSPI auto polling stop.
 */
void     ospi_auto_polling_stop_enable(void);
/**
 * @brief  Disable OSPI auto polling stop.
 */
void     ospi_auto_polling_stop_disable(void);
/**
 * @brief  Enable OSPI timeout counter.
 */
void     ospi_timeout_counter_enable(void);
/**
 * @brief  Disable OSPI timeout counter.
 */
void     ospi_timeout_counter_disable(void);
/**
 * @brief  Set OSPI timeout period.
 * @param  timeout  Parameter timeout.
 */
void     ospi_timeout_period_set(uint32_t timeout);
/**
 * @brief  OSPI send u8 operation.
 * @param  data  Data value to write or transmit.
 */
void     ospi_send_u8(uint8_t data);
/**
 * @brief  OSPI send u16 operation.
 * @param  data  Data value to write or transmit.
 */
void     ospi_send_u16(uint16_t data);
/**
 * @brief  OSPI send u32 operation.
 * @param  data  Data value to write or transmit.
 */
void     ospi_send_u32(uint32_t data);
/**
 * @brief  OSPI recv u8 operation.
 * @retval Operation result (uint8_t).
 */
uint8_t  ospi_recv_u8(void);
/**
 * @brief  OSPI recv u16 operation.
 * @retval Operation result (uint16_t).
 */
uint16_t ospi_recv_u16(void);
/**
 * @brief  OSPI recv u32 operation.
 * @retval Operation result (uint32_t).
 */
uint32_t ospi_recv_u32(void);
/**
 * @brief  Enable OSPI dma.
 */
void     ospi_dma_enable(void);
/**
 * @brief  Disable OSPI dma.
 */
void     ospi_dma_disable(void);
/**
 * @brief  Check whether the specified OSPI status flag is set.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool     ospi_flag_get(ospi_flag_mask_t flag);
/**
 * @brief  Clear the specified OSPI status flags.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 */
void     ospi_flag_clear(ospi_flag_mask_t flag);
/**
 * @brief  Get OSPI fifo level.
 * @retval Operation result (uint32_t).
 */
uint32_t ospi_fifo_level_get(void);

/* MH242x Octal / PSRAM / HyperBus extensions */
void     ospi_octal_enable(void);
/**
 * @brief  Disable OSPI octal.
 */
void     ospi_octal_disable(void);
/**
 * @brief  Enable OSPI dqs.
 */
void     ospi_dqs_enable(void);
/**
 * @brief  Disable OSPI dqs.
 */
void     ospi_dqs_disable(void);
/**
 * @brief  Enable OSPI pre drive.
 */
void     ospi_pre_drive_enable(void);
/**
 * @brief  Disable OSPI pre drive.
 */
void     ospi_pre_drive_disable(void);
/**
 * @brief  Enable OSPI mmw.
 */
void     ospi_mmw_enable(void);
/**
 * @brief  Disable OSPI mmw.
 */
void     ospi_mmw_disable(void);
/**
 * @brief  Enable OSPI dm.
 */
void     ospi_dm_enable(void);
/**
 * @brief  Disable OSPI dm.
 */
void     ospi_dm_disable(void);
/**
 * @brief  Set OSPI cmd2.
 * @param  cmd  Parameter cmd.
 */
void     ospi_cmd2_set(uint8_t cmd);
/**
 * @brief  Set OSPI rmap wr cmd.
 * @param  cmd  Parameter cmd.
 */
void     ospi_rmap_wr_cmd_set(uint8_t cmd);
/**
 * @brief  Set OSPI boundary.
 * @param  boundary  Parameter boundary.
 */
void     ospi_boundary_set(ospi_boundary_t boundary);
/**
 * @brief  Set OSPI mmap timeout mode.
 * @param  mode  Parameter mode.
 */
void     ospi_mmap_timeout_mode_set(ospi_mmap_timeout_mode_t mode);
/**
 * @brief  Enable OSPI hyperbus.
 */
void     ospi_hyperbus_enable(void);
/**
 * @brief  Disable OSPI hyperbus.
 */
void     ospi_hyperbus_disable(void);
/**
 * @brief  Set OSPI hyperbus trwr.
 * @param  count  Parameter count.
 */
void     ospi_hyperbus_trwr_set(uint8_t count);

/** @brief Enable selected interrupts using the OSPI_FLAG_* masks. */
void ospi_it_enable(ospi_flag_mask_t sources);
/** @brief Disable selected interrupts using the OSPI_FLAG_* masks. */
void ospi_it_disable(ospi_flag_mask_t sources);
/** @brief Check whether any selected interrupt is enabled and pending. */
bool ospi_it_flag_get(ospi_flag_mask_t sources);
/** @brief Enable OSPI hardware encryption mode (CR1[25]). */
void ospi_crypt_enable(void);
/** @brief Disable OSPI hardware encryption mode (CR1[25]). */
void ospi_crypt_disable(void);
/** @brief Read back the active OSPI functional mode (CCR.FMODE[27:26]). */
uint32_t ospi_fmode_get(void);
/** @brief Enable OSPI dual-flash mode (CR.DFM). */
void ospi_dual_flash_enable(void);
/** @brief Disable OSPI dual-flash mode (CR.DFM). */
void ospi_dual_flash_disable(void);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_OSPI_H */
