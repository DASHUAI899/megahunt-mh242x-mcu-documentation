/**
 * @file    mh242x_qspi.c
 * @brief   Quad-SPI (QUADSPI) driver implementation for MH242x series MCUs.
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

#include "mh242x_qspi.h"
#include "mh242x_rcc.h"

void qspi_deinit(void)
{
    rcc_ahb3_reset_enable(RCC_AHB3_QSPI);
    rcc_ahb3_reset_disable(RCC_AHB3_QSPI);
}

void qspi_cfg_default(qspi_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->sample_shift = QSPI_SSHIFT_NONE;
    cfg->prescaler    = 0UL;
    cfg->clock_mode   = QSPI_CKMODE_0;
    cfg->cs_high_time = QSPI_CSHT_1CYCLE;
    cfg->flash_size   = 0UL;
}

void qspi_init(const qspi_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    MH_REG_MOD(QUADSPI->cr, (0xFFUL << 24U) | MH_BIT(4U),
               ((cfg->prescaler & 0xFFUL) << 24U) | (cfg->sample_shift & MH_BIT(4U)));
    MH_REG_MOD(QUADSPI->dcr, (0x1FUL << 16U) | (0x07UL << 8U) | MH_BIT(0U),
               ((cfg->flash_size & 0x1FUL) << 16U) | (cfg->cs_high_time & (0x07UL << 8U)) |
               (cfg->clock_mode & MH_BIT(0U)));
}

void qspi_cmd_cfg_default(qspi_cmd_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->fmode        = QSPI_FMODE_INDIRECT_WRITE;
    cfg->ddr_mode     = QSPI_DDR_DISABLE;
    cfg->dhhc         = QSPI_DHHC_DISABLE;
    cfg->sioo_mode    = QSPI_SIOO_DISABLE;
    cfg->dmode        = QSPI_DMODE_NONE;
    cfg->dummy_cycles = 0UL;
    cfg->ab_size      = QSPI_ABSIZE_8BIT;
    cfg->ab_mode      = QSPI_ABMODE_NONE;
    cfg->ad_size      = QSPI_ADSIZE_8BIT;
    cfg->ad_mode      = QSPI_ADMODE_NONE;
    cfg->imode        = QSPI_IMODE_NONE;
    cfg->instruction  = 0UL;
}

void qspi_cmd_config(const qspi_cmd_cfg_t *cfg)
{
    uint32_t ccr;

    if (cfg == NULL) {
        return;
    }
    ccr = cfg->fmode | cfg->ddr_mode | cfg->dhhc | cfg->sioo_mode | cfg->dmode |
          ((cfg->dummy_cycles & 0x1FUL) << 18U) | cfg->ab_size | cfg->ab_mode |
          cfg->ad_size | cfg->ad_mode | cfg->imode | (cfg->instruction & 0xFFUL);
    QUADSPI->ccr = ccr;
}

void qspi_write_cmd_config(const qspi_cmd_cfg_t *cfg)
{
    uint32_t ccr;

    if (cfg == NULL) {
        return;
    }
    ccr = QSPI_FMODE_INDIRECT_WRITE | cfg->ddr_mode | cfg->dhhc | cfg->sioo_mode | cfg->dmode |
          ((cfg->dummy_cycles & 0x1FUL) << 18U) | cfg->ab_size | cfg->ab_mode |
          cfg->ad_size | cfg->ad_mode | cfg->imode | (cfg->instruction & 0xFFUL);
    QUADSPI->wr_ccr = ccr;
}

void qspi_mmw_enable(void)
{
    MH_REG_SET(QUADSPI->cr1, 0x10000000UL);
}

void qspi_mmw_disable(void)
{
    MH_REG_CLR(QUADSPI->cr1, 0x10000000UL);
}

void qspi_enable(void)
{
    MH_REG_SET(QUADSPI->cr, MH_BIT(0U));
}

void qspi_disable(void)
{
    MH_REG_CLR(QUADSPI->cr, MH_BIT(0U));
}

void qspi_abort(void)
{
    MH_REG_SET(QUADSPI->cr, MH_BIT(1U));
}

void qspi_fifo_threshold_set(uint32_t threshold)
{
    MH_REG_MOD(QUADSPI->cr, 0x1FUL << 8U, (threshold & 0x1FUL) << 8U);
}

void qspi_data_length_set(uint32_t length)
{
    QUADSPI->dlr = length;
}

void qspi_address_set(uint32_t addr)
{
    QUADSPI->ar = addr;
}

void qspi_alternate_bytes_set(uint32_t alt_bytes)
{
    QUADSPI->abr = alt_bytes;
}

void qspi_auto_polling_config(uint32_t match, uint32_t mask, uint32_t match_mode)
{
    QUADSPI->psmar = match;
    QUADSPI->psmkr = mask;
    MH_REG_MOD(QUADSPI->cr, MH_BIT(23U), match_mode & MH_BIT(23U));
}

void qspi_auto_polling_interval_set(uint32_t interval)
{
    QUADSPI->pir = interval & 0xFFFFUL;
}

void qspi_auto_polling_stop_enable(void)
{
    MH_REG_SET(QUADSPI->cr, MH_BIT(22U));
}

void qspi_auto_polling_stop_disable(void)
{
    MH_REG_CLR(QUADSPI->cr, MH_BIT(22U));
}

void qspi_timeout_counter_enable(void)
{
    MH_REG_SET(QUADSPI->cr, MH_BIT(3U));
}

void qspi_timeout_counter_disable(void)
{
    MH_REG_CLR(QUADSPI->cr, MH_BIT(3U));
}

void qspi_timeout_period_set(uint32_t timeout)
{
    QUADSPI->lptr = timeout & 0xFFFFUL;
}

void qspi_send_u8(uint8_t data)
{
    *(__IO uint8_t *)(&QUADSPI->dr) = data;
}

void qspi_send_u16(uint16_t data)
{
    *(__IO uint16_t *)(&QUADSPI->dr) = data;
}

void qspi_send_u32(uint32_t data)
{
    QUADSPI->dr = data;
}

uint8_t qspi_recv_u8(void)
{
    return *(__IO uint8_t *)(&QUADSPI->dr);
}

uint16_t qspi_recv_u16(void)
{
    return *(__IO uint16_t *)(&QUADSPI->dr);
}

uint32_t qspi_recv_u32(void)
{
    return QUADSPI->dr;
}

void qspi_dma_enable(void)
{
    MH_REG_SET(QUADSPI->cr, MH_BIT(2U));
}

void qspi_dma_disable(void)
{
    MH_REG_CLR(QUADSPI->cr, MH_BIT(2U));
}

bool qspi_flag_get(uint32_t flag)
{
    return (QUADSPI->sr & flag) != 0UL;
}

void qspi_flag_clear(uint32_t flag)
{
    QUADSPI->fcr = flag & 0x1BUL;
}

uint32_t qspi_fifo_level_get(void)
{
    return (QUADSPI->sr >> 8U) & 0x7FUL;
}

#define QSPI_IT_SHIFT (16U)
#define QSPI_IT_SOURCE_MASK (QSPI_FLAG_TE | QSPI_FLAG_TC | QSPI_FLAG_FT | QSPI_FLAG_SM | QSPI_FLAG_TO)

void qspi_it_enable(qspi_flag_mask_t sources)
{
    MH_REG_SET(QUADSPI->cr, (sources & QSPI_IT_SOURCE_MASK) << QSPI_IT_SHIFT);
}

void qspi_it_disable(qspi_flag_mask_t sources)
{
    MH_REG_CLR(QUADSPI->cr, (sources & QSPI_IT_SOURCE_MASK) << QSPI_IT_SHIFT);
}

bool qspi_it_flag_get(qspi_flag_mask_t sources)
{
    uint32_t enabled = (QUADSPI->cr >> QSPI_IT_SHIFT) & QSPI_IT_SOURCE_MASK;

    return (QUADSPI->sr & sources & enabled) != 0UL;
}

#define QSPI_CR0_CS_LOW_LIMIT_MASK MH_BIT(5U)
#define QSPI_CR0_SINGLE_READ_MASK  MH_BIT(7U)
#define QSPI_CR0_BOUNDARY_POS      (27U)
#define QSPI_CR0_BOUNDARY_MASK     (0x1FUL << QSPI_CR0_BOUNDARY_POS)
#define QSPI_CR1_RMAP_WR_CMD_POS   (17U)
#define QSPI_CR1_RMAP_WR_CMD_MASK  (0xFFUL << QSPI_CR1_RMAP_WR_CMD_POS)

mh_status_t qspi_rmap_wr_cmd_set(uint8_t command)
{
    if (qspi_flag_get(QSPI_FLAG_BUSY)) {
        return MH_ERR_BUSY;
    }

    MH_REG_MOD(QUADSPI->cr1, QSPI_CR1_RMAP_WR_CMD_MASK,
               MH_FIELD_PREP(QSPI_CR1_RMAP_WR_CMD_MASK, QSPI_CR1_RMAP_WR_CMD_POS, command));
    return MH_OK;
}

mh_status_t qspi_boundary_set(qspi_boundary_t boundary)
{
    if ((boundary != QSPI_BOUNDARY_NONE) &&
        ((boundary < QSPI_BOUNDARY_8B) || (boundary > QSPI_BOUNDARY_1M))) {
        return MH_ERR_PARAM;
    }
    if (qspi_flag_get(QSPI_FLAG_BUSY)) {
        return MH_ERR_BUSY;
    }

    MH_REG_MOD(QUADSPI->cr0, QSPI_CR0_BOUNDARY_MASK,
               MH_FIELD_PREP(QSPI_CR0_BOUNDARY_MASK, QSPI_CR0_BOUNDARY_POS, boundary));
    return MH_OK;
}

mh_status_t qspi_mmap_timeout_mode_set(qspi_mmap_timeout_mode_t mode)
{
    uint32_t control;

    switch (mode) {
    case QSPI_MMAP_TIMEOUT_IDLE:
        control = 0UL;
        break;
    case QSPI_MMAP_TIMEOUT_CS_LOW:
        control = QSPI_CR0_CS_LOW_LIMIT_MASK;
        break;
    case QSPI_MMAP_TIMEOUT_SINGLE:
        control = QSPI_CR0_SINGLE_READ_MASK;
        break;
    default:
        return MH_ERR_PARAM;
    }
    if (qspi_flag_get(QSPI_FLAG_BUSY)) {
        return MH_ERR_BUSY;
    }

    MH_REG_MOD(QUADSPI->cr0, QSPI_CR0_CS_LOW_LIMIT_MASK | QSPI_CR0_SINGLE_READ_MASK, control);
    return MH_OK;
}

#define QSPI_CR1_CRYPT_EN_MASK MH_BIT(25U)
#define QSPI_CCR_FMODE_MASK    (0x3UL << 26U)

void qspi_crypt_enable(void)
{
    MH_REG_SET(QUADSPI->cr1, QSPI_CR1_CRYPT_EN_MASK);
}

void qspi_crypt_disable(void)
{
    MH_REG_CLR(QUADSPI->cr1, QSPI_CR1_CRYPT_EN_MASK);
}

uint32_t qspi_fmode_get(void)
{
    return QUADSPI->ccr & QSPI_CCR_FMODE_MASK;
}
