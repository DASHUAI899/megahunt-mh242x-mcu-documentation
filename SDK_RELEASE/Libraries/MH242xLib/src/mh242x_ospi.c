/**
 * @file    mh242x_ospi.c
 * @brief   Octal-SPI (OSPI) driver implementation for MH242x series MCUs.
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

#include "mh242x_ospi.h"
#include "mh242x_rcc.h"

#define OSPI_CR0_HYPER_BUS_EN        (0x00000008UL)
#define OSPI_CR0_HALF_WORD_ADDR_EN   (0x00000010UL)
#define OSPI_CR0_CS_LOW_LIMIT_EN     (0x00000020UL)
#define OSPI_CR0_SINGLE_MEM_RD       (0x00000080UL)
#define OSPI_CR0_HYPER_BUS_TRWR      (0x07F80000UL)
#define OSPI_CR0_BOUNDARY_MASK       (0xF8000000UL)

#define OSPI_CR1_CMD2_MASK           (0x000000FFUL)
#define OSPI_CR1_RMAP_WR_CMD_MASK    (0x01FE0000UL)
#define OSPI_CR1_PSRAM_WR_ODD        (0x08000000UL)
#define OSPI_CR1_REMAP_WR_EN         (0x10000000UL)
#define OSPI_CR1_PRE_DATA            (0x20000000UL)
#define OSPI_CR1_DQS_EN              (0x40000000UL)
#define OSPI_CR1_OCT_LINE_EN         (0x80000000UL)

void ospi_deinit(void)
{
    rcc_ahb3_reset_enable(RCC_AHB3_OSPI);
    rcc_ahb3_reset_disable(RCC_AHB3_OSPI);
}

void ospi_cfg_default(ospi_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->sample_shift = OSPI_SSHIFT_NONE;
    cfg->prescaler    = 0UL;
    cfg->clock_mode   = OSPI_CKMODE_0;
    cfg->cs_high_time = OSPI_CSHT_1CYCLE;
    cfg->flash_size   = 0UL;
    cfg->flash_select = OSPI_FSELECT_1;
    cfg->dual_flash   = OSPI_DFLASH_DISABLE;
}

void ospi_init(const ospi_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    MH_REG_MOD(OSPI->cr, (0xFFUL << 24U) | MH_BIT(7U) | MH_BIT(6U) | MH_BIT(4U),
               ((cfg->prescaler & 0xFFUL) << 24U) | (cfg->flash_select & MH_BIT(7U)) |
               (cfg->dual_flash & MH_BIT(6U)) | (cfg->sample_shift & MH_BIT(4U)));
    MH_REG_MOD(OSPI->dcr, (0x1FUL << 16U) | (0x07UL << 8U) | MH_BIT(0U),
               ((cfg->flash_size & 0x1FUL) << 16U) | (cfg->cs_high_time & (0x07UL << 8U)) |
               (cfg->clock_mode & MH_BIT(0U)));
}

void ospi_cmd_cfg_default(ospi_cmd_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->fmode        = OSPI_FMODE_INDIRECT_WRITE;
    cfg->ddr_mode     = OSPI_DDR_DISABLE;
    cfg->dhhc         = OSPI_DHHC_DISABLE;
    cfg->sioo_mode    = OSPI_SIOO_DISABLE;
    cfg->dmode        = OSPI_DMODE_NONE;
    cfg->dummy_cycles = 0UL;
    cfg->ab_size      = OSPI_ABSIZE_8BIT;
    cfg->ab_mode      = OSPI_ABMODE_NONE;
    cfg->ad_size      = OSPI_ADSIZE_8BIT;
    cfg->ad_mode      = OSPI_ADMODE_NONE;
    cfg->imode        = OSPI_IMODE_NONE;
    cfg->instruction  = 0UL;
}

static uint32_t ospi_pack_ccr(const ospi_cmd_cfg_t *cfg, uint32_t fmode)
{
    return fmode | cfg->ddr_mode | cfg->dhhc | cfg->sioo_mode | cfg->dmode |
           ((cfg->dummy_cycles & 0x1FUL) << 18U) | cfg->ab_size | cfg->ab_mode |
           cfg->ad_size | cfg->ad_mode | cfg->imode | (cfg->instruction & 0xFFUL);
}

void ospi_cmd_config(const ospi_cmd_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    OSPI->ccr = ospi_pack_ccr(cfg, cfg->fmode);
}

void ospi_write_cmd_config(const ospi_cmd_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    OSPI->wr_ccr = ospi_pack_ccr(cfg, OSPI_FMODE_INDIRECT_WRITE);
}

void ospi_enable(void)
{
    MH_REG_SET(OSPI->cr, MH_BIT(0U));
}

void ospi_disable(void)
{
    MH_REG_CLR(OSPI->cr, MH_BIT(0U));
}

void ospi_abort(void)
{
    MH_REG_SET(OSPI->cr, MH_BIT(1U));
}

void ospi_fifo_threshold_set(uint32_t threshold)
{
    MH_REG_MOD(OSPI->cr, 0x3FUL << 8U, (threshold & 0x3FUL) << 8U);
}

void ospi_data_length_set(uint32_t length)
{
    OSPI->dlr = length;
}

void ospi_address_set(uint32_t addr)
{
    OSPI->ar = addr;
}

void ospi_alternate_bytes_set(uint32_t alt_bytes)
{
    OSPI->abr = alt_bytes;
}

void ospi_auto_polling_config(uint32_t match, uint32_t mask, uint32_t match_mode)
{
    OSPI->psmar = match;
    OSPI->psmkr = mask;
    MH_REG_MOD(OSPI->cr, MH_BIT(23U), match_mode & MH_BIT(23U));
}

void ospi_auto_polling_interval_set(uint32_t interval)
{
    OSPI->pir = interval & 0xFFFFUL;
}

void ospi_auto_polling_stop_enable(void)
{
    MH_REG_SET(OSPI->cr, MH_BIT(22U));
}

void ospi_auto_polling_stop_disable(void)
{
    MH_REG_CLR(OSPI->cr, MH_BIT(22U));
}

void ospi_timeout_counter_enable(void)
{
    MH_REG_SET(OSPI->cr, MH_BIT(3U));
}

void ospi_timeout_counter_disable(void)
{
    MH_REG_CLR(OSPI->cr, MH_BIT(3U));
}

void ospi_timeout_period_set(uint32_t timeout)
{
    OSPI->lptr = timeout & 0xFFFFUL;
}

void ospi_send_u8(uint8_t data)
{
    *(__IO uint8_t *)(&OSPI->dr) = data;
}

void ospi_send_u16(uint16_t data)
{
    *(__IO uint16_t *)(&OSPI->dr) = data;
}

void ospi_send_u32(uint32_t data)
{
    OSPI->dr = data;
}

uint8_t ospi_recv_u8(void)
{
    return *(__IO uint8_t *)(&OSPI->dr);
}

uint16_t ospi_recv_u16(void)
{
    return *(__IO uint16_t *)(&OSPI->dr);
}

uint32_t ospi_recv_u32(void)
{
    return OSPI->dr;
}

void ospi_dma_enable(void)
{
    MH_REG_SET(OSPI->cr, MH_BIT(2U));
}

void ospi_dma_disable(void)
{
    MH_REG_CLR(OSPI->cr, MH_BIT(2U));
}

bool ospi_flag_get(uint32_t flag)
{
    return (OSPI->sr & flag) != 0UL;
}

void ospi_flag_clear(uint32_t flag)
{
    OSPI->fcr = flag & 0x1BUL;
}

uint32_t ospi_fifo_level_get(void)
{
    return (OSPI->sr >> 8U) & 0x7FUL;
}

void ospi_octal_enable(void)
{
    MH_REG_SET(OSPI->cr1, OSPI_CR1_OCT_LINE_EN);
}

void ospi_octal_disable(void)
{
    MH_REG_CLR(OSPI->cr1, OSPI_CR1_OCT_LINE_EN);
}

void ospi_dqs_enable(void)
{
    MH_REG_SET(OSPI->cr1, OSPI_CR1_DQS_EN);
}

void ospi_dqs_disable(void)
{
    MH_REG_CLR(OSPI->cr1, OSPI_CR1_DQS_EN);
}

void ospi_pre_drive_enable(void)
{
    MH_REG_CLR(OSPI->cr1, OSPI_CR1_PRE_DATA);
}

void ospi_pre_drive_disable(void)
{
    MH_REG_SET(OSPI->cr1, OSPI_CR1_PRE_DATA);
}

void ospi_mmw_enable(void)
{
    MH_REG_SET(OSPI->cr1, OSPI_CR1_REMAP_WR_EN);
}

void ospi_mmw_disable(void)
{
    MH_REG_CLR(OSPI->cr1, OSPI_CR1_REMAP_WR_EN);
}

void ospi_dm_enable(void)
{
    MH_REG_SET(OSPI->cr1, OSPI_CR1_PSRAM_WR_ODD);
}

void ospi_dm_disable(void)
{
    MH_REG_CLR(OSPI->cr1, OSPI_CR1_PSRAM_WR_ODD);
}

void ospi_cmd2_set(uint8_t cmd)
{
    MH_REG_MOD(OSPI->cr1, OSPI_CR1_CMD2_MASK, (uint32_t)cmd);
}

void ospi_rmap_wr_cmd_set(uint8_t cmd)
{
    MH_REG_MOD(OSPI->cr1, OSPI_CR1_RMAP_WR_CMD_MASK, ((uint32_t)cmd << 17U) & OSPI_CR1_RMAP_WR_CMD_MASK);
}

void ospi_boundary_set(uint32_t boundary)
{
    MH_REG_MOD(OSPI->cr0, OSPI_CR0_BOUNDARY_MASK, boundary & OSPI_CR0_BOUNDARY_MASK);
}

void ospi_mmap_timeout_mode_set(uint32_t mode)
{
    if (mode == OSPI_MMAP_TIMEOUT_CS_LOW) {
        MH_REG_MOD(OSPI->cr0, OSPI_CR0_SINGLE_MEM_RD, OSPI_CR0_CS_LOW_LIMIT_EN);
    } else if (mode == OSPI_MMAP_TIMEOUT_SINGLE) {
        MH_REG_MOD(OSPI->cr0, OSPI_CR0_CS_LOW_LIMIT_EN, OSPI_CR0_SINGLE_MEM_RD);
    } else {
        MH_REG_CLR(OSPI->cr0, OSPI_CR0_CS_LOW_LIMIT_EN | OSPI_CR0_SINGLE_MEM_RD);
    }
}

void ospi_hyperbus_enable(void)
{
    MH_REG_SET(OSPI->cr0, OSPI_CR0_HYPER_BUS_EN | OSPI_CR0_HALF_WORD_ADDR_EN);
}

void ospi_hyperbus_disable(void)
{
    MH_REG_CLR(OSPI->cr0, OSPI_CR0_HYPER_BUS_EN | OSPI_CR0_HALF_WORD_ADDR_EN);
}

void ospi_hyperbus_trwr_set(uint8_t count)
{
    MH_REG_MOD(OSPI->cr0, OSPI_CR0_HYPER_BUS_TRWR, ((uint32_t)count << 19U) & OSPI_CR0_HYPER_BUS_TRWR);
}

#define OSPI_IT_SHIFT (16U)
#define OSPI_IT_SOURCE_MASK (OSPI_FLAG_TE | OSPI_FLAG_TC | OSPI_FLAG_FT | OSPI_FLAG_SM | OSPI_FLAG_TO)

void ospi_it_enable(ospi_flag_mask_t sources)
{
    MH_REG_SET(OSPI->cr, (sources & OSPI_IT_SOURCE_MASK) << OSPI_IT_SHIFT);
}

void ospi_it_disable(ospi_flag_mask_t sources)
{
    MH_REG_CLR(OSPI->cr, (sources & OSPI_IT_SOURCE_MASK) << OSPI_IT_SHIFT);
}

bool ospi_it_flag_get(ospi_flag_mask_t sources)
{
    uint32_t enabled = (OSPI->cr >> OSPI_IT_SHIFT) & OSPI_IT_SOURCE_MASK;

    return (OSPI->sr & sources & enabled) != 0UL;
}

#define OSPI_CR1_CRYPT_EN_MASK MH_BIT(25U)
#define OSPI_CCR_FMODE_MASK    (0x3UL << 26U)

void ospi_crypt_enable(void)
{
    MH_REG_SET(OSPI->cr1, OSPI_CR1_CRYPT_EN_MASK);
}

void ospi_crypt_disable(void)
{
    MH_REG_CLR(OSPI->cr1, OSPI_CR1_CRYPT_EN_MASK);
}

uint32_t ospi_fmode_get(void)
{
    return OSPI->ccr & OSPI_CCR_FMODE_MASK;
}

void ospi_dual_flash_enable(void)
{
    MH_REG_SET(OSPI->cr, OSPI_CR_DFM_MASK);
}

void ospi_dual_flash_disable(void)
{
    MH_REG_CLR(OSPI->cr, OSPI_CR_DFM_MASK);
}
