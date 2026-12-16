/**
 * @file    mh242x_fsmc.c
 * @brief   Flexible Static Memory Controller (FSMC) NOR/SRAM driver implementation for MH242x series MCUs.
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

#include "mh242x_fsmc.h"

#define FSMC_BCR_MBKEN_MASK    MH_BIT(0U)
#define FSMC_BCR_MUXEN_MASK    MH_BIT(1U)
#define FSMC_BCR_FACCEN_MASK   MH_BIT(6U)
#define FSMC_BCR_BURSTEN_MASK  MH_BIT(8U)
#define FSMC_BCR_WREN_MASK     MH_BIT(12U)
#define FSMC_BCR_EXTMOD_MASK   MH_BIT(14U)
#define FSMC_BCR_CBURSTRW_MASK MH_BIT(19U)

static uint32_t fsmc_pack_timing(const fsmc_timing_cfg_t *t)
{
    return (t->addr_setup_time & 0x0FUL) |
           ((t->addr_hold_time & 0x0FUL) << 4U) |
           ((t->data_setup_time & 0xFFUL) << 8U) |
           ((t->bus_turnaround & 0x0FUL) << 16U) |
           ((t->clk_div & 0x0FUL) << 20U) |
           ((t->data_latency & 0x0FUL) << 24U) |
           (uint32_t)t->access_mode;
}

void fsmc_norsram_cfg_default(fsmc_norsram_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->bank          = FSMC_BANK1_NORSRAM1;
    cfg->data_addr_mux = false;
    cfg->mem_type      = FSMC_MEM_TYPE_SRAM;
    cfg->mem_width     = FSMC_DATA_WIDTH_16B;
    cfg->burst_enable  = false;
    cfg->write_enable  = true;
    cfg->extended_mode = false;
    cfg->write_burst   = false;
    cfg->read_timing   = NULL;
    cfg->write_timing  = NULL;
}

void fsmc_norsram_init(const fsmc_norsram_cfg_t *cfg)
{
    uint32_t bcr;
    uint32_t bank;

    if ((cfg == NULL) || (cfg->read_timing == NULL)) {
        return;
    }

    bank = (uint32_t)cfg->bank;
    bcr  = (cfg->data_addr_mux ? FSMC_BCR_MUXEN_MASK : 0UL) |
           (uint32_t)cfg->mem_type |
           (uint32_t)cfg->mem_width |
           (cfg->burst_enable ? FSMC_BCR_BURSTEN_MASK : 0UL) |
           (cfg->write_enable ? FSMC_BCR_WREN_MASK : 0UL) |
           (cfg->extended_mode ? FSMC_BCR_EXTMOD_MASK : 0UL) |
           (cfg->write_burst ? FSMC_BCR_CBURSTRW_MASK : 0UL);
    if (cfg->mem_type == FSMC_MEM_TYPE_NOR) {
        bcr |= FSMC_BCR_FACCEN_MASK;
    }

    FSMC_BANK1->btcr[bank]     = bcr;
    FSMC_BANK1->btcr[bank + 1U] = fsmc_pack_timing(cfg->read_timing);

    if (cfg->extended_mode && (cfg->write_timing != NULL)) {
        FSMC_BANK1E->bwtr[bank] = fsmc_pack_timing(cfg->write_timing);
    } else {
        FSMC_BANK1E->bwtr[bank] = 0x0FFFFFFFUL;
    }
}

void fsmc_norsram_enable(fsmc_norsram_bank_t bank)
{
    FSMC_BANK1->btcr[(uint32_t)bank] |= FSMC_BCR_MBKEN_MASK;
}

void fsmc_norsram_disable(fsmc_norsram_bank_t bank)
{
    FSMC_BANK1->btcr[(uint32_t)bank] &= ~FSMC_BCR_MBKEN_MASK;
}

#define FSMC_NORSRAM_BCR_RESET  (0x000030D0UL)
#define FSMC_NORSRAM_BTR_RESET  (0xFFFFFFFFUL)
#define FSMC_NORSRAM_BWTR_RESET (0x0FFFFFFFUL)

mh_status_t fsmc_norsram_deinit(fsmc_norsram_bank_t bank)
{
    uint32_t index = (uint32_t)bank;

    if ((index > FSMC_BANK1_NORSRAM4) || ((index & 1UL) != 0UL)) {
        return MH_ERR_PARAM;
    }

    FSMC_BANK1->btcr[index] = FSMC_NORSRAM_BCR_RESET;
    FSMC_BANK1->btcr[index + 1U] = FSMC_NORSRAM_BTR_RESET;
    FSMC_BANK1E->bwtr[index] = FSMC_NORSRAM_BWTR_RESET;
    return MH_OK;
}

#define FSMC_PCR_PWAITEN_MASK    MH_BIT(1U)
#define FSMC_PCR_PBKEN_MASK      MH_BIT(2U)
#define FSMC_PCR_PTYP_NAND_MASK  MH_BIT(3U)
#define FSMC_PCR_PWID_MASK       (0x3UL << 4U)
#define FSMC_PCR_ECCEN_MASK      MH_BIT(6U)
#define FSMC_PCR_TCLR_POS        (9U)
#define FSMC_PCR_TCLR_MASK       (0xFUL << FSMC_PCR_TCLR_POS)
#define FSMC_PCR_TAR_POS         (13U)
#define FSMC_PCR_TAR_MASK        (0xFUL << FSMC_PCR_TAR_POS)
#define FSMC_PCR_ECCPS_MASK      (0x7UL << 17U)
#define FSMC_PCR_NAND_RESET      (0x00000018UL)
#define FSMC_SR_RESET            (0x00000040UL)
#define FSMC_TIMING_RESET        (0xFCFCFCFCUL)
#define FSMC_IT_ALL_MASK         (FSMC_IT_RISING_EDGE | FSMC_IT_LEVEL | FSMC_IT_FALLING_EDGE)
#define FSMC_FLAG_CLEAR_MASK     (FSMC_FLAG_RISING_EDGE | FSMC_FLAG_LEVEL | FSMC_FLAG_FALLING_EDGE)

static uint32_t fsmc_pack_nand_timing(const fsmc_nand_pccard_timing_t *t)
{
    return (t->setup_time & 0xFFUL) |
           ((t->wait_setup_time & 0xFFUL) << 8U) |
           ((t->hold_setup_time & 0xFFUL) << 16U) |
           ((t->hiz_setup_time & 0xFFUL) << 24U);
}

static fsmc_bank2_3_reg_t *fsmc_nand_bank_get(fsmc_nand_pccard_bank_t bank)
{
    if (bank == FSMC_BANK2_NAND) {
        return FSMC_BANK2;
    }
    if (bank == FSMC_BANK3_NAND) {
        return FSMC_BANK3;
    }
    return NULL;
}

static __IO uint32_t *fsmc_sr_reg_get(fsmc_nand_pccard_bank_t bank)
{
    if (bank == FSMC_BANK2_NAND) {
        return &FSMC_BANK2->sr;
    }
    if (bank == FSMC_BANK3_NAND) {
        return &FSMC_BANK3->sr;
    }
    if (bank == FSMC_BANK4_PCCARD) {
        return &FSMC_BANK4->sr;
    }
    return NULL;
}

void fsmc_nand_deinit(fsmc_nand_pccard_bank_t bank)
{
    fsmc_bank2_3_reg_t *reg = fsmc_nand_bank_get(bank);

    if (reg != NULL) {
        reg->pcr  = FSMC_PCR_NAND_RESET;
        reg->sr   = FSMC_SR_RESET;
        reg->pmem = FSMC_TIMING_RESET;
        reg->patt = FSMC_TIMING_RESET;
    }
}

void fsmc_nand_cfg_default(fsmc_nand_cfg_t *cfg)
{
    if (cfg != NULL) {
        cfg->bank          = FSMC_BANK2_NAND;
        cfg->wait_feature  = false;
        cfg->mem_width     = FSMC_DATA_WIDTH_8B;
        cfg->ecc_enable    = false;
        cfg->ecc_page_size = FSMC_ECC_PAGE_256B;
        cfg->tclr_time     = 0UL;
        cfg->tar_time      = 0UL;
        cfg->common_timing = NULL;
        cfg->attrib_timing = NULL;
    }
}

void fsmc_nand_init(const fsmc_nand_cfg_t *cfg)
{
    fsmc_bank2_3_reg_t *reg;
    uint32_t pcr_mask;
    uint32_t pcr_val;

    if ((cfg == NULL) || (cfg->common_timing == NULL) || (cfg->attrib_timing == NULL)) {
        return;
    }
    reg = fsmc_nand_bank_get(cfg->bank);
    if (reg == NULL) {
        return;
    }

    pcr_mask = FSMC_PCR_PWAITEN_MASK | FSMC_PCR_PBKEN_MASK | FSMC_PCR_PTYP_NAND_MASK |
               FSMC_PCR_PWID_MASK | FSMC_PCR_ECCEN_MASK | FSMC_PCR_TCLR_MASK |
               FSMC_PCR_TAR_MASK | FSMC_PCR_ECCPS_MASK;
    pcr_val  = (cfg->wait_feature ? FSMC_PCR_PWAITEN_MASK : 0UL) |
               FSMC_PCR_PTYP_NAND_MASK |
               ((uint32_t)cfg->mem_width & FSMC_PCR_PWID_MASK) |
               (cfg->ecc_enable ? FSMC_PCR_ECCEN_MASK : 0UL) |
               ((uint32_t)cfg->ecc_page_size & FSMC_PCR_ECCPS_MASK) |
               MH_FIELD_PREP(FSMC_PCR_TCLR_MASK, FSMC_PCR_TCLR_POS, cfg->tclr_time) |
               MH_FIELD_PREP(FSMC_PCR_TAR_MASK, FSMC_PCR_TAR_POS, cfg->tar_time);

    MH_REG_MOD(reg->pcr, pcr_mask, pcr_val);
    reg->pmem = fsmc_pack_nand_timing(cfg->common_timing);
    reg->patt = fsmc_pack_nand_timing(cfg->attrib_timing);
}

void fsmc_nand_enable(fsmc_nand_pccard_bank_t bank)
{
    fsmc_bank2_3_reg_t *reg = fsmc_nand_bank_get(bank);

    if (reg != NULL) {
        MH_REG_SET(reg->pcr, FSMC_PCR_PBKEN_MASK);
    }
}

void fsmc_nand_disable(fsmc_nand_pccard_bank_t bank)
{
    fsmc_bank2_3_reg_t *reg = fsmc_nand_bank_get(bank);

    if (reg != NULL) {
        MH_REG_CLR(reg->pcr, FSMC_PCR_PBKEN_MASK);
    }
}

void fsmc_nand_ecc_enable(fsmc_nand_pccard_bank_t bank)
{
    fsmc_bank2_3_reg_t *reg = fsmc_nand_bank_get(bank);

    if (reg != NULL) {
        MH_REG_SET(reg->pcr, FSMC_PCR_ECCEN_MASK);
    }
}

void fsmc_nand_ecc_disable(fsmc_nand_pccard_bank_t bank)
{
    fsmc_bank2_3_reg_t *reg = fsmc_nand_bank_get(bank);

    if (reg != NULL) {
        MH_REG_CLR(reg->pcr, FSMC_PCR_ECCEN_MASK);
    }
}

uint32_t fsmc_nand_ecc_get(fsmc_nand_pccard_bank_t bank)
{
    fsmc_bank2_3_reg_t *reg = fsmc_nand_bank_get(bank);

    return (reg != NULL) ? reg->eccr : 0UL;
}

void fsmc_pccard_deinit(void)
{
    FSMC_BANK4->pcr  = FSMC_PCR_NAND_RESET;
    FSMC_BANK4->sr   = FSMC_SR_RESET;
    FSMC_BANK4->pmem = FSMC_TIMING_RESET;
    FSMC_BANK4->patt = FSMC_TIMING_RESET;
    FSMC_BANK4->pio  = FSMC_TIMING_RESET;
}

void fsmc_pccard_cfg_default(fsmc_pccard_cfg_t *cfg)
{
    if (cfg != NULL) {
        cfg->wait_feature  = false;
        cfg->tclr_time     = 0UL;
        cfg->tar_time      = 0UL;
        cfg->common_timing = NULL;
        cfg->attrib_timing = NULL;
        cfg->io_timing     = NULL;
    }
}

void fsmc_pccard_init(const fsmc_pccard_cfg_t *cfg)
{
    uint32_t pcr_mask;
    uint32_t pcr_val;

    if ((cfg == NULL) || (cfg->common_timing == NULL) ||
        (cfg->attrib_timing == NULL) || (cfg->io_timing == NULL)) {
        return;
    }

    pcr_mask = FSMC_PCR_PWAITEN_MASK | FSMC_PCR_PBKEN_MASK | FSMC_PCR_PTYP_NAND_MASK |
               FSMC_PCR_PWID_MASK | FSMC_PCR_ECCEN_MASK | FSMC_PCR_TCLR_MASK |
               FSMC_PCR_TAR_MASK | FSMC_PCR_ECCPS_MASK;
    pcr_val  = (cfg->wait_feature ? FSMC_PCR_PWAITEN_MASK : 0UL) |
               (uint32_t)FSMC_DATA_WIDTH_16B |
               MH_FIELD_PREP(FSMC_PCR_TCLR_MASK, FSMC_PCR_TCLR_POS, cfg->tclr_time) |
               MH_FIELD_PREP(FSMC_PCR_TAR_MASK, FSMC_PCR_TAR_POS, cfg->tar_time);

    MH_REG_MOD(FSMC_BANK4->pcr, pcr_mask, pcr_val);
    FSMC_BANK4->pmem = fsmc_pack_nand_timing(cfg->common_timing);
    FSMC_BANK4->patt = fsmc_pack_nand_timing(cfg->attrib_timing);
    FSMC_BANK4->pio  = fsmc_pack_nand_timing(cfg->io_timing);
}

void fsmc_pccard_enable(void)
{
    MH_REG_SET(FSMC_BANK4->pcr, FSMC_PCR_PBKEN_MASK);
}

void fsmc_pccard_disable(void)
{
    MH_REG_CLR(FSMC_BANK4->pcr, FSMC_PCR_PBKEN_MASK);
}

void fsmc_it_enable(fsmc_nand_pccard_bank_t bank, fsmc_it_mask_t it)
{
    __IO uint32_t *sr = fsmc_sr_reg_get(bank);

    if (sr != NULL) {
        MH_REG_SET(*sr, it & FSMC_IT_ALL_MASK);
    }
}

void fsmc_it_disable(fsmc_nand_pccard_bank_t bank, fsmc_it_mask_t it)
{
    __IO uint32_t *sr = fsmc_sr_reg_get(bank);

    if (sr != NULL) {
        MH_REG_CLR(*sr, it & FSMC_IT_ALL_MASK);
    }
}

bool fsmc_flag_get(fsmc_nand_pccard_bank_t bank, fsmc_flag_mask_t flag)
{
    __IO uint32_t *sr = fsmc_sr_reg_get(bank);

    return (sr != NULL) && ((*sr & flag) != 0UL);
}

void fsmc_flag_clear(fsmc_nand_pccard_bank_t bank, fsmc_flag_mask_t flag)
{
    __IO uint32_t *sr = fsmc_sr_reg_get(bank);

    if (sr != NULL) {
        MH_REG_CLR(*sr, flag & FSMC_FLAG_CLEAR_MASK);
    }
}

bool fsmc_it_flag_get(fsmc_nand_pccard_bank_t bank, fsmc_it_mask_t it)
{
    __IO uint32_t *sr = fsmc_sr_reg_get(bank);
    uint32_t val;
    uint32_t masked;

    if (sr == NULL) {
        return false;
    }

    val    = *sr;
    masked = it & FSMC_IT_ALL_MASK;
    return ((val & masked) != 0UL) && ((val & (masked >> 3U)) != 0UL);
}

void fsmc_it_flag_clear(fsmc_nand_pccard_bank_t bank, fsmc_it_mask_t it)
{
    __IO uint32_t *sr = fsmc_sr_reg_get(bank);

    if (sr != NULL) {
        MH_REG_CLR(*sr, (it & FSMC_IT_ALL_MASK) >> 3U);
    }
}
