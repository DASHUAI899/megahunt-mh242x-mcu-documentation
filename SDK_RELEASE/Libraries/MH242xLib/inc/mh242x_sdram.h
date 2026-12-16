/**
 * @file    mh242x_sdram.h
 * @brief   SDRAM controller driver interface for MH242x series MCUs.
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

#ifndef MH242X_SDRAM_H
#define MH242X_SDRAM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* SCONR register bit definitions */
#define SDRAM_SCONR_DATA_WIDTH_POS          (13U)
#define SDRAM_SCONR_DATA_WIDTH_MASK         (0x03UL << SDRAM_SCONR_DATA_WIDTH_POS)
#define SDRAM_SCONR_COL_WIDTH_POS           (9U)
#define SDRAM_SCONR_COL_WIDTH_MASK          (0x0FUL << SDRAM_SCONR_COL_WIDTH_POS)
#define SDRAM_SCONR_ROW_WIDTH_POS           (5U)
#define SDRAM_SCONR_ROW_WIDTH_MASK          (0x0FUL << SDRAM_SCONR_ROW_WIDTH_POS)
#define SDRAM_SCONR_BANK_WIDTH_POS          (3U)
#define SDRAM_SCONR_BANK_WIDTH_MASK         (0x03UL << SDRAM_SCONR_BANK_WIDTH_POS)

/* STMG0R register bit definitions */
#define SDRAM_STMG0R_RC_POS                 (22U)
#define SDRAM_STMG0R_RC_MASK                (0x0FUL << SDRAM_STMG0R_RC_POS)
#define SDRAM_STMG0R_XSR_HIGH_POS           (27U)
#define SDRAM_STMG0R_XSR_LOW_POS            (18U)
#define SDRAM_STMG0R_XSR_MASK               ((0x1FUL << 27U) | (0x0FUL << 18U))
#define SDRAM_STMG0R_RCAR_POS               (14U)
#define SDRAM_STMG0R_RCAR_MASK              (0x0FUL << SDRAM_STMG0R_RCAR_POS)
#define SDRAM_STMG0R_WR_POS                 (12U)
#define SDRAM_STMG0R_WR_MASK                (0x03UL << SDRAM_STMG0R_WR_POS)
#define SDRAM_STMG0R_RP_POS                 (9U)
#define SDRAM_STMG0R_RP_MASK                (0x07UL << SDRAM_STMG0R_RP_POS)
#define SDRAM_STMG0R_RCD_POS                (6U)
#define SDRAM_STMG0R_RCD_MASK               (0x07UL << SDRAM_STMG0R_RCD_POS)
#define SDRAM_STMG0R_RAS_MIN_POS            (2U)
#define SDRAM_STMG0R_RAS_MIN_MASK           (0x0FUL << SDRAM_STMG0R_RAS_MIN_POS)
#define SDRAM_STMG0R_CAS_LATE_MASK          ((0x01UL << 26U) | 0x03UL)

/* STMG1R register bit definitions */
#define SDRAM_STMG1R_WTR_POS                (20U)
#define SDRAM_STMG1R_WTR_MASK               (0x03UL << SDRAM_STMG1R_WTR_POS)
#define SDRAM_STMG1R_INIT_REF_POS           (16U)
#define SDRAM_STMG1R_INIT_REF_MASK          (0x0FUL << SDRAM_STMG1R_INIT_REF_POS)
#define SDRAM_STMG1R_INIT_POS               (0U)
#define SDRAM_STMG1R_INIT_MASK              (0xFFFFUL)

/* SCTLR register bit definitions */
#define SDRAM_SCTLR_SELF_REFRESH_STATUS     MH_BIT(11U)
#define SDRAM_SCTLR_READ_PIPE_POS           (6U)
#define SDRAM_SCTLR_READ_PIPE_MASK          (0x07UL << SDRAM_SCTLR_READ_PIPE_POS)
#define SDRAM_SCTLR_FULL_REF_AFTER_SR       MH_BIT(5U)
#define SDRAM_SCTLR_FULL_REF_BEFORE_SR      MH_BIT(4U)
#define SDRAM_SCTLR_PRECHARGE_ALG           MH_BIT(3U)
#define SDRAM_SCTLR_POWER_DOWN              MH_BIT(2U)
#define SDRAM_SCTLR_SELF_REFRESH            MH_BIT(1U)
#define SDRAM_SCTLR_INITIALIZE              MH_BIT(0U)

/* SREFR register bit definitions */
#define SDRAM_SREFR_REF_MASK                (0xFFFFUL)

typedef enum {
    SDRAM_DATA_WIDTH_16BIT = (0x00UL << SDRAM_SCONR_DATA_WIDTH_POS),
    SDRAM_DATA_WIDTH_32BIT = (0x01UL << SDRAM_SCONR_DATA_WIDTH_POS)
} sdram_data_width_t;

typedef enum {
    SDRAM_BANK_BITS_1 = (0x00UL << SDRAM_SCONR_BANK_WIDTH_POS),
    SDRAM_BANK_BITS_2 = (0x01UL << SDRAM_SCONR_BANK_WIDTH_POS)
} sdram_bank_bits_t;

typedef enum {
    SDRAM_COL_BITS_8  = (0x07UL << SDRAM_SCONR_COL_WIDTH_POS),
    SDRAM_COL_BITS_9  = (0x08UL << SDRAM_SCONR_COL_WIDTH_POS),
    SDRAM_COL_BITS_10 = (0x09UL << SDRAM_SCONR_COL_WIDTH_POS),
    SDRAM_COL_BITS_11 = (0x0AUL << SDRAM_SCONR_COL_WIDTH_POS),
    SDRAM_COL_BITS_12 = (0x0BUL << SDRAM_SCONR_COL_WIDTH_POS),
    SDRAM_COL_BITS_13 = (0x0CUL << SDRAM_SCONR_COL_WIDTH_POS),
    SDRAM_COL_BITS_14 = (0x0DUL << SDRAM_SCONR_COL_WIDTH_POS),
    SDRAM_COL_BITS_15 = (0x0EUL << SDRAM_SCONR_COL_WIDTH_POS)
} sdram_col_bits_t;

typedef enum {
    SDRAM_ROW_BITS_11 = (0x0AUL << SDRAM_SCONR_ROW_WIDTH_POS),
    SDRAM_ROW_BITS_12 = (0x0BUL << SDRAM_SCONR_ROW_WIDTH_POS),
    SDRAM_ROW_BITS_13 = (0x0CUL << SDRAM_SCONR_ROW_WIDTH_POS),
    SDRAM_ROW_BITS_14 = (0x0DUL << SDRAM_SCONR_ROW_WIDTH_POS),
    SDRAM_ROW_BITS_15 = (0x0EUL << SDRAM_SCONR_ROW_WIDTH_POS),
    SDRAM_ROW_BITS_16 = (0x0FUL << SDRAM_SCONR_ROW_WIDTH_POS)
} sdram_row_bits_t;

typedef enum {
    SDRAM_PRECHARGE_IMMEDIATE = 0x00UL,
    SDRAM_PRECHARGE_DELAYED   = SDRAM_SCTLR_PRECHARGE_ALG
} sdram_precharge_t;

typedef enum {
    SDRAM_CAS_1CLK = 0x00UL,
    SDRAM_CAS_2CLK = 0x01UL,
    SDRAM_CAS_3CLK = 0x02UL,
    SDRAM_CAS_4CLK = 0x03UL
} sdram_cas_t;

typedef enum {
    SDRAM_CLK_DIV1 = 0x18000000UL,
    SDRAM_CLK_DIV2 = 0x00000000UL,
    SDRAM_CLK_DIV3 = 0x08000000UL,
    SDRAM_CLK_DIV4 = 0x10000000UL
} sdram_clk_div_t;

typedef enum {
    SDRAM_CMD_INITIALIZE        = 0x00U,
    SDRAM_CMD_ENTER_SELF_REF    = 0x01U,
    SDRAM_CMD_EXIT_SELF_REF     = 0x02U,
    SDRAM_CMD_ENTER_POWER_DOWN  = 0x03U,
    SDRAM_CMD_EXIT_POWER_DOWN   = 0x04U
} sdram_cmd_t;

/* Command status flag bitmasks (SDRAM->sctlr) */
#define SDRAM_FLAG_INITIALIZE               SDRAM_SCTLR_INITIALIZE
#define SDRAM_FLAG_SELF_REFRESH             SDRAM_SCTLR_SELF_REFRESH_STATUS
#define SDRAM_FLAG_POWER_DOWN               SDRAM_SCTLR_POWER_DOWN
typedef uint32_t sdram_flag_mask_t;

typedef struct {
    sdram_data_width_t data_width;
    sdram_bank_bits_t  bank_bits;
    sdram_col_bits_t   col_bits;
    sdram_row_bits_t   row_bits;
    sdram_precharge_t  precharge;
    bool               full_refresh_before_sr;
    bool               full_refresh_after_sr;
    uint32_t           read_pipe;
    uint32_t           chip0_addr;
    uint32_t           chip1_addr;
    uint32_t           chip0_mem_size;
    uint32_t           chip1_mem_size;
} sdram_cfg_t;

typedef struct {
    sdram_cas_t cas_latency;
    uint32_t    ras_min_delay;
    uint32_t    rcd_delay;
    uint32_t    rp_delay;
    uint32_t    write_recovery;
    uint32_t    rcar_time;
    uint32_t    xsr_delay;
    uint32_t    rc_time;
    uint32_t    init_delay;
    uint32_t    init_ref_count;
    uint32_t    refresh_cycle;
} sdram_timing_cfg_t;

/**
 * @brief  Reset SDRAM peripheral to its default state.
 */
void sdram_deinit(void);
/**
 * @brief  Fill SDRAM configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void sdram_cfg_default(sdram_cfg_t *cfg);
/**
 * @brief  Initialize SDRAM peripheral according to cfg.
 * @param  cfg  Pointer to the module configuration structure.
 */
void sdram_init(const sdram_cfg_t *cfg);
/**
 * @brief  Fill SDRAM configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void sdram_timing_cfg_default(sdram_timing_cfg_t *cfg);
/**
 * @brief  Configure SDRAM timing.
 * @param  cfg  Pointer to the module configuration structure.
 */
void sdram_timing_config(const sdram_timing_cfg_t *cfg);

/**
 * @brief  Set SDRAM chip select.
 * @param  chip_idx  SDRAM chip select index (0 or 1).
 * @param  base_addr  64 KB aligned SDRAM base address (0x60000000..0x67FF0000).
 */
void sdram_chip_select_set(uint32_t chip_idx, uint32_t base_addr);
/**
 * @brief  SDRAM command send operation.
 * @param  cmd  Parameter cmd.
 */
void sdram_command_send(sdram_cmd_t cmd);
/**
 * @brief  Check whether the specified SDRAM status flag is set.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool sdram_flag_get(sdram_flag_mask_t flag);

/**
 * @brief  Set SDRAM clock div.
 * @param  div  Parameter div.
 */
void sdram_clock_div_set(sdram_clk_div_t div);
/**
 * @brief  Enable SDRAM cache.
 */
void sdram_cache_enable(void);
/**
 * @brief  Disable SDRAM cache.
 */
void sdram_cache_disable(void);
/**
 * @brief  Enable SDRAM clock reverse.
 */
void sdram_clock_reverse_enable(void);
/**
 * @brief  Disable SDRAM clock reverse.
 */
void sdram_clock_reverse_disable(void);
/**
 * @brief  Set SDRAM clock delay.
 * @param  delay_val  Clock sample delay tap (0..0x3F).
 */
void sdram_clock_delay_set(uint8_t delay_val);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_SDRAM_H */
