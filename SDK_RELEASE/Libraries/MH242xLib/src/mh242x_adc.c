/**
 * @file    mh242x_adc.c
 * @brief   Analog-to-Digital Converter (ADC) driver implementation for MH242x series MCUs.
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

#include "mh242x_adc.h"
#include "mh242x_rcc.h"

#define ADC_CHANNEL_MAX           (23U)
#define ADC_SAMPLE_TIME_MAX       (7U)
#define ADC_REGULAR_RANK_MIN      (1U)
#define ADC_REGULAR_RANK_MAX      (16U)

#define ADC_SMPR_SMP_WIDTH        (3U)
#define ADC_SMPR_SMP_MASK         (0x7UL)
#define ADC_SMPR1_CH_BASE         (10U)
#define ADC_SMPR3_CH_BASE         (19U)

#define ADC_SQR_SQ_WIDTH          (5U)
#define ADC_SQR_SQ_MASK           (0x1FUL)
#define ADC_SQR3_RANK_MAX         (6U)
#define ADC_SQR2_RANK_MAX         (12U)
#define ADC_SQR1_L_POS            (20U)
#define ADC_SQR1_L_MASK           (0xFUL << ADC_SQR1_L_POS)
#define ADC_DR_DATA_MASK          (0xFFFFUL)

void adc_deinit(void)
{
    rcc_apb2_reset_enable(RCC_APB2_ADC1);
    rcc_apb2_reset_disable(RCC_APB2_ADC1);
}

void adc_common_cfg_default(adc_common_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    cfg->mode               = ADC_COMMON_MODE_INDEPENDENT;
    cfg->prescaler          = ADC_PRESCALER_DIV4;
    cfg->dma_access         = ADC_DMA_ACCESS_DISABLED;
    cfg->two_sampling_delay = ADC_TWO_SAMPLING_DELAY_5CYCLES;
}

void adc_common_init(const adc_common_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    MH_REG_MOD(ADC_COMMON->ccr,
               ADC_CCR_MULTI_MASK | ADC_CCR_DELAY_MASK | ADC_CCR_DMA_MASK | ADC_CCR_ADCPRE_MASK,
               (uint32_t)cfg->mode | (uint32_t)cfg->two_sampling_delay |
                   (uint32_t)cfg->dma_access | (uint32_t)cfg->prescaler);
}

void adc_cfg_default(adc_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    cfg->resolution      = ADC_RES_12B;
    cfg->scan_mode       = false;
    cfg->continuous_mode = false;
    cfg->ext_trig_edge   = ADC_EXT_TRIG_EDGE_NONE;
    cfg->ext_trig_src    = 0UL;
    cfg->data_align      = ADC_ALIGN_RIGHT;
    cfg->nbr_of_conv     = 1U;
}

void adc_init(adc_reg_t *adc, const adc_cfg_t *cfg)
{
    uint32_t cr1_val;
    uint32_t cr2_val;
    uint32_t l_val;

    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    MH_ASSERT(cfg != NULL);
    if ((adc == NULL) || (cfg == NULL)) {
        return;
    }

    cr1_val = (uint32_t)cfg->resolution | (cfg->scan_mode ? ADC_CR1_SCAN_MASK : 0UL);
    MH_REG_MOD(adc->cr1, ADC_CR1_RES_MASK | ADC_CR1_SCAN_MASK, cr1_val);

    cr2_val = (uint32_t)cfg->data_align | (uint32_t)cfg->ext_trig_edge |
              ((cfg->ext_trig_src << ADC_CR2_EXTSEL_POS) & ADC_CR2_EXTSEL_MASK) |
              (cfg->continuous_mode ? ADC_CR2_CONT_MASK : 0UL);
    MH_REG_MOD(adc->cr2,
               ADC_CR2_ALIGN_MASK | ADC_CR2_EXTEN_MASK | ADC_CR2_EXTSEL_MASK | ADC_CR2_CONT_MASK,
               cr2_val);

    l_val = (cfg->nbr_of_conv > 0U)
                ? MH_FIELD_PREP(ADC_SQR1_L_MASK, ADC_SQR1_L_POS, cfg->nbr_of_conv - 1U)
                : 0UL;
    MH_REG_MOD(adc->sqr1, ADC_SQR1_L_MASK, l_val);
}

void adc_enable(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    MH_REG_SET(adc->cr2, ADC_CR2_ADON_MASK);
}

void adc_disable(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    MH_REG_CLR(adc->cr2, ADC_CR2_ADON_MASK);
}

static void adc_sample_time_set(adc_reg_t *adc, uint32_t channel, uint32_t sample_time)
{
    uint32_t shift;
    uint32_t mask;
    __IO uint32_t *reg;

    if (channel >= ADC_SMPR3_CH_BASE) {
        shift = (channel - ADC_SMPR3_CH_BASE) * ADC_SMPR_SMP_WIDTH;
        reg   = &adc->smpr3;
    } else if (channel >= ADC_SMPR1_CH_BASE) {
        shift = (channel - ADC_SMPR1_CH_BASE) * ADC_SMPR_SMP_WIDTH;
        reg   = &adc->smpr1;
    } else {
        shift = channel * ADC_SMPR_SMP_WIDTH;
        reg   = &adc->smpr2;
    }

    mask = ADC_SMPR_SMP_MASK << shift;
    MH_REG_MOD(*reg, mask, MH_FIELD_PREP(mask, shift, sample_time));
}

void adc_regular_channel_config(adc_reg_t *adc, adc_channel_t channel, adc_rank_t rank,
                                adc_sample_time_t sample_time)
{
    uint32_t ch = (uint32_t)channel;
    uint32_t rk = (uint32_t)rank;
    uint32_t st = (uint32_t)sample_time;
    uint32_t shift;
    uint32_t field_mask;

    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    MH_ASSERT(ch <= ADC_CHANNEL_MAX);
    MH_ASSERT((rk >= ADC_REGULAR_RANK_MIN) && (rk <= ADC_REGULAR_RANK_MAX));
    MH_ASSERT(st <= ADC_SAMPLE_TIME_MAX);
    if ((adc == NULL) || (ch > ADC_CHANNEL_MAX) || (st > ADC_SAMPLE_TIME_MAX) ||
        (rk < ADC_REGULAR_RANK_MIN) || (rk > ADC_REGULAR_RANK_MAX)) {
        return;
    }

    adc_sample_time_set(adc, ch, st);

    if (rk <= ADC_SQR3_RANK_MAX) {
        shift      = (rk - ADC_REGULAR_RANK_MIN) * ADC_SQR_SQ_WIDTH;
        field_mask = ADC_SQR_SQ_MASK << shift;
        MH_REG_MOD(adc->sqr3, field_mask, MH_FIELD_PREP(field_mask, shift, ch));
    } else if (rk <= ADC_SQR2_RANK_MAX) {
        shift      = (rk - (ADC_SQR3_RANK_MAX + 1U)) * ADC_SQR_SQ_WIDTH;
        field_mask = ADC_SQR_SQ_MASK << shift;
        MH_REG_MOD(adc->sqr2, field_mask, MH_FIELD_PREP(field_mask, shift, ch));
    } else {
        shift      = (rk - (ADC_SQR2_RANK_MAX + 1U)) * ADC_SQR_SQ_WIDTH;
        field_mask = ADC_SQR_SQ_MASK << shift;
        MH_REG_MOD(adc->sqr1, field_mask, MH_FIELD_PREP(field_mask, shift, ch));
    }
}

void adc_sw_start(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    MH_REG_SET(adc->cr2, ADC_CR2_SWSTART_MASK);
}

uint16_t adc_data_get(const adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    return (uint16_t)(adc->dr & ADC_DR_DATA_MASK);
}

void adc_dma_enable(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    MH_REG_SET(adc->cr2, ADC_CR2_DMA_MASK);
}

void adc_dma_disable(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    MH_REG_CLR(adc->cr2, ADC_CR2_DMA_MASK);
}

void adc_dma_last_transfer_enable(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    MH_REG_SET(adc->cr2, ADC_CR2_DDS_MASK);
}

void adc_dma_last_transfer_disable(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    MH_REG_CLR(adc->cr2, ADC_CR2_DDS_MASK);
}

void adc_vbat_enable(void)
{
    MH_REG_SET(ADC_COMMON->ccr, ADC_CCR_VBATE_MASK);
}

void adc_vbat_disable(void)
{
    MH_REG_CLR(ADC_COMMON->ccr, ADC_CCR_VBATE_MASK);
}

void adc_temp_vref_enable(void)
{
    MH_REG_SET(ADC_COMMON->ccr, ADC_CCR_TSVREFE_MASK);
}

void adc_temp_vref_disable(void)
{
    MH_REG_CLR(ADC_COMMON->ccr, ADC_CCR_TSVREFE_MASK);
}

#define ADC_FLAG_MASK (ADC_FLAG_AWD | ADC_FLAG_EOC | ADC_FLAG_JEOC | ADC_FLAG_JSTRT | ADC_FLAG_STRT | ADC_FLAG_OVR)
#define ADC_IT_CONVERSION_FLAGS (ADC_FLAG_EOC | ADC_FLAG_AWD | ADC_FLAG_JEOC)
#define ADC_CR1_OVRIE_MASK MH_BIT(26U)

static uint32_t adc_interrupt_control_mask(adc_flag_mask_t flags)
{
    return ((flags & ADC_FLAG_EOC) << 4U) |
           ((flags & ADC_FLAG_AWD) << 6U) |
           ((flags & ADC_FLAG_JEOC) << 5U) |
           (((flags & ADC_FLAG_OVR) != 0UL) ? ADC_CR1_OVRIE_MASK : 0UL);
}

void adc_it_enable(adc_reg_t *adc, adc_flag_mask_t flags)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc != NULL) {
        MH_REG_SET(adc->cr1, adc_interrupt_control_mask(flags));
    }
}

void adc_it_disable(adc_reg_t *adc, adc_flag_mask_t flags)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc != NULL) {
        MH_REG_CLR(adc->cr1, adc_interrupt_control_mask(flags));
    }
}

bool adc_flag_get(const adc_reg_t *adc, adc_flag_mask_t flags)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    return (adc != NULL) && ((adc->sr & flags & ADC_FLAG_MASK) != 0UL);
}

void adc_flag_clear(adc_reg_t *adc, adc_flag_mask_t flags)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc != NULL) {
        adc->sr = ADC_FLAG_MASK & ~flags;
    }
}

bool adc_it_flag_get(const adc_reg_t *adc, adc_flag_mask_t flags)
{
    uint32_t active;

    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc == NULL) {
        return false;
    }

    active = adc->sr & flags & (ADC_IT_CONVERSION_FLAGS | ADC_FLAG_OVR);
    return (adc->cr1 & adc_interrupt_control_mask(active)) != 0UL;
}

uint32_t adc_multi_data_get(void)
{
    return ADC_COMMON->cdr;
}

#define ADC_CCR_EX_DIV_POS  (29U)
#define ADC_CCR_EX_DIV_MASK (0x7UL << ADC_CCR_EX_DIV_POS)

mh_status_t adc_ext_clock_div_set(uint8_t divisor)
{
    if ((divisor < 1U) || (divisor > 8U)) {
        return MH_ERR_PARAM;
    }
    if (((ADC1->cr2 | ADC2->cr2 | ADC3->cr2) & ADC_CR2_ADON_MASK) != 0UL) {
        return MH_ERR_BUSY;
    }

    MH_REG_MOD(ADC_COMMON->ccr, ADC_CCR_EX_DIV_MASK,
               MH_FIELD_PREP(ADC_CCR_EX_DIV_MASK, ADC_CCR_EX_DIV_POS, divisor - 1U));
    return MH_OK;
}

mh_status_t adc_ext_sample_time_set(adc_reg_t *adc, adc_channel_t channel, bool enable)
{
    uint32_t mask;

    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if ((adc == NULL) || ((uint32_t)channel > ADC_CHANNEL_MAX)) {
        return MH_ERR_PARAM;
    }
    if ((adc->cr2 & ADC_CR2_ADON_MASK) != 0UL) {
        return MH_ERR_BUSY;
    }

    mask = MH_BIT((uint32_t)channel);
    MH_REG_MOD(adc->smp_sel, mask, enable ? mask : 0UL);
    return MH_OK;
}

#define ADC_JSQR_CHANNEL_COUNT    (4U)
#define ADC_JSQR_LENGTH_POS       (20U)
#define ADC_INJECTED_DATA_MASK    (0x0FFFUL)
#define ADC_CR1_JAUTO_MASK        MH_BIT(10U)
#define ADC_CR1_JDISCEN_MASK      MH_BIT(12U)
#define ADC_CR2_JEXTSEL_POS       (16U)
#define ADC_CR2_JEXTSEL_MASK      (0xFUL << ADC_CR2_JEXTSEL_POS)
#define ADC_CR2_JEXTEN_MASK       (0x3UL << 20U)
#define ADC_CR2_JSWSTART_MASK     MH_BIT(22U)
#define ADC_CR1_AWDCH_MASK        (0x1FUL)
#define ADC_CR1_AWDSGL_MASK       MH_BIT(9U)
#define ADC_CR1_JAWDEN_MASK       MH_BIT(22U)
#define ADC_CR1_AWDEN_MASK        MH_BIT(23U)

void adc_injected_cfg_default(adc_injected_cfg_t *cfg)
{
    if (cfg != NULL) {
        *cfg = (adc_injected_cfg_t){0};
        cfg->count = 1U;
    }
}

mh_status_t adc_injected_init(adc_reg_t *adc, const adc_injected_cfg_t *cfg)
{
    __IO uint32_t *offsets[ADC_JSQR_CHANNEL_COUNT];
    uint32_t sequence;
    uint32_t mode;
    uint32_t trigger;
    uint32_t i;
    uint32_t j;

    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if ((adc == NULL) || (cfg == NULL) || (cfg->count == 0U) ||
        (cfg->count > ADC_JSQR_CHANNEL_COUNT) || (cfg->trigger_source > 15U) ||
        (((uint32_t)cfg->trigger_edge & ~ADC_CR2_EXTEN_MASK) != 0UL) ||
        (cfg->automatic && (cfg->discontinuous || (cfg->trigger_edge != ADC_EXT_TRIG_EDGE_NONE)))) {
        return MH_ERR_PARAM;
    }
    if ((adc->cr2 & ADC_CR2_ADON_MASK) != 0UL) {
        return MH_ERR_BUSY;
    }

    sequence = ((uint32_t)cfg->count - 1UL) << ADC_JSQR_LENGTH_POS;
    for (i = 0UL; i < cfg->count; i++) {
        const adc_injected_channel_cfg_t *channel = &cfg->channel[i];
        if (((uint32_t)channel->channel > ADC_CHANNEL_MAX) ||
            ((uint32_t)channel->sample_time > ADC_SAMPLE_TIME_MAX) ||
            (channel->offset > ADC_INJECTED_DATA_MASK)) {
            return MH_ERR_PARAM;
        }
        for (j = 0UL; j < i; j++) {
            if ((cfg->channel[j].channel == channel->channel) &&
                (cfg->channel[j].sample_time != channel->sample_time)) {
                return MH_ERR_PARAM;
            }
        }
        sequence |= (uint32_t)channel->channel << ((ADC_JSQR_CHANNEL_COUNT - cfg->count + i) * ADC_SQR_SQ_WIDTH);
    }

    offsets[0] = &adc->jofr1;
    offsets[1] = &adc->jofr2;
    offsets[2] = &adc->jofr3;
    offsets[3] = &adc->jofr4;
    for (i = 0UL; i < cfg->count; i++) {
        adc_sample_time_set(adc, (uint32_t)cfg->channel[i].channel, (uint32_t)cfg->channel[i].sample_time);
        *offsets[i] = cfg->channel[i].offset;
    }

    adc->jsqr = sequence;
    mode = (cfg->automatic ? ADC_CR1_JAUTO_MASK : 0UL) |
           (cfg->discontinuous ? ADC_CR1_JDISCEN_MASK : 0UL);
    MH_REG_MOD(adc->cr1, ADC_CR1_JAUTO_MASK | ADC_CR1_JDISCEN_MASK, mode);
    trigger = MH_FIELD_PREP(ADC_CR2_JEXTSEL_MASK, ADC_CR2_JEXTSEL_POS, cfg->trigger_source) |
              ((uint32_t)cfg->trigger_edge >> 8U);
    MH_REG_MOD(adc->cr2, ADC_CR2_JEXTSEL_MASK | ADC_CR2_JEXTEN_MASK, trigger);
    return MH_OK;
}

mh_status_t adc_injected_sw_start(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc == NULL) {
        return MH_ERR_PARAM;
    }
    if (((adc->cr2 & ADC_CR2_ADON_MASK) == 0UL) || ((adc->cr1 & ADC_CR1_JAUTO_MASK) != 0UL)) {
        return MH_ERR_BUSY;
    }

    MH_REG_SET(adc->cr2, ADC_CR2_JSWSTART_MASK);
    return MH_OK;
}

bool adc_injected_sw_start_get(const adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    return (adc != NULL) && ((adc->cr2 & ADC_CR2_JSWSTART_MASK) != 0UL);
}

mh_status_t adc_injected_data_get(const adc_reg_t *adc, uint8_t rank, uint16_t *result)
{
    const volatile uint32_t *data;

    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if ((adc == NULL) || (result == NULL) || (rank == 0U) || (rank > ADC_JSQR_CHANNEL_COUNT)) {
        return MH_ERR_PARAM;
    }

    switch (rank) {
    case 1U:
        data = &adc->jdr1;
        break;
    case 2U:
        data = &adc->jdr2;
        break;
    case 3U:
        data = &adc->jdr3;
        break;
    default:
        data = &adc->jdr4;
        break;
    }
    *result = (uint16_t)(*data & ADC_DR_DATA_MASK);
    return MH_OK;
}

mh_status_t adc_watchdog_config(adc_reg_t *adc, const adc_watchdog_cfg_t *cfg)
{
    uint32_t mode;

    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if ((adc == NULL) || (cfg == NULL) || ((uint32_t)cfg->group > ADC_WATCHDOG_BOTH) ||
        (cfg->high_threshold > ADC_INJECTED_DATA_MASK) ||
        (cfg->low_threshold > cfg->high_threshold) ||
        (cfg->single_channel && ((uint32_t)cfg->channel > ADC_CHANNEL_MAX))) {
        return MH_ERR_PARAM;
    }
    if ((adc->cr2 & ADC_CR2_ADON_MASK) != 0UL) {
        return MH_ERR_BUSY;
    }

    adc->htr = cfg->high_threshold;
    adc->ltr = cfg->low_threshold;
    mode = (cfg->single_channel ? (ADC_CR1_AWDSGL_MASK | (uint32_t)cfg->channel) : 0UL) |
           ((((uint32_t)cfg->group & ADC_WATCHDOG_REGULAR) != 0UL) ? ADC_CR1_AWDEN_MASK : 0UL) |
           ((((uint32_t)cfg->group & ADC_WATCHDOG_INJECTED) != 0UL) ? ADC_CR1_JAWDEN_MASK : 0UL);
    MH_REG_MOD(adc->cr1, ADC_CR1_AWDCH_MASK | ADC_CR1_AWDSGL_MASK | ADC_CR1_JAWDEN_MASK |
               ADC_CR1_AWDEN_MASK, mode);
    return MH_OK;
}

#define ADC_CR2_EOCS_MASK MH_BIT(10U)

mh_status_t adc_eoc_each_conversion_set(adc_reg_t *adc, bool enable)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc == NULL) {
        return MH_ERR_PARAM;
    }
    if ((adc->cr2 & ADC_CR2_ADON_MASK) != 0UL) {
        return MH_ERR_BUSY;
    }

    MH_REG_MOD(adc->cr2, ADC_CR2_EOCS_MASK, enable ? ADC_CR2_EOCS_MASK : 0UL);
    return MH_OK;
}

#define ADC_CR1_DISCEN_MASK   MH_BIT(11U)
#define ADC_CR1_DISCNUM_POS   (13U)
#define ADC_CR1_DISCNUM_MASK  (0x7UL << ADC_CR1_DISCNUM_POS)
#define ADC_CCR_DDS_MASK      MH_BIT(13U)
#define ADC_JSQR_JL_MASK      (0x3UL << ADC_JSQR_LENGTH_POS)
#define ADC_JSQR_JSQ_MASK     (0x1FUL)

bool adc_sw_start_get(const adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    return (adc != NULL) && ((adc->cr2 & ADC_CR2_SWSTART_MASK) != 0UL);
}

void adc_continuous_mode_set(adc_reg_t *adc, bool enable)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc != NULL) {
        MH_REG_MOD(adc->cr2, ADC_CR2_CONT_MASK, enable ? ADC_CR2_CONT_MASK : 0UL);
    }
}

void adc_disc_mode_count_set(adc_reg_t *adc, uint8_t count)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if ((adc != NULL) && (count >= 1U) && (count <= 8U)) {
        MH_REG_MOD(adc->cr1, ADC_CR1_DISCNUM_MASK,
                   MH_FIELD_PREP(ADC_CR1_DISCNUM_MASK, ADC_CR1_DISCNUM_POS, (uint32_t)(count - 1U)));
    }
}

void adc_disc_mode_enable(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc != NULL) {
        MH_REG_SET(adc->cr1, ADC_CR1_DISCEN_MASK);
    }
}

void adc_disc_mode_disable(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc != NULL) {
        MH_REG_CLR(adc->cr1, ADC_CR1_DISCEN_MASK);
    }
}

void adc_multi_dma_last_transfer_set(bool enable)
{
    MH_REG_MOD(ADC_COMMON->ccr, ADC_CCR_DDS_MASK, enable ? ADC_CCR_DDS_MASK : 0UL);
}

void adc_watchdog_thresholds_set(adc_reg_t *adc, uint16_t high_threshold, uint16_t low_threshold)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc != NULL) {
        adc->htr = (uint32_t)(high_threshold & ADC_INJECTED_DATA_MASK);
        adc->ltr = (uint32_t)(low_threshold & ADC_INJECTED_DATA_MASK);
    }
}

void adc_watchdog_single_channel_set(adc_reg_t *adc, adc_channel_t channel)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if ((adc != NULL) && ((uint32_t)channel <= ADC_CHANNEL_MAX)) {
        MH_REG_MOD(adc->cr1, ADC_CR1_AWDCH_MASK, (uint32_t)channel);
    }
}

void adc_injected_channel_config(adc_reg_t *adc, adc_channel_t channel, uint8_t rank,
                                 adc_sample_time_t sample_time)
{
    uint32_t jl;
    uint32_t shift;

    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if ((adc == NULL) || ((uint32_t)channel > ADC_CHANNEL_MAX) ||
        (rank == 0U) || (rank > ADC_JSQR_CHANNEL_COUNT) ||
        ((uint32_t)sample_time > ADC_SAMPLE_TIME_MAX)) {
        return;
    }

    adc_sample_time_set(adc, (uint32_t)channel, (uint32_t)sample_time);

    jl = MH_FIELD_GET(ADC_JSQR_JL_MASK, ADC_JSQR_LENGTH_POS, adc->jsqr);
    shift = ((uint32_t)(rank + 3U) - (jl + 1UL)) * ADC_SQR_SQ_WIDTH;
    MH_REG_MOD(adc->jsqr, ADC_JSQR_JSQ_MASK << shift, (uint32_t)channel << shift);
}

void adc_injected_seq_len_set(adc_reg_t *adc, uint8_t length)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if ((adc != NULL) && (length >= 1U) && (length <= ADC_JSQR_CHANNEL_COUNT)) {
        MH_REG_MOD(adc->jsqr, ADC_JSQR_JL_MASK,
                   MH_FIELD_PREP(ADC_JSQR_JL_MASK, ADC_JSQR_LENGTH_POS, (uint32_t)(length - 1U)));
    }
}

void adc_injected_offset_set(adc_reg_t *adc, uint8_t rank, uint16_t offset)
{
    uint32_t val;

    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if ((adc == NULL) || (rank == 0U) || (rank > ADC_JSQR_CHANNEL_COUNT)) {
        return;
    }

    val = (uint32_t)(offset & ADC_INJECTED_DATA_MASK);
    switch (rank) {
    case 1U:
        adc->jofr1 = val;
        break;
    case 2U:
        adc->jofr2 = val;
        break;
    case 3U:
        adc->jofr3 = val;
        break;
    default:
        adc->jofr4 = val;
        break;
    }
}

void adc_injected_ext_trig_config(adc_reg_t *adc, uint8_t trigger_source,
                                  adc_ext_trig_edge_t trigger_edge)
{
    uint32_t trigger;

    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if ((adc == NULL) || (trigger_source > 15U) ||
        (((uint32_t)trigger_edge & ~ADC_CR2_EXTEN_MASK) != 0UL)) {
        return;
    }

    trigger = MH_FIELD_PREP(ADC_CR2_JEXTSEL_MASK, ADC_CR2_JEXTSEL_POS, trigger_source) |
              ((uint32_t)trigger_edge >> 8U);
    MH_REG_MOD(adc->cr2, ADC_CR2_JEXTSEL_MASK | ADC_CR2_JEXTEN_MASK, trigger);
}

void adc_auto_injected_enable(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc != NULL) {
        MH_REG_SET(adc->cr1, ADC_CR1_JAUTO_MASK);
    }
}

void adc_auto_injected_disable(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc != NULL) {
        MH_REG_CLR(adc->cr1, ADC_CR1_JAUTO_MASK);
    }
}

void adc_injected_disc_mode_enable(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc != NULL) {
        MH_REG_SET(adc->cr1, ADC_CR1_JDISCEN_MASK);
    }
}

void adc_injected_disc_mode_disable(adc_reg_t *adc)
{
    MH_ASSERT(ADC_INSTANCE_VALID(adc));
    if (adc != NULL) {
        MH_REG_CLR(adc->cr1, ADC_CR1_JDISCEN_MASK);
    }
}
