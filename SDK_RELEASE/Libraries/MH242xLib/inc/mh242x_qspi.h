/**
 * @file    mh242x_qspi.h
 * @brief   Quad-SPI (QUADSPI) driver interface for MH242x series MCUs.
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

#ifndef MH242X_QSPI_H
#define MH242X_QSPI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Sample shift */
#define QSPI_SSHIFT_NONE          (0x00000000UL)
#define QSPI_SSHIFT_HALF_CYCLE    MH_BIT(4U)

/* Clock mode */
#define QSPI_CKMODE_0             (0x00000000UL)
#define QSPI_CKMODE_3             MH_BIT(0U)

/* Chip-select high time (1..8 cycles) */
#define QSPI_CSHT_1CYCLE          (0x0UL << 8U)
#define QSPI_CSHT_2CYCLE          (0x1UL << 8U)
#define QSPI_CSHT_3CYCLE          (0x2UL << 8U)
#define QSPI_CSHT_4CYCLE          (0x3UL << 8U)
#define QSPI_CSHT_5CYCLE          (0x4UL << 8U)
#define QSPI_CSHT_6CYCLE          (0x5UL << 8U)
#define QSPI_CSHT_7CYCLE          (0x6UL << 8U)
#define QSPI_CSHT_8CYCLE          (0x7UL << 8U)

/* Functional mode */
#define QSPI_FMODE_INDIRECT_WRITE (0x0UL << 26U)
#define QSPI_FMODE_INDIRECT_READ  (0x1UL << 26U)
#define QSPI_FMODE_AUTO_POLLING   (0x2UL << 26U)
#define QSPI_FMODE_MEMORY_MAPPED  (0x3UL << 26U)

/* Instruction / address / alternate / data line modes */
#define QSPI_IMODE_NONE           (0x0UL << 8U)
#define QSPI_IMODE_1LINE          (0x1UL << 8U)
#define QSPI_IMODE_2LINE          (0x2UL << 8U)
#define QSPI_IMODE_4LINE          (0x3UL << 8U)

#define QSPI_ADMODE_NONE          (0x0UL << 10U)
#define QSPI_ADMODE_1LINE         (0x1UL << 10U)
#define QSPI_ADMODE_2LINE         (0x2UL << 10U)
#define QSPI_ADMODE_4LINE         (0x3UL << 10U)

#define QSPI_ADSIZE_8BIT          (0x0UL << 12U)
#define QSPI_ADSIZE_16BIT         (0x1UL << 12U)
#define QSPI_ADSIZE_24BIT         (0x2UL << 12U)
#define QSPI_ADSIZE_32BIT         (0x3UL << 12U)

#define QSPI_ABMODE_NONE          (0x0UL << 14U)
#define QSPI_ABMODE_1LINE         (0x1UL << 14U)
#define QSPI_ABMODE_2LINE         (0x2UL << 14U)
#define QSPI_ABMODE_4LINE         (0x3UL << 14U)

#define QSPI_ABSIZE_8BIT          (0x0UL << 16U)
#define QSPI_ABSIZE_16BIT         (0x1UL << 16U)
#define QSPI_ABSIZE_24BIT         (0x2UL << 16U)
#define QSPI_ABSIZE_32BIT         (0x3UL << 16U)

#define QSPI_DMODE_NONE           (0x0UL << 24U)
#define QSPI_DMODE_1LINE          (0x1UL << 24U)
#define QSPI_DMODE_2LINE          (0x2UL << 24U)
#define QSPI_DMODE_4LINE          (0x3UL << 24U)

/* CCR option flags */
#define QSPI_SIOO_DISABLE         (0x00000000UL)
#define QSPI_SIOO_ENABLE          MH_BIT(28U)
#define QSPI_DHHC_DISABLE         (0x00000000UL)
#define QSPI_DHHC_ENABLE          MH_BIT(30U)
#define QSPI_DDR_DISABLE          (0x00000000UL)
#define QSPI_DDR_ENABLE           MH_BIT(31U)

/* Auto-polling match mode */
#define QSPI_PMM_AND              (0x00000000UL)
#define QSPI_PMM_OR               MH_BIT(23U)

/* Status flags */
#define QSPI_FLAG_TE              MH_BIT(0U)
#define QSPI_FLAG_TC              MH_BIT(1U)
#define QSPI_FLAG_FT              MH_BIT(2U)
#define QSPI_FLAG_SM              MH_BIT(3U)
#define QSPI_FLAG_TO              MH_BIT(4U)
#define QSPI_FLAG_BUSY            MH_BIT(5U)
typedef uint32_t qspi_flag_mask_t;

typedef struct {
    uint32_t sample_shift;
    uint32_t prescaler;
    uint32_t clock_mode;
    uint32_t cs_high_time;
    uint32_t flash_size;
} qspi_cfg_t;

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
} qspi_cmd_cfg_t;

/**
 * @brief  Reset QSPI peripheral to its default state.
 */
void     qspi_deinit(void);
/**
 * @brief  Fill QSPI configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     qspi_cfg_default(qspi_cfg_t *cfg);
/**
 * @brief  Initialize QSPI peripheral according to cfg.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     qspi_init(const qspi_cfg_t *cfg);
/**
 * @brief  Fill QSPI configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     qspi_cmd_cfg_default(qspi_cmd_cfg_t *cfg);
/**
 * @brief  Configure QSPI cmd.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     qspi_cmd_config(const qspi_cmd_cfg_t *cfg);
/**
 * @brief  Configure QSPI write cmd.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     qspi_write_cmd_config(const qspi_cmd_cfg_t *cfg);
/**
 * @brief  Enable QSPI mmw.
 */
void     qspi_mmw_enable(void);
/**
 * @brief  Disable QSPI mmw.
 */
void     qspi_mmw_disable(void);
/**
 * @brief  Enable QSPI peripheral.
 */
void     qspi_enable(void);
/**
 * @brief  Disable QSPI peripheral.
 */
void     qspi_disable(void);
/**
 * @brief  QSPI abort operation.
 */
void     qspi_abort(void);
/**
 * @brief  Set QSPI fifo threshold.
 * @param  threshold  Parameter threshold.
 */
void     qspi_fifo_threshold_set(uint32_t threshold);
/**
 * @brief  Set QSPI data length.
 * @param  length  Parameter length.
 */
void     qspi_data_length_set(uint32_t length);
/**
 * @brief  Set QSPI address.
 * @param  addr  Target address.
 */
void     qspi_address_set(uint32_t addr);
/**
 * @brief  Set QSPI alternate bytes.
 * @param  alt_bytes  Parameter alt_bytes.
 */
void     qspi_alternate_bytes_set(uint32_t alt_bytes);
/**
 * @brief  Configure QSPI auto polling.
 * @param  match  Parameter match.
 * @param  mask  Parameter mask.
 * @param  match_mode  Parameter match_mode.
 */
void     qspi_auto_polling_config(uint32_t match, uint32_t mask, uint32_t match_mode);
/**
 * @brief  Set QSPI auto polling interval.
 * @param  interval  Parameter interval.
 */
void     qspi_auto_polling_interval_set(uint32_t interval);
/**
 * @brief  Enable QSPI auto polling stop.
 */
void     qspi_auto_polling_stop_enable(void);
/**
 * @brief  Disable QSPI auto polling stop.
 */
void     qspi_auto_polling_stop_disable(void);
/**
 * @brief  Enable QSPI timeout counter.
 */
void     qspi_timeout_counter_enable(void);
/**
 * @brief  Disable QSPI timeout counter.
 */
void     qspi_timeout_counter_disable(void);
/**
 * @brief  Set QSPI timeout period.
 * @param  timeout  Parameter timeout.
 */
void     qspi_timeout_period_set(uint32_t timeout);
/**
 * @brief  QSPI send u8 operation.
 * @param  data  Data value to write or transmit.
 */
void     qspi_send_u8(uint8_t data);
/**
 * @brief  QSPI send u16 operation.
 * @param  data  Data value to write or transmit.
 */
void     qspi_send_u16(uint16_t data);
/**
 * @brief  QSPI send u32 operation.
 * @param  data  Data value to write or transmit.
 */
void     qspi_send_u32(uint32_t data);
/**
 * @brief  QSPI recv u8 operation.
 * @retval Operation result (uint8_t).
 */
uint8_t  qspi_recv_u8(void);
/**
 * @brief  QSPI recv u16 operation.
 * @retval Operation result (uint16_t).
 */
uint16_t qspi_recv_u16(void);
/**
 * @brief  QSPI recv u32 operation.
 * @retval Operation result (uint32_t).
 */
uint32_t qspi_recv_u32(void);
/**
 * @brief  Enable QSPI dma.
 */
void     qspi_dma_enable(void);
/**
 * @brief  Disable QSPI dma.
 */
void     qspi_dma_disable(void);
/**
 * @brief  Check whether the specified QSPI status flag is set.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool     qspi_flag_get(qspi_flag_mask_t flag);
/**
 * @brief  Clear the specified QSPI status flags.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 */
void     qspi_flag_clear(qspi_flag_mask_t flag);
/**
 * @brief  Get QSPI fifo level.
 * @retval Operation result (uint32_t).
 */
uint32_t qspi_fifo_level_get(void);

/** @brief Enable selected interrupts using the QSPI_FLAG_* masks. */
void qspi_it_enable(qspi_flag_mask_t sources);
/** @brief Disable selected interrupts using the QSPI_FLAG_* masks. */
void qspi_it_disable(qspi_flag_mask_t sources);
/** @brief Check whether any selected interrupt is enabled and pending. */
bool qspi_it_flag_get(qspi_flag_mask_t sources);

typedef enum {
    QSPI_BOUNDARY_NONE = 0U,
    QSPI_BOUNDARY_8B = 3U,
    QSPI_BOUNDARY_16B,
    QSPI_BOUNDARY_32B,
    QSPI_BOUNDARY_64B,
    QSPI_BOUNDARY_128B,
    QSPI_BOUNDARY_256B,
    QSPI_BOUNDARY_512B,
    QSPI_BOUNDARY_1K,
    QSPI_BOUNDARY_2K,
    QSPI_BOUNDARY_4K,
    QSPI_BOUNDARY_8K,
    QSPI_BOUNDARY_16K,
    QSPI_BOUNDARY_32K,
    QSPI_BOUNDARY_64K,
    QSPI_BOUNDARY_128K,
    QSPI_BOUNDARY_256K,
    QSPI_BOUNDARY_512K,
    QSPI_BOUNDARY_1M
} qspi_boundary_t;

typedef enum {
    QSPI_MMAP_TIMEOUT_IDLE = 0U,
    QSPI_MMAP_TIMEOUT_CS_LOW,
    QSPI_MMAP_TIMEOUT_SINGLE
} qspi_mmap_timeout_mode_t;

/** @brief Set the memory-mapped write instruction. Configure before mapped accesses. */
mh_status_t qspi_rmap_wr_cmd_set(uint8_t command);
/** @brief Set the memory boundary that terminates a continuous access. */
mh_status_t qspi_boundary_set(qspi_boundary_t boundary);
/** @brief Select the memory-mapped timeout behavior. */
mh_status_t qspi_mmap_timeout_mode_set(qspi_mmap_timeout_mode_t mode);
/** @brief Enable QSPI hardware encryption mode (CR1[25]). */
void qspi_crypt_enable(void);
/** @brief Disable QSPI hardware encryption mode (CR1[25]). */
void qspi_crypt_disable(void);
/** @brief Read back the active QSPI functional mode (CCR.FMODE[27:26]). */
uint32_t qspi_fmode_get(void);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_QSPI_H */
