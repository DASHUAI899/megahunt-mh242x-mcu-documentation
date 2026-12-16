/**
 * @file    mh242x_sdram.c
 * @brief   SDRAM controller driver implementation for MH242x series MCUs.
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

#include "mh242x_sdram.h"
#include "mh242x_rcc.h"

#define SDRAM_RCC_CR2_RESET_MASK     (0x7F80FC00UL)
#define SDRAM_RCC_CR3_RESET_MASK     (MH_BIT(9U) | MH_BIT(17U) | MH_BIT(27U) | MH_BIT(28U))
#define SDRAM_RCC_CR3_CLKDIV_MASK    (0x3UL << 27U)
#define SDRAM_RCC_CR2_CACHE_BYPASS   MH_BIT(26U)
#define SDRAM_RCC_CR2_CLK_REVERSE    (MH_BIT(24U) | MH_BIT(30U))
#define SDRAM_RCC_CR2_CLK_DELAY_POS  (10U)
#define SDRAM_RCC_CR2_CLK_DELAY_MASK (0x3FUL << SDRAM_RCC_CR2_CLK_DELAY_POS)
#define SDRAM_STMG0R_XSR_LOW_MASK    (0x0FUL << SDRAM_STMG0R_XSR_LOW_POS)
#define SDRAM_STMG0R_XSR_HIGH_MASK   (0x1FUL << SDRAM_STMG0R_XSR_HIGH_POS)
#define SDRAM_STMG0R_XSR_HIGH_SHIFT  (4U)
#define SDRAM_CS_ADDR_ALIGN_MASK     (~0xFFFFUL)

void sdram_deinit(void)
{
    MH_REG_CLR(RCC->cr2, SDRAM_RCC_CR2_RESET_MASK);
    MH_REG_CLR(RCC->cr3, SDRAM_RCC_CR3_RESET_MASK);
    rcc_ahb4_reset_enable(RCC_AHB4_SDRAM);
    rcc_ahb4_reset_disable(RCC_AHB4_SDRAM);
}

void sdram_cfg_default(sdram_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    cfg->data_width             = SDRAM_DATA_WIDTH_16BIT;
    cfg->bank_bits              = SDRAM_BANK_BITS_2;
    cfg->col_bits               = SDRAM_COL_BITS_9;
    cfg->row_bits               = SDRAM_ROW_BITS_13;
    cfg->precharge              = SDRAM_PRECHARGE_IMMEDIATE;
    cfg->full_refresh_before_sr = false;
    cfg->full_refresh_after_sr  = false;
    cfg->read_pipe              = 0U;
    cfg->chip0_addr             = 0x60000000UL;
    cfg->chip1_addr             = 0x64000000UL;
    cfg->chip0_mem_size         = 0U;
    cfg->chip1_mem_size         = 0U;
}

void sdram_init(const sdram_cfg_t *cfg)
{
    uint32_t sconr;
    uint32_t sctlr;

    if (cfg == NULL) {
        return;
    }

    sconr = SDRAM->sconr;
    sconr &= ~(SDRAM_SCONR_DATA_WIDTH_MASK | SDRAM_SCONR_BANK_WIDTH_MASK |
               SDRAM_SCONR_COL_WIDTH_MASK | SDRAM_SCONR_ROW_WIDTH_MASK);
    sconr |= ((uint32_t)cfg->data_width | (uint32_t)cfg->bank_bits |
              (uint32_t)cfg->col_bits | (uint32_t)cfg->row_bits);

    sctlr = SDRAM->sctlr;
    sctlr &= ~(SDRAM_SCTLR_PRECHARGE_ALG | SDRAM_SCTLR_FULL_REF_BEFORE_SR |
               SDRAM_SCTLR_FULL_REF_AFTER_SR | SDRAM_SCTLR_READ_PIPE_MASK);
    sctlr |= (uint32_t)cfg->precharge;
    if (cfg->full_refresh_before_sr) {
        sctlr |= SDRAM_SCTLR_FULL_REF_BEFORE_SR;
    }
    if (cfg->full_refresh_after_sr) {
        sctlr |= SDRAM_SCTLR_FULL_REF_AFTER_SR;
    }
    sctlr |= MH_FIELD_PREP(SDRAM_SCTLR_READ_PIPE_MASK, SDRAM_SCTLR_READ_PIPE_POS, cfg->read_pipe);

    SDRAM->sconr      = sconr;
    SDRAM->sctlr      = sctlr;
    SDRAM->scslr0_low = cfg->chip0_addr;
    SDRAM->scslr1_low = cfg->chip1_addr;
    SDRAM->smskr0     = cfg->chip0_mem_size;
    SDRAM->smskr1     = cfg->chip1_mem_size;
}

void sdram_timing_cfg_default(sdram_timing_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    cfg->cas_latency    = SDRAM_CAS_3CLK;
    cfg->ras_min_delay  = 4U;
    cfg->rcd_delay      = 2U;
    cfg->rp_delay       = 2U;
    cfg->write_recovery = 2U;
    cfg->rcar_time      = 7U;
    cfg->xsr_delay      = 8U;
    cfg->rc_time        = 7U;
    cfg->init_delay     = 100U;
    cfg->init_ref_count = 8U;
    cfg->refresh_cycle  = 0x0600U;
}

void sdram_timing_config(const sdram_timing_cfg_t *cfg)
{
    uint32_t stmg0r;
    uint32_t stmg1r;

    if (cfg == NULL) {
        return;
    }

    stmg0r = SDRAM->stmg0r;
    stmg0r &= ~(SDRAM_STMG0R_CAS_LATE_MASK | SDRAM_STMG0R_RAS_MIN_MASK |
                SDRAM_STMG0R_RCD_MASK | SDRAM_STMG0R_RP_MASK |
                SDRAM_STMG0R_WR_MASK | SDRAM_STMG0R_RCAR_MASK |
                SDRAM_STMG0R_XSR_MASK | SDRAM_STMG0R_RC_MASK);
    stmg0r |= ((uint32_t)cfg->cas_latency |
               MH_FIELD_PREP(SDRAM_STMG0R_RAS_MIN_MASK, SDRAM_STMG0R_RAS_MIN_POS, cfg->ras_min_delay) |
               MH_FIELD_PREP(SDRAM_STMG0R_RCD_MASK, SDRAM_STMG0R_RCD_POS, cfg->rcd_delay) |
               MH_FIELD_PREP(SDRAM_STMG0R_RP_MASK, SDRAM_STMG0R_RP_POS, cfg->rp_delay) |
               MH_FIELD_PREP(SDRAM_STMG0R_WR_MASK, SDRAM_STMG0R_WR_POS, cfg->write_recovery) |
               MH_FIELD_PREP(SDRAM_STMG0R_RCAR_MASK, SDRAM_STMG0R_RCAR_POS, cfg->rcar_time) |
               MH_FIELD_PREP(SDRAM_STMG0R_XSR_LOW_MASK, SDRAM_STMG0R_XSR_LOW_POS, cfg->xsr_delay) |
               MH_FIELD_PREP(SDRAM_STMG0R_XSR_HIGH_MASK, SDRAM_STMG0R_XSR_HIGH_POS,
                             cfg->xsr_delay >> SDRAM_STMG0R_XSR_HIGH_SHIFT) |
               MH_FIELD_PREP(SDRAM_STMG0R_RC_MASK, SDRAM_STMG0R_RC_POS, cfg->rc_time));

    stmg1r = SDRAM->stmg1r;
    stmg1r &= ~(SDRAM_STMG1R_INIT_MASK | SDRAM_STMG1R_INIT_REF_MASK);
    stmg1r |= ((cfg->init_delay & SDRAM_STMG1R_INIT_MASK) |
               MH_FIELD_PREP(SDRAM_STMG1R_INIT_REF_MASK, SDRAM_STMG1R_INIT_REF_POS, cfg->init_ref_count));

    MH_REG_MOD(SDRAM->srefr, SDRAM_SREFR_REF_MASK, cfg->refresh_cycle & SDRAM_SREFR_REF_MASK);
    SDRAM->stmg0r = stmg0r;
    SDRAM->stmg1r = stmg1r;
}

void sdram_chip_select_set(uint32_t chip_idx, uint32_t base_addr)
{
    uint32_t aligned = base_addr & SDRAM_CS_ADDR_ALIGN_MASK;

    if (chip_idx == 0U) {
        SDRAM->scslr0_low = aligned;
    } else {
        SDRAM->scslr1_low = aligned;
    }
}

void sdram_command_send(sdram_cmd_t cmd)
{
    switch (cmd) {
    case SDRAM_CMD_INITIALIZE:
        MH_REG_SET(SDRAM->sctlr, SDRAM_SCTLR_INITIALIZE);
        break;
    case SDRAM_CMD_ENTER_SELF_REF:
        MH_REG_SET(SDRAM->sctlr, SDRAM_SCTLR_SELF_REFRESH);
        break;
    case SDRAM_CMD_EXIT_SELF_REF:
        MH_REG_CLR(SDRAM->sctlr, SDRAM_SCTLR_SELF_REFRESH);
        break;
    case SDRAM_CMD_ENTER_POWER_DOWN:
        MH_REG_SET(SDRAM->sctlr, SDRAM_SCTLR_POWER_DOWN);
        break;
    case SDRAM_CMD_EXIT_POWER_DOWN:
        MH_REG_CLR(SDRAM->sctlr, SDRAM_SCTLR_POWER_DOWN);
        break;
    default:
        break;
    }
}

bool sdram_flag_get(uint32_t flag)
{
    return ((SDRAM->sctlr & flag) != 0UL);
}

void sdram_clock_div_set(sdram_clk_div_t div)
{
    MH_REG_MOD(RCC->cr3, SDRAM_RCC_CR3_CLKDIV_MASK, (uint32_t)div);
}

void sdram_cache_enable(void)
{
    MH_REG_CLR(RCC->cr2, SDRAM_RCC_CR2_CACHE_BYPASS);
}

void sdram_cache_disable(void)
{
    MH_REG_SET(RCC->cr2, SDRAM_RCC_CR2_CACHE_BYPASS);
}

void sdram_clock_reverse_enable(void)
{
    MH_REG_SET(RCC->cr2, SDRAM_RCC_CR2_CLK_REVERSE);
}

void sdram_clock_reverse_disable(void)
{
    MH_REG_CLR(RCC->cr2, SDRAM_RCC_CR2_CLK_REVERSE);
}

void sdram_clock_delay_set(uint8_t delay_val)
{
    MH_REG_MOD(RCC->cr2, SDRAM_RCC_CR2_CLK_DELAY_MASK,
               MH_FIELD_PREP(SDRAM_RCC_CR2_CLK_DELAY_MASK, SDRAM_RCC_CR2_CLK_DELAY_POS, delay_val));
}
