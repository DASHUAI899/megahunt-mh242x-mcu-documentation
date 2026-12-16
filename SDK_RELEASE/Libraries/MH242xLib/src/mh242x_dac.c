/**
 * @file    mh242x_dac.c
 * @brief   Digital-to-Analog Converter (DAC) driver implementation for MH242x series MCUs.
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

#include "mh242x_dac.h"
#include "mh242x_rcc.h"

#define DAC_CR_CH_MASK      (0x00000FFEUL)
#define DAC_CR_WAVE_MASK    ((uint32_t)DAC_WAVE_NOISE | (uint32_t)DAC_WAVE_TRIANGLE)
#define DAC_CR_BOFF_BIT     MH_BIT(1U)
#define DAC_SWTRIGR_SWTRIG1 MH_BIT(0U)
#define DAC_SWTRIGR_SWTRIG2 MH_BIT(1U)
#define DAC_DOR_DATA_MASK   (0x0FFFUL)

void dac_deinit(void)
{
    rcc_apb1_reset_enable(RCC_APB1_DAC);
    rcc_apb1_reset_disable(RCC_APB1_DAC);
}

void dac_cfg_default(dac_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    cfg->trigger              = DAC_TRIG_NONE;
    cfg->wave                 = DAC_WAVE_NONE;
    cfg->lfsr_amplitude       = DAC_AMP_1;
    cfg->output_buffer_enable = true;
}

void dac_init(dac_channel_t ch, const dac_cfg_t *cfg)
{
    uint32_t bits;

    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    bits = (uint32_t)cfg->trigger | (uint32_t)cfg->wave | (uint32_t)cfg->lfsr_amplitude;
    if (!cfg->output_buffer_enable) {
        bits |= DAC_CR_BOFF_BIT;
    }

    MH_REG_MOD(DAC->cr, (DAC_CR_CH_MASK << (uint32_t)ch), (bits << (uint32_t)ch));
}

void dac_enable(dac_channel_t ch)
{
    MH_REG_SET(DAC->cr, MH_BIT((uint32_t)ch));
}

void dac_disable(dac_channel_t ch)
{
    MH_REG_CLR(DAC->cr, MH_BIT((uint32_t)ch));
}

void dac_sw_trigger_enable(dac_channel_t ch)
{
    uint32_t bit = (ch == DAC_CH_1) ? DAC_SWTRIGR_SWTRIG1 : DAC_SWTRIGR_SWTRIG2;
    MH_REG_SET(DAC->swtrigr, bit);
}

void dac_data_set(dac_channel_t ch, dac_align_t align, uint16_t data)
{
    if (ch == DAC_CH_1) {
        if (align == DAC_ALIGN_12B_R) {
            DAC->dhr12r1 = data;
        } else if (align == DAC_ALIGN_12B_L) {
            DAC->dhr12l1 = data;
        } else {
            DAC->dhr8r1 = data;
        }
    } else {
        if (align == DAC_ALIGN_12B_R) {
            DAC->dhr12r2 = data;
        } else if (align == DAC_ALIGN_12B_L) {
            DAC->dhr12l2 = data;
        } else {
            DAC->dhr8r2 = data;
        }
    }
}

uint16_t dac_output_get(dac_channel_t ch)
{
    if (ch == DAC_CH_1) {
        return (uint16_t)(DAC->dor1 & DAC_DOR_DATA_MASK);
    }
    return (uint16_t)(DAC->dor2 & DAC_DOR_DATA_MASK);
}

#define DAC_CR_DMAEN_MASK   MH_BIT(12U)
#define DAC_SR_UNDERRUN     MH_BIT(13U)
#define DAC_CR_UDRIE_MASK   MH_BIT(13U)

void dac_dual_sw_trigger(void)
{
    DAC->swtrigr = DAC_SWTRIGR_SWTRIG1 | DAC_SWTRIGR_SWTRIG2;
}

void dac_dual_data_set(dac_align_t align, uint16_t channel1, uint16_t channel2)
{
    uint32_t first = channel1 & DAC_DOR_DATA_MASK;
    uint32_t second = channel2 & DAC_DOR_DATA_MASK;

    switch (align) {
    case DAC_ALIGN_12B_R:
        DAC->dhr12rd = first | (second << 16U);
        break;
    case DAC_ALIGN_12B_L:
        DAC->dhr12ld = (first << 4U) | (second << 20U);
        break;
    case DAC_ALIGN_8B_R:
        DAC->dhr8rd = (first & 0xFFUL) | ((second & 0xFFUL) << 8U);
        break;
    default:
        break;
    }
}

void dac_dma_enable(dac_channel_t channel)
{
    MH_REG_SET(DAC->cr, DAC_CR_DMAEN_MASK << (uint32_t)channel);
}

void dac_dma_disable(dac_channel_t channel)
{
    MH_REG_CLR(DAC->cr, DAC_CR_DMAEN_MASK << (uint32_t)channel);
}

void dac_underrun_it_enable(dac_channel_t channel)
{
    MH_REG_SET(DAC->cr, DAC_CR_UDRIE_MASK << (uint32_t)channel);
}

void dac_underrun_it_disable(dac_channel_t channel)
{
    MH_REG_CLR(DAC->cr, DAC_CR_UDRIE_MASK << (uint32_t)channel);
}

bool dac_underrun_flag_get(dac_channel_t channel)
{
    return (DAC->sr & (DAC_SR_UNDERRUN << (uint32_t)channel)) != 0UL;
}

bool dac_underrun_it_flag_get(dac_channel_t channel)
{
    return ((DAC->cr & (DAC_CR_UDRIE_MASK << (uint32_t)channel)) != 0UL) &&
           dac_underrun_flag_get(channel);
}

void dac_underrun_flag_clear(dac_channel_t channel)
{
    DAC->sr = DAC_SR_UNDERRUN << (uint32_t)channel;
}

void dac_wave_enable(dac_channel_t ch, dac_wave_t wave)
{
    MH_REG_MOD(DAC->cr, DAC_CR_WAVE_MASK << (uint32_t)ch,
               ((uint32_t)wave & DAC_CR_WAVE_MASK) << (uint32_t)ch);
}

void dac_wave_disable(dac_channel_t ch, dac_wave_t wave)
{
    MH_REG_CLR(DAC->cr, ((uint32_t)wave & DAC_CR_WAVE_MASK) << (uint32_t)ch);
}
