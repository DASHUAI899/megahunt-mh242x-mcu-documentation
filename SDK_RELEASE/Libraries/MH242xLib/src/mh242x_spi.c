/**
 * @file    mh242x_spi.c
 * @brief   SPI and I2S driver implementation for MH242x series MCUs.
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

#include "mh242x_spi.h"
#include "mh242x_rcc.h"

#define SPI_CR1_SPE_MASK        (0x0040U)
#define SPI_I2SCFGR_I2SE_MASK   (0x0400U)
#define SPI_I2SCFGR_I2SMOD_MASK (0x0800U)
#define SPI_I2SPR_MCKOE_MASK    (0x0200U)
#define SPI_I2SPR_ODD_MASK      (0x0100U)

void spi_deinit(spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi == SPI1) {
        rcc_apb2_reset_enable(RCC_APB2_SPI1);
        rcc_apb2_reset_disable(RCC_APB2_SPI1);
    } else if (spi == SPI2) {
        rcc_apb1_reset_enable(RCC_APB1_SPI2);
        rcc_apb1_reset_disable(RCC_APB1_SPI2);
    } else if (spi == SPI3) {
        rcc_apb1_reset_enable(RCC_APB1_SPI3);
        rcc_apb1_reset_disable(RCC_APB1_SPI3);
    } else if (spi == SPI4) {
        rcc_apb2_reset_enable(RCC_APB2_SPI4);
        rcc_apb2_reset_disable(RCC_APB2_SPI4);
    } else if (spi == SPI5) {
        rcc_apb2_reset_enable(RCC_APB2_SPI5);
        rcc_apb2_reset_disable(RCC_APB2_SPI5);
    } else if (spi == SPI6) {
        rcc_apb2_reset_enable(RCC_APB2_SPI6);
        rcc_apb2_reset_disable(RCC_APB2_SPI6);
    }
}

void spi_cfg_default(spi_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->direction = SPI_DIR_2LINES_FULLDUPLEX;
    cfg->mode      = SPI_MODE_SLAVE;
    cfg->data_size = SPI_DATA_8BIT;
    cfg->cpol      = SPI_CPOL_LOW;
    cfg->cpha      = SPI_CPHA_1EDGE;
    cfg->nss       = SPI_NSS_HARD;
    cfg->prescaler = SPI_PRESCALER_2;
    cfg->first_bit = SPI_FIRSTBIT_MSB;
    cfg->crc_poly  = 7U;
}

void spi_init(spi_reg_t *spi, const spi_cfg_t *cfg)
{
    uint16_t cr1;

    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if ((spi == NULL) || (cfg == NULL)) {
        return;
    }

    cr1 = (uint16_t)(spi->cr1 & 0x3040U);
    cr1 |= (uint16_t)((uint16_t)cfg->direction | (uint16_t)cfg->mode |
                      (uint16_t)cfg->data_size | (uint16_t)cfg->cpol |
                      (uint16_t)cfg->cpha | (uint16_t)cfg->nss |
                      (uint16_t)cfg->prescaler | (uint16_t)cfg->first_bit);
    spi->cr1     = cr1;
    spi->i2scfgr &= (uint16_t)(~SPI_I2SCFGR_I2SMOD_MASK);
    spi->crcpr   = cfg->crc_poly;
}

void spi_enable(spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->cr1 |= SPI_CR1_SPE_MASK;
    }
}

void spi_disable(spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->cr1 &= (uint16_t)(~SPI_CR1_SPE_MASK);
    }
}

void spi_data_send(spi_reg_t *spi, uint16_t data)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->dr = data;
    }
}

uint16_t spi_data_recv(const spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    return (spi != NULL) ? spi->dr : 0U;
}

void spi_dma_enable(spi_reg_t *spi, uint16_t dma_req)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->cr2 |= dma_req;
    }
}

void spi_dma_disable(spi_reg_t *spi, uint16_t dma_req)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->cr2 &= (uint16_t)(~dma_req);
    }
}

void spi_it_enable(spi_reg_t *spi, uint16_t it)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->cr2 |= it;
    }
}

void spi_it_disable(spi_reg_t *spi, uint16_t it)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->cr2 &= (uint16_t)(~it);
    }
}

bool spi_flag_get(const spi_reg_t *spi, uint16_t flag)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    return (spi != NULL) && ((spi->sr & flag) != 0U);
}

void i2s_cfg_default(i2s_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->mode        = I2S_MODE_SLAVE_TX;
    cfg->standard    = I2S_STD_PHILIPS;
    cfg->data_format = I2S_DATA_16BIT;
    cfg->mclk_output = false;
    cfg->audio_freq   = 44100UL;
    cfg->cpol         = I2S_CPOL_LOW;
    cfg->ext_clock_hz = 0UL;
}

void i2s_init(spi_reg_t *spi, const i2s_cfg_t *cfg)
{
    uint32_t i2sclk;
    uint32_t packet_len;
    uint32_t tmp;
    uint16_t i2sdiv = 2U;
    uint16_t i2sodd = 0U;

    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if ((spi == NULL) || (cfg == NULL)) {
        return;
    }

    spi->i2scfgr &= 0xF040U;
    spi->i2spr    = 0x0002U;

    if (cfg->ext_clock_hz > 0UL) {
        MH_REG_SET(RCC->cfgr, MH_BIT(23U));
        i2sclk = cfg->ext_clock_hz;
    } else {
#ifdef I2S_EXTERNAL_CLOCK_VAL
        MH_REG_SET(RCC->cfgr, MH_BIT(23U));
        i2sclk = (uint32_t)I2S_EXTERNAL_CLOCK_VAL;
#else
        uint32_t pllm;
        uint32_t plli2sn;
        uint32_t plli2sr;
        uint32_t pll_src_hz;

        MH_REG_CLR(RCC->cfgr, MH_BIT(23U));
        pllm    = (RCC->pllcfgr & RCC_PLLCFGR_PLLM_MASK) >> RCC_PLLCFGR_PLLM_POS;
        plli2sn = (RCC->plli2scfgr >> 6U) & 0x1FFUL;
        plli2sr = (RCC->plli2scfgr >> 28U) & 0x07UL;
        if (pllm == 0UL) {
            pllm = 1UL;
        }
        if (plli2sr == 0UL) {
            plli2sr = 2UL;
        }
        pll_src_hz = ((RCC->pllcfgr & RCC_PLLCFGR_PLLSRC_MASK) != 0UL) ? HSE_VALUE : HSI_VALUE;
        i2sclk = (uint32_t)(((uint64_t)pll_src_hz * (uint64_t)plli2sn) /
                            ((uint64_t)pllm * (uint64_t)plli2sr));
#endif
    }

    packet_len = (cfg->data_format == I2S_DATA_16BIT) ? 1UL : 2UL;
    if (cfg->audio_freq > 0UL) {
        if (cfg->mclk_output) {
            tmp = ((((i2sclk / 256UL) * 10UL) / cfg->audio_freq) + 5UL) / 10UL;
        } else {
            tmp = ((((i2sclk / (32UL * packet_len)) * 10UL) / cfg->audio_freq) + 5UL) / 10UL;
        }
        i2sodd = (uint16_t)(tmp & 1UL);
        i2sdiv = (uint16_t)((tmp - i2sodd) / 2UL);
        if ((i2sdiv < 2U) || (i2sdiv > 0xFFU)) {
            i2sdiv = 2U;
            i2sodd = 0U;
        }
    }

    spi->i2spr = (uint16_t)(i2sdiv | (i2sodd ? SPI_I2SPR_ODD_MASK : 0U) |
                            (cfg->mclk_output ? SPI_I2SPR_MCKOE_MASK : 0U));
    spi->i2scfgr |= (uint16_t)(SPI_I2SCFGR_I2SMOD_MASK | (uint16_t)cfg->mode |
                               (uint16_t)cfg->standard | (uint16_t)cfg->data_format |
                               (uint16_t)cfg->cpol);
}

void i2s_full_duplex_init(spi_reg_t *i2s_ext, const i2s_cfg_t *cfg)
{
    uint16_t mode;

    MH_ASSERT(SPI_INSTANCE_VALID(i2s_ext));
    if ((i2s_ext == NULL) || (cfg == NULL)) {
        return;
    }

    i2s_ext->i2scfgr &= 0xF040U;
    i2s_ext->i2spr    = 0x0002U;

    if ((cfg->mode == I2S_MODE_MASTER_TX) || (cfg->mode == I2S_MODE_SLAVE_TX)) {
        mode = (uint16_t)I2S_MODE_SLAVE_RX;
    } else {
        mode = (uint16_t)I2S_MODE_SLAVE_TX;
    }

    i2s_ext->i2scfgr |= (uint16_t)(SPI_I2SCFGR_I2SMOD_MASK | mode |
                                   (uint16_t)cfg->standard | (uint16_t)cfg->data_format |
                                   (uint16_t)cfg->cpol);
}

void i2s_enable(spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->i2scfgr |= SPI_I2SCFGR_I2SE_MASK;
    }
}

void i2s_disable(spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->i2scfgr &= (uint16_t)(~SPI_I2SCFGR_I2SE_MASK);
    }
}

#define SPI_CR1_SSI_MASK MH_BIT(8U)
#define SPI_CR1_BIDIOE_MASK MH_BIT(14U)
#define SPI_CR1_BIDIMODE_MASK MH_BIT(15U)
#define SPI_CR2_SSOE_MASK MH_BIT(2U)
#define SPI_ERROR_FLAGS (SPI_FLAG_UDR | SPI_FLAG_CRCERR | SPI_FLAG_MODF | SPI_FLAG_OVR | SPI_FLAG_FRE)

void spi_nss_internal_set(spi_reg_t *spi, bool high)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        MH_REG_MOD(spi->cr1, SPI_CR1_SSI_MASK, high ? SPI_CR1_SSI_MASK : 0U);
    }
}

static mh_status_t spi_ss_output_config(spi_reg_t *spi, bool enable)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi == NULL) {
        return MH_ERR_PARAM;
    }
    if ((spi->cr1 & SPI_CR1_SPE_MASK) != 0U) {
        return MH_ERR_BUSY;
    }

    MH_REG_MOD(spi->cr2, SPI_CR2_SSOE_MASK, enable ? SPI_CR2_SSOE_MASK : 0U);
    return MH_OK;
}

mh_status_t spi_ss_output_enable(spi_reg_t *spi)
{
    return spi_ss_output_config(spi, true);
}

mh_status_t spi_ss_output_disable(spi_reg_t *spi)
{
    return spi_ss_output_config(spi, false);
}

mh_status_t spi_bidirectional_tx_set(spi_reg_t *spi, bool transmit)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if ((spi == NULL) || ((spi->cr1 & SPI_CR1_BIDIMODE_MASK) == 0U)) {
        return MH_ERR_PARAM;
    }
    if ((spi->sr & SPI_FLAG_BSY) != 0U) {
        return MH_ERR_BUSY;
    }

    MH_REG_MOD(spi->cr1, SPI_CR1_BIDIOE_MASK, transmit ? SPI_CR1_BIDIOE_MASK : 0U);
    return MH_OK;
}

bool spi_it_flag_get(const spi_reg_t *spi, spi_it_mask_t it)
{
    uint16_t enabled;
    uint16_t flags;

    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi == NULL) {
        return false;
    }

    enabled = (uint16_t)(spi->cr2 & it);
    flags = (uint16_t)((enabled & (SPI_IT_RXNE | SPI_IT_TXE)) >> 6U);
    if ((enabled & SPI_IT_ERR) != 0U) {
        flags |= SPI_ERROR_FLAGS;
    }
    return (spi->sr & flags) != 0U;
}

void spi_overrun_clear(const spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        (void)spi->dr;
        (void)spi->sr;
    }
}

void spi_error_flags_clear(spi_reg_t *spi, spi_flag_mask_t flags)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi == NULL) {
        return;
    }

    if ((flags & SPI_FLAG_OVR) != 0U) {
        spi_overrun_clear(spi);
    }
    if ((flags & (SPI_FLAG_MODF | SPI_FLAG_UDR | SPI_FLAG_FRE)) != 0U) {
        (void)spi->sr;
        if ((flags & SPI_FLAG_MODF) != 0U) {
            uint16_t control = spi->cr1;
            spi->cr1 = control;
        }
    }
    if ((flags & SPI_FLAG_CRCERR) != 0U) {
        spi->sr = 0U;
    }
}

void spi_data_size_set(spi_reg_t *spi, spi_data_size_t data_size)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->cr1 = (uint16_t)((spi->cr1 & (uint16_t)(~MH_BIT(11U))) | (uint16_t)data_size);
    }
}

void spi_ti_mode_enable(spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->cr2 |= (uint16_t)MH_BIT(4U);
    }
}

void spi_ti_mode_disable(spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->cr2 &= (uint16_t)(~MH_BIT(4U));
    }
}

void spi_crc_enable(spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->cr1 |= (uint16_t)MH_BIT(13U);
    }
}

void spi_crc_disable(spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->cr1 &= (uint16_t)(~MH_BIT(13U));
    }
}

void spi_crc_transmit(spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi != NULL) {
        spi->cr1 |= (uint16_t)MH_BIT(12U);
    }
}

uint16_t spi_crc_get(const spi_reg_t *spi, bool is_tx)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    if (spi == NULL) {
        return 0U;
    }
    return is_tx ? spi->txcrcr : spi->rxcrcr;
}

uint16_t spi_crc_polynomial_get(const spi_reg_t *spi)
{
    MH_ASSERT(SPI_INSTANCE_VALID(spi));
    return (spi != NULL) ? spi->crcpr : 0U;
}
