/**
 * @file    mh242x_tim.c
 * @brief   General-purpose and advanced Timer (TIM) driver implementation for MH242x series MCUs.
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

#include "mh242x_tim.h"
#include "mh242x_rcc.h"

#define TIM_CR1_CEN_MASK     (0x0001U)
#define TIM_CR1_DIR_CMS      (0x0070U)
#define TIM_CR1_ARPE_MASK    (0x0080U)
#define TIM_CR1_CKD_MASK     (0x0300U)
#define TIM_EGR_UG_MASK      (0x0001U)
#define TIM_BDTR_MOE_MASK    (0x8000U)

#define TIM_CCER_CH_WIDTH    (4U)
#define TIM_CCER_CCE_MASK    (0x0001U)
#define TIM_CCER_CCP_MASK    (0x0002U)
#define TIM_CCER_CH_MASK     (TIM_CCER_CCE_MASK | TIM_CCER_CCP_MASK)
#define TIM_CCER_CC1E_MASK   (0x0001U)
#define TIM_CCER_CC2E_MASK   (0x0010U)
#define TIM_CCER_CC3E_MASK   (0x0100U)
#define TIM_CCER_CC4E_MASK   (0x1000U)

#define TIM_CCMR_OCM_MASK    (0x0070U)
#define TIM_CCMR_CCS_MASK    (0x0003U)
#define TIM_CCMR_CH_LOW_MASK (TIM_CCMR_OCM_MASK | TIM_CCMR_CCS_MASK)
#define TIM_CCMR_CH_HI_SHIFT (8U)
#define TIM_CCMR_CH_HI_MASK  (TIM_CCMR_CH_LOW_MASK << TIM_CCMR_CH_HI_SHIFT)
#define TIM_CCMR_OC1PE_MASK  (0x0008U)
#define TIM_CCMR_OC2PE_MASK  (0x0800U)

static bool tim_is_advanced(const tim_reg_t *tim)
{
    return (tim == TIM1) || (tim == TIM8) || (tim == TIM20);
}

void tim_base_cfg_default(tim_base_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->prescaler    = 0U;
    cfg->counter_mode = TIM_COUNTER_UP;
    cfg->period       = 0xFFFFFFFFUL;
    cfg->clock_div    = TIM_CKD_DIV1;
    cfg->rep_counter  = 0U;
}

void tim_base_init(tim_reg_t *tim, const tim_base_cfg_t *cfg)
{
    uint16_t cr1;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    MH_ASSERT(cfg != NULL);
    if ((tim == NULL) || (cfg == NULL)) {
        return;
    }

    cr1 = tim->cr1;
    if (tim_is_advanced(tim) || (tim == TIM2) || (tim == TIM3) || (tim == TIM4) || (tim == TIM5)) {
        cr1 &= (uint16_t)(~TIM_CR1_DIR_CMS);
        cr1 |= (uint16_t)cfg->counter_mode;
    }
    if ((tim != TIM6) && (tim != TIM7)) {
        cr1 &= (uint16_t)(~TIM_CR1_CKD_MASK);
        cr1 |= (uint16_t)cfg->clock_div;
    }
    tim->cr1 = cr1;

    tim->arr = cfg->period;
    tim->psc = cfg->prescaler;

    if (tim_is_advanced(tim)) {
        tim->rcr = cfg->rep_counter;
    }

    tim->egr = TIM_EGR_UG_MASK;
}

void tim_enable(tim_reg_t *tim)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->cr1 |= TIM_CR1_CEN_MASK;
    }
}

void tim_disable(tim_reg_t *tim)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->cr1 &= (uint16_t)(~TIM_CR1_CEN_MASK);
    }
}

void tim_arr_preload_enable(tim_reg_t *tim)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->cr1 |= TIM_CR1_ARPE_MASK;
    }
}

void tim_arr_preload_disable(tim_reg_t *tim)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->cr1 &= (uint16_t)(~TIM_CR1_ARPE_MASK);
    }
}

void tim_counter_set(tim_reg_t *tim, uint32_t value)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->cnt = value;
    }
}

uint32_t tim_counter_get(const tim_reg_t *tim)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    return (tim != NULL) ? tim->cnt : 0UL;
}

void tim_oc_cfg_default(tim_oc_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->mode          = TIM_OC_MODE_TIMING;
    cfg->output_enable = false;
    cfg->pulse         = 0UL;
    cfg->polarity      = TIM_OC_POLARITY_HIGH;
}

void tim_oc_init(tim_reg_t *tim, tim_channel_t ch, const tim_oc_cfg_t *cfg)
{
    uint16_t shift;
    uint16_t ccer;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    MH_ASSERT(cfg != NULL);
    if ((tim == NULL) || (cfg == NULL)) {
        return;
    }

    shift = (uint16_t)(((uint32_t)ch - 1UL) * TIM_CCER_CH_WIDTH);
    ccer  = tim->ccer;
    ccer &= (uint16_t)(~(TIM_CCER_CH_MASK << shift));
    if (cfg->output_enable) {
        ccer |= (uint16_t)(TIM_CCER_CCE_MASK << shift);
    }
    ccer |= (uint16_t)(((uint16_t)cfg->polarity & TIM_CCER_CCP_MASK) << shift);

    switch (ch) {
    case TIM_CH_1:
        tim->ccer &= (uint16_t)(~TIM_CCER_CC1E_MASK);
        tim->ccmr1 = (uint16_t)((tim->ccmr1 & ~TIM_CCMR_CH_LOW_MASK) |
                                ((uint16_t)cfg->mode & TIM_CCMR_OCM_MASK));
        tim->ccr1  = cfg->pulse;
        tim->ccer  = ccer;
        break;
    case TIM_CH_2:
        tim->ccer &= (uint16_t)(~TIM_CCER_CC2E_MASK);
        tim->ccmr1 = (uint16_t)((tim->ccmr1 & ~TIM_CCMR_CH_HI_MASK) |
                                (((uint16_t)cfg->mode & TIM_CCMR_OCM_MASK) << TIM_CCMR_CH_HI_SHIFT));
        tim->ccr2  = cfg->pulse;
        tim->ccer  = ccer;
        break;
    case TIM_CH_3:
        tim->ccer &= (uint16_t)(~TIM_CCER_CC3E_MASK);
        tim->ccmr2 = (uint16_t)((tim->ccmr2 & ~TIM_CCMR_CH_LOW_MASK) |
                                ((uint16_t)cfg->mode & TIM_CCMR_OCM_MASK));
        tim->ccr3  = cfg->pulse;
        tim->ccer  = ccer;
        break;
    case TIM_CH_4:
        tim->ccer &= (uint16_t)(~TIM_CCER_CC4E_MASK);
        tim->ccmr2 = (uint16_t)((tim->ccmr2 & ~TIM_CCMR_CH_HI_MASK) |
                                (((uint16_t)cfg->mode & TIM_CCMR_OCM_MASK) << TIM_CCMR_CH_HI_SHIFT));
        tim->ccr4  = cfg->pulse;
        tim->ccer  = ccer;
        break;
    default:
        break;
    }
}

void tim_oc_preload_enable(tim_reg_t *tim, tim_channel_t ch)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return;
    }
    switch (ch) {
    case TIM_CH_1:
        tim->ccmr1 |= TIM_CCMR_OC1PE_MASK;
        break;
    case TIM_CH_2:
        tim->ccmr1 |= TIM_CCMR_OC2PE_MASK;
        break;
    case TIM_CH_3:
        tim->ccmr2 |= TIM_CCMR_OC1PE_MASK;
        break;
    case TIM_CH_4:
        tim->ccmr2 |= TIM_CCMR_OC2PE_MASK;
        break;
    default:
        break;
    }
}

void tim_oc_preload_disable(tim_reg_t *tim, tim_channel_t ch)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return;
    }
    switch (ch) {
    case TIM_CH_1:
        tim->ccmr1 &= (uint16_t)(~TIM_CCMR_OC1PE_MASK);
        break;
    case TIM_CH_2:
        tim->ccmr1 &= (uint16_t)(~TIM_CCMR_OC2PE_MASK);
        break;
    case TIM_CH_3:
        tim->ccmr2 &= (uint16_t)(~TIM_CCMR_OC1PE_MASK);
        break;
    case TIM_CH_4:
        tim->ccmr2 &= (uint16_t)(~TIM_CCMR_OC2PE_MASK);
        break;
    default:
        break;
    }
}

void tim_compare_set(tim_reg_t *tim, tim_channel_t ch, uint32_t value)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return;
    }
    switch (ch) {
    case TIM_CH_1:
        tim->ccr1 = value;
        break;
    case TIM_CH_2:
        tim->ccr2 = value;
        break;
    case TIM_CH_3:
        tim->ccr3 = value;
        break;
    case TIM_CH_4:
        tim->ccr4 = value;
        break;
    default:
        break;
    }
}

void tim_ctrl_pwm_outputs_enable(tim_reg_t *tim)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->bdtr |= TIM_BDTR_MOE_MASK;
    }
}

void tim_ctrl_pwm_outputs_disable(tim_reg_t *tim)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->bdtr &= (uint16_t)(~TIM_BDTR_MOE_MASK);
    }
}

void tim_it_enable(tim_reg_t *tim, uint16_t it)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->dier |= it;
    }
}

void tim_it_disable(tim_reg_t *tim, uint16_t it)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->dier &= (uint16_t)(~it);
    }
}

bool tim_it_flag_get(const tim_reg_t *tim, uint16_t it)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return false;
    }
    return ((tim->sr & it) != 0U) && ((tim->dier & it) != 0U);
}

void tim_it_flag_clear(tim_reg_t *tim, uint16_t it)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->sr = (uint16_t)(~it);
    }
}

bool tim_flag_get(const tim_reg_t *tim, uint16_t flag)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    return (tim != NULL) && ((tim->sr & flag) != 0U);
}

void tim_flag_clear(tim_reg_t *tim, uint16_t flag)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->sr = (uint16_t)(~flag);
    }
}

void tim_arr_set(tim_reg_t *tim, uint32_t period)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    tim->arr = period;
}

void tim_prescaler_set(tim_reg_t *tim, uint16_t prescaler, bool immediate)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    tim->psc = prescaler;
    if (immediate) {
        tim->egr = TIM_EGR_UG_MASK;
    }
}

uint16_t tim_prescaler_get(const tim_reg_t *tim)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    return tim->psc;
}

static unsigned int tim_channel_count(const tim_reg_t *tim)
{
    if (tim_is_advanced(tim) || (tim == TIM2) || (tim == TIM3) || (tim == TIM4) || (tim == TIM5)) {
        return 4U;
    }
    if ((tim == TIM9) || (tim == TIM12)) {
        return 2U;
    }
    if ((tim == TIM10) || (tim == TIM11) || (tim == TIM13) || (tim == TIM14)) {
        return 1U;
    }
    return 0U;
}

void tim_ic_cfg_default(tim_ic_cfg_t *cfg)
{
    if (cfg != NULL) {
        cfg->input = TIM_IC_DIRECT;
        cfg->edge = TIM_IC_RISING;
        cfg->prescaler = 0U;
        cfg->filter = 0U;
    }
}

mh_status_t tim_ic_init(tim_reg_t *tim, tim_channel_t channel, const tim_ic_cfg_t *cfg)
{
    uint32_t channel_count = tim_channel_count(tim);
    uint32_t channel_index;
    uint32_t capture_shift;
    uint32_t enable_shift;
    uint32_t ccmr;
    uint32_t disable_mask = TIM_CCER_CCE_MASK;
    uint32_t polarity_mask = TIM_CCER_CCP_MASK | MH_BIT(3U);
    bool advanced = tim_is_advanced(tim);
    __IO uint16_t *mode_reg;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if ((cfg == NULL) || (channel < TIM_CH_1) || ((uint32_t)channel > channel_count) ||
        (cfg->input < TIM_IC_DIRECT) || (cfg->input > TIM_IC_TRIGGER) ||
        ((channel_count == 1U) && (cfg->input != TIM_IC_DIRECT)) ||
        (advanced && (channel == TIM_CH_4) && (cfg->edge == TIM_IC_BOTH_EDGES)) ||
        ((cfg->edge != TIM_IC_RISING) && (cfg->edge != TIM_IC_FALLING) &&
         (cfg->edge != TIM_IC_BOTH_EDGES)) || (cfg->prescaler > 3U) || (cfg->filter > 15U)) {
        return MH_ERR_PARAM;
    }

    channel_index = (uint32_t)channel - 1UL;
    capture_shift = (channel_index & 1UL) * 8UL;
    enable_shift = channel_index * TIM_CCER_CH_WIDTH;
    mode_reg = (channel <= TIM_CH_2) ? &tim->ccmr1 : &tim->ccmr2;
    ccmr = (uint32_t)cfg->input | ((uint32_t)cfg->prescaler << 2U) |
           ((uint32_t)cfg->filter << 4U);

    if (advanced && (channel != TIM_CH_4)) {
        disable_mask |= MH_BIT(2U);
    }
    if (advanced && (channel == TIM_CH_4)) {
        polarity_mask = TIM_CCER_CCP_MASK;
    }
    MH_REG_CLR(tim->ccer, disable_mask << enable_shift);
    MH_REG_MOD(*mode_reg, 0xFFUL << capture_shift, ccmr << capture_shift);
    MH_REG_MOD(tim->ccer, polarity_mask << enable_shift,
               ((uint32_t)cfg->edge | TIM_CCER_CCE_MASK) << enable_shift);
    return MH_OK;
}

mh_status_t tim_capture_get(const tim_reg_t *tim, tim_channel_t channel, uint32_t *value)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if ((value == NULL) || (channel < TIM_CH_1) || ((uint32_t)channel > tim_channel_count(tim))) {
        return MH_ERR_PARAM;
    }

    switch (channel) {
    case TIM_CH_1:
        *value = tim->ccr1;
        break;
    case TIM_CH_2:
        *value = tim->ccr2;
        break;
    case TIM_CH_3:
        *value = tim->ccr3;
        break;
    default:
        *value = tim->ccr4;
        break;
    }
    return MH_OK;
}

static tim_dma_mask_t tim_dma_request_mask(const tim_reg_t *tim)
{
    if (tim_is_advanced(tim)) {
        return TIM_DMA_UPDATE | TIM_DMA_CC1 | TIM_DMA_CC2 | TIM_DMA_CC3 | TIM_DMA_CC4 |
               TIM_DMA_COM | TIM_DMA_TRIGGER;
    }
    if ((tim == TIM2) || (tim == TIM3) || (tim == TIM4) || (tim == TIM5)) {
        return TIM_DMA_UPDATE | TIM_DMA_CC1 | TIM_DMA_CC2 | TIM_DMA_CC3 | TIM_DMA_CC4 |
               TIM_DMA_TRIGGER;
    }
    return ((tim == TIM6) || (tim == TIM7)) ? TIM_DMA_UPDATE : 0U;
}

void tim_dma_enable(tim_reg_t *tim, tim_dma_mask_t requests)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_SET(tim->dier, requests & tim_dma_request_mask(tim));
    }
}

void tim_dma_disable(tim_reg_t *tim, tim_dma_mask_t requests)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_CLR(tim->dier, requests & tim_dma_request_mask(tim));
    }
}

mh_status_t tim_dma_burst_config(tim_reg_t *tim, uint8_t register_index, uint8_t count)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if ((tim_channel_count(tim) != 4U) || (register_index > 18U) ||
        (count == 0U) || (count > 18U)) {
        return MH_ERR_PARAM;
    }

    tim->dcr = (uint16_t)(register_index | ((uint16_t)(count - 1U) << 8U));
    return MH_OK;
}

mh_status_t tim_break_config(tim_reg_t *tim, const tim_break_cfg_t *cfg)
{
    const uint16_t lock_mask = (uint16_t)(0x3U << 8U);

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (!tim_is_advanced(tim) || (cfg == NULL) || (cfg->lock_level > 3U)) {
        return MH_ERR_PARAM;
    }
    if ((tim->bdtr & (TIM_BDTR_MOE_MASK | lock_mask)) != 0U) {
        return MH_ERR_BUSY;
    }

    tim->bdtr = (uint16_t)(cfg->dead_time | ((uint16_t)cfg->lock_level << 8U) |
                           (cfg->idle_off_state ? MH_BIT(10U) : 0U) |
                           (cfg->run_off_state ? MH_BIT(11U) : 0U) |
                           (cfg->break_enable ? MH_BIT(12U) : 0U) |
                           (cfg->break_active_high ? MH_BIT(13U) : 0U) |
                           (cfg->automatic_output_enable ? MH_BIT(14U) : 0U));
    return MH_OK;
}

mh_status_t tim_oc_complementary_config(tim_reg_t *tim, tim_channel_t channel,
                                        bool active_low, bool enable)
{
    uint32_t shift;
    uint16_t ccmr;
    uint16_t polarity_mask;
    uint16_t enable_mask;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (!tim_is_advanced(tim) || (channel < TIM_CH_1) || (channel > TIM_CH_3)) {
        return MH_ERR_PARAM;
    }

    ccmr = (channel <= TIM_CH_2) ? tim->ccmr1 : tim->ccmr2;
    if ((ccmr & (TIM_CCMR_CCS_MASK << ((channel == TIM_CH_2) ? 8U : 0U))) != 0U) {
        return MH_ERR_BUSY;
    }

    shift = ((uint32_t)channel - 1UL) * TIM_CCER_CH_WIDTH;
    enable_mask = (uint16_t)(MH_BIT(2U) << shift);
    polarity_mask = (uint16_t)(MH_BIT(3U) << shift);
    MH_REG_MOD(tim->ccer, enable_mask | polarity_mask,
               (active_low ? polarity_mask : 0U) | (enable ? enable_mask : 0U));
    return MH_OK;
}

mh_status_t tim_deinit(tim_reg_t *tim)
{
    static const struct {
        uintptr_t base;
        uint32_t reset_mask;
        bool apb2;
    } timers[] = {
        {TIM1_BASE, RCC_APB2_TIM1, true},
        {TIM2_BASE, RCC_APB1_TIM2, false},
        {TIM3_BASE, RCC_APB1_TIM3, false},
        {TIM4_BASE, RCC_APB1_TIM4, false},
        {TIM5_BASE, RCC_APB1_TIM5, false},
        {TIM6_BASE, RCC_APB1_TIM6, false},
        {TIM7_BASE, RCC_APB1_TIM7, false},
        {TIM8_BASE, RCC_APB2_TIM8, true},
        {TIM9_BASE, RCC_APB2_TIM9, true},
        {TIM10_BASE, RCC_APB2_TIM10, true},
        {TIM11_BASE, RCC_APB2_TIM11, true},
        {TIM12_BASE, RCC_APB1_TIM12, false},
        {TIM13_BASE, RCC_APB1_TIM13, false},
        {TIM14_BASE, RCC_APB1_TIM14, false},
        {TIM20_BASE, RCC_APB2_TIM20, true}
    };
    size_t index;

    for (index = 0U; index < sizeof(timers) / sizeof(timers[0]); index++) {
        if (timers[index].base == (uintptr_t)tim) {
            if (timers[index].apb2) {
                rcc_apb2_reset_enable(timers[index].reset_mask);
                rcc_apb2_reset_disable(timers[index].reset_mask);
            } else {
                rcc_apb1_reset_enable(timers[index].reset_mask);
                rcc_apb1_reset_disable(timers[index].reset_mask);
            }
            return MH_OK;
        }
    }
    return MH_ERR_PARAM;
}

#define TIM_CR1_UDIS_MASK    MH_BIT(1U)
#define TIM_CR1_URS_MASK     MH_BIT(2U)
#define TIM_CR1_OPM_MASK     MH_BIT(3U)
#define TIM_CR1_CMS_DIR_MASK (0x0070U)
#define TIM_CR1_CKD_MASK     (0x0300U)
#define TIM_CR2_CCPC_MASK    MH_BIT(0U)
#define TIM_CR2_CCUS_MASK    MH_BIT(2U)
#define TIM_CR2_CCDS_MASK    MH_BIT(3U)
#define TIM_CR2_MMS_MASK     (0x0070U)
#define TIM_CR2_TI1S_MASK    MH_BIT(7U)
#define TIM_SMCR_SMS_MASK    (0x0007U)
#define TIM_SMCR_TS_MASK     (0x0070U)
#define TIM_SMCR_MSM_MASK    MH_BIT(7U)
#define TIM_SMCR_ETF_POS     (8U)
#define TIM_SMCR_ETF_MASK    (0x0F00U)
#define TIM_SMCR_ETPS_MASK   (0x3000U)
#define TIM_SMCR_ECE_MASK    MH_BIT(14U)
#define TIM_SMCR_ETP_MASK    MH_BIT(15U)
#define TIM_CCMR_OCFE_MASK   MH_BIT(2U)
#define TIM_CCMR_OCM_MASK    (0x0070U)
#define TIM_CCMR_OCCE_MASK   MH_BIT(7U)
#define TIM_CCMR_ICPSC_MASK  (0x000CU)

static __IO uint16_t *tim_ccmr_reg_get(tim_reg_t *tim, tim_channel_t ch, uint32_t *shift)
{
    if ((ch == TIM_CH_1) || (ch == TIM_CH_2)) {
        *shift = (ch == TIM_CH_2) ? 8UL : 0UL;
        return &tim->ccmr1;
    }
    if ((ch == TIM_CH_3) || (ch == TIM_CH_4)) {
        *shift = (ch == TIM_CH_4) ? 8UL : 0UL;
        return &tim->ccmr2;
    }
    return NULL;
}

void tim_counter_mode_set(tim_reg_t *tim, tim_counter_mode_t mode)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->cr1, TIM_CR1_CMS_DIR_MASK, (uint16_t)mode & TIM_CR1_CMS_DIR_MASK);
    }
}

void tim_update_disable_set(tim_reg_t *tim, bool disable)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->cr1, TIM_CR1_UDIS_MASK, disable ? TIM_CR1_UDIS_MASK : 0U);
    }
}

void tim_update_request_source_set(tim_reg_t *tim, tim_update_src_t src)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->cr1, TIM_CR1_URS_MASK, (uint16_t)src & TIM_CR1_URS_MASK);
    }
}

void tim_one_pulse_mode_set(tim_reg_t *tim, tim_opm_t mode)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->cr1, TIM_CR1_OPM_MASK, (uint16_t)mode & TIM_CR1_OPM_MASK);
    }
}

void tim_clock_div_set(tim_reg_t *tim, tim_ckd_t ckd)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->cr1, TIM_CR1_CKD_MASK, (uint16_t)ckd & TIM_CR1_CKD_MASK);
    }
}

void tim_oc_mode_set(tim_reg_t *tim, tim_channel_t ch, tim_oc_mode_t mode)
{
    uint32_t shift;
    __IO uint16_t *ccmr;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return;
    }
    ccmr = tim_ccmr_reg_get(tim, ch, &shift);
    if (ccmr == NULL) {
        return;
    }

    tim->ccer &= (uint16_t)(~(TIM_CCER_CCE_MASK << (((uint32_t)ch - 1UL) * TIM_CCER_CH_WIDTH)));
    MH_REG_MOD(*ccmr, (uint16_t)(TIM_CCMR_OCM_MASK << shift),
               (uint16_t)(((uint16_t)mode & TIM_CCMR_OCM_MASK) << shift));
}

void tim_forced_oc_set(tim_reg_t *tim, tim_channel_t ch, tim_forced_oc_t forced)
{
    uint32_t shift;
    __IO uint16_t *ccmr;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return;
    }
    ccmr = tim_ccmr_reg_get(tim, ch, &shift);
    if (ccmr != NULL) {
        MH_REG_MOD(*ccmr, (uint16_t)(TIM_CCMR_OCM_MASK << shift),
                   (uint16_t)(((uint16_t)forced & TIM_CCMR_OCM_MASK) << shift));
    }
}

void tim_oc_fast_enable(tim_reg_t *tim, tim_channel_t ch)
{
    uint32_t shift;
    __IO uint16_t *ccmr;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return;
    }
    ccmr = tim_ccmr_reg_get(tim, ch, &shift);
    if (ccmr != NULL) {
        MH_REG_SET(*ccmr, (uint16_t)(TIM_CCMR_OCFE_MASK << shift));
    }
}

void tim_oc_fast_disable(tim_reg_t *tim, tim_channel_t ch)
{
    uint32_t shift;
    __IO uint16_t *ccmr;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return;
    }
    ccmr = tim_ccmr_reg_get(tim, ch, &shift);
    if (ccmr != NULL) {
        MH_REG_CLR(*ccmr, (uint16_t)(TIM_CCMR_OCFE_MASK << shift));
    }
}

void tim_oc_clear_ref_enable(tim_reg_t *tim, tim_channel_t ch)
{
    uint32_t shift;
    __IO uint16_t *ccmr;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return;
    }
    ccmr = tim_ccmr_reg_get(tim, ch, &shift);
    if (ccmr != NULL) {
        MH_REG_SET(*ccmr, (uint16_t)(TIM_CCMR_OCCE_MASK << shift));
    }
}

void tim_oc_clear_ref_disable(tim_reg_t *tim, tim_channel_t ch)
{
    uint32_t shift;
    __IO uint16_t *ccmr;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return;
    }
    ccmr = tim_ccmr_reg_get(tim, ch, &shift);
    if (ccmr != NULL) {
        MH_REG_CLR(*ccmr, (uint16_t)(TIM_CCMR_OCCE_MASK << shift));
    }
}

void tim_oc_polarity_set(tim_reg_t *tim, tim_channel_t ch, tim_oc_polarity_t polarity)
{
    uint32_t shift;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if ((tim == NULL) || (ch < TIM_CH_1) || (ch > TIM_CH_4)) {
        return;
    }
    shift = ((uint32_t)ch - 1UL) * TIM_CCER_CH_WIDTH;
    MH_REG_MOD(tim->ccer, (uint16_t)(TIM_CCER_CCP_MASK << shift),
               (uint16_t)(((uint16_t)polarity & TIM_CCER_CCP_MASK) << shift));
}

void tim_oc_n_polarity_set(tim_reg_t *tim, tim_channel_t ch, tim_oc_polarity_t polarity)
{
    uint32_t shift;
    uint16_t mask;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if ((tim == NULL) || (ch < TIM_CH_1) || (ch > TIM_CH_3)) {
        return;
    }
    shift = ((uint32_t)ch - 1UL) * TIM_CCER_CH_WIDTH;
    mask  = (uint16_t)(MH_BIT(3U) << shift);
    MH_REG_MOD(tim->ccer, mask, (polarity == TIM_OC_POLARITY_LOW) ? mask : 0U);
}

void tim_cc_enable(tim_reg_t *tim, tim_channel_t ch)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if ((tim != NULL) && (ch >= TIM_CH_1) && (ch <= TIM_CH_4)) {
        MH_REG_SET(tim->ccer, (uint16_t)(TIM_CCER_CCE_MASK << (((uint32_t)ch - 1UL) * TIM_CCER_CH_WIDTH)));
    }
}

void tim_cc_disable(tim_reg_t *tim, tim_channel_t ch)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if ((tim != NULL) && (ch >= TIM_CH_1) && (ch <= TIM_CH_4)) {
        MH_REG_CLR(tim->ccer, (uint16_t)(TIM_CCER_CCE_MASK << (((uint32_t)ch - 1UL) * TIM_CCER_CH_WIDTH)));
    }
}

void tim_cc_n_enable(tim_reg_t *tim, tim_channel_t ch)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if ((tim != NULL) && (ch >= TIM_CH_1) && (ch <= TIM_CH_3)) {
        MH_REG_SET(tim->ccer, (uint16_t)(MH_BIT(2U) << (((uint32_t)ch - 1UL) * TIM_CCER_CH_WIDTH)));
    }
}

void tim_cc_n_disable(tim_reg_t *tim, tim_channel_t ch)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if ((tim != NULL) && (ch >= TIM_CH_1) && (ch <= TIM_CH_3)) {
        MH_REG_CLR(tim->ccer, (uint16_t)(MH_BIT(2U) << (((uint32_t)ch - 1UL) * TIM_CCER_CH_WIDTH)));
    }
}

mh_status_t tim_pwmi_config(tim_reg_t *tim, tim_channel_t channel, const tim_ic_cfg_t *cfg)
{
    tim_ic_cfg_t other;
    tim_channel_t other_ch;
    mh_status_t status;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if ((cfg == NULL) || ((channel != TIM_CH_1) && (channel != TIM_CH_2))) {
        return MH_ERR_PARAM;
    }

    status = tim_ic_init(tim, channel, cfg);
    if (status != MH_OK) {
        return status;
    }

    other = *cfg;
    other.edge  = (cfg->edge == TIM_IC_RISING) ? TIM_IC_FALLING : TIM_IC_RISING;
    other.input = (cfg->input == TIM_IC_DIRECT) ? TIM_IC_INDIRECT : TIM_IC_DIRECT;
    other_ch    = (channel == TIM_CH_1) ? TIM_CH_2 : TIM_CH_1;
    return tim_ic_init(tim, other_ch, &other);
}

void tim_ic_prescaler_set(tim_reg_t *tim, tim_channel_t ch, uint8_t prescaler)
{
    uint32_t shift;
    __IO uint16_t *ccmr;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if ((tim == NULL) || (prescaler > 3U)) {
        return;
    }
    ccmr = tim_ccmr_reg_get(tim, ch, &shift);
    if (ccmr != NULL) {
        MH_REG_MOD(*ccmr, (uint16_t)(TIM_CCMR_ICPSC_MASK << shift),
                   (uint16_t)(((uint16_t)prescaler << 2U) << shift));
    }
}

void tim_break_cfg_default(tim_break_cfg_t *cfg)
{
    if (cfg != NULL) {
        cfg->dead_time               = 0U;
        cfg->lock_level              = 0U;
        cfg->idle_off_state          = false;
        cfg->run_off_state           = false;
        cfg->break_enable            = false;
        cfg->break_active_high       = false;
        cfg->automatic_output_enable = false;
    }
}

void tim_com_select(tim_reg_t *tim, bool trigger_com)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->cr2, TIM_CR2_CCUS_MASK, trigger_com ? TIM_CR2_CCUS_MASK : 0U);
    }
}

void tim_cc_preload_control(tim_reg_t *tim, bool enable)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->cr2, TIM_CR2_CCPC_MASK, enable ? TIM_CR2_CCPC_MASK : 0U);
    }
}

void tim_event_generate(tim_reg_t *tim, tim_event_mask_t events)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->egr = events;
    }
}

void tim_cc_dma_select(tim_reg_t *tim, bool on_update)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->cr2, TIM_CR2_CCDS_MASK, on_update ? TIM_CR2_CCDS_MASK : 0U);
    }
}

void tim_internal_clock_config(tim_reg_t *tim)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_CLR(tim->smcr, TIM_SMCR_SMS_MASK);
    }
}

void tim_itrx_ext_clock_config(tim_reg_t *tim, tim_ts_t input_trigger)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim_input_trigger_set(tim, input_trigger);
        MH_REG_MOD(tim->smcr, TIM_SMCR_SMS_MASK, (uint16_t)TIM_SLAVE_MODE_EXT1);
    }
}

void tim_tix_ext_clock_config(tim_reg_t *tim, tim_ti_ext_clk_t clk_src,
                              tim_ic_edge_t edge, uint8_t filter)
{
    tim_ic_cfg_t ic;
    tim_channel_t ch;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return;
    }
    tim_ic_cfg_default(&ic);
    ic.edge   = edge;
    ic.filter = filter;
    ch        = (clk_src == TIM_TI_EXT_CLK_TI2) ? TIM_CH_2 : TIM_CH_1;
    (void)tim_ic_init(tim, ch, &ic);
    tim_input_trigger_set(tim, (tim_ts_t)clk_src);
    MH_REG_MOD(tim->smcr, TIM_SMCR_SMS_MASK, (uint16_t)TIM_SLAVE_MODE_EXT1);
}

void tim_etr_clock_mode1_config(tim_reg_t *tim, tim_etr_psc_t psc,
                                tim_etr_pol_t pol, uint8_t filter)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim_etr_config(tim, psc, pol, filter);
        MH_REG_MOD(tim->smcr, TIM_SMCR_SMS_MASK | TIM_SMCR_TS_MASK,
                   (uint16_t)TIM_SLAVE_MODE_EXT1 | (uint16_t)TIM_TS_ETRF);
    }
}

void tim_etr_clock_mode2_config(tim_reg_t *tim, tim_etr_psc_t psc,
                                tim_etr_pol_t pol, uint8_t filter)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim_etr_config(tim, psc, pol, filter);
        MH_REG_SET(tim->smcr, TIM_SMCR_ECE_MASK);
    }
}

void tim_input_trigger_set(tim_reg_t *tim, tim_ts_t trigger)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->smcr, TIM_SMCR_TS_MASK, (uint16_t)trigger & TIM_SMCR_TS_MASK);
    }
}

void tim_output_trigger_set(tim_reg_t *tim, tim_trgo_t trgo)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->cr2, TIM_CR2_MMS_MASK, (uint16_t)trgo & TIM_CR2_MMS_MASK);
    }
}

void tim_slave_mode_set(tim_reg_t *tim, tim_slave_mode_t mode)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->smcr, TIM_SMCR_SMS_MASK, (uint16_t)mode & TIM_SMCR_SMS_MASK);
    }
}

void tim_master_slave_mode_set(tim_reg_t *tim, bool enable)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->smcr, TIM_SMCR_MSM_MASK, enable ? TIM_SMCR_MSM_MASK : 0U);
    }
}

void tim_etr_config(tim_reg_t *tim, tim_etr_psc_t psc, tim_etr_pol_t pol, uint8_t filter)
{
    uint16_t val;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return;
    }
    val = (uint16_t)(((uint16_t)psc & TIM_SMCR_ETPS_MASK) |
                     ((uint16_t)pol & TIM_SMCR_ETP_MASK) |
                     (uint16_t)MH_FIELD_PREP(TIM_SMCR_ETF_MASK, TIM_SMCR_ETF_POS, filter));
    MH_REG_MOD(tim->smcr, TIM_SMCR_ETPS_MASK | TIM_SMCR_ETP_MASK | TIM_SMCR_ETF_MASK, val);
}

void tim_encoder_interface_config(tim_reg_t *tim, tim_encoder_mode_t mode,
                                  tim_ic_edge_t ic1_edge, tim_ic_edge_t ic2_edge)
{
    uint16_t ccer_mask;
    uint16_t ccer_val;

    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim == NULL) {
        return;
    }

    MH_REG_MOD(tim->smcr, TIM_SMCR_SMS_MASK, (uint16_t)mode & TIM_SMCR_SMS_MASK);
    MH_REG_MOD(tim->ccmr1, 0x0303U, 0x0101U);

    ccer_mask = (uint16_t)((TIM_CCER_CCP_MASK | MH_BIT(3U)) |
                           ((TIM_CCER_CCP_MASK | MH_BIT(3U)) << 4U));
    ccer_val  = (uint16_t)(((uint16_t)ic1_edge & (TIM_CCER_CCP_MASK | MH_BIT(3U))) |
                           (((uint16_t)ic2_edge & (TIM_CCER_CCP_MASK | MH_BIT(3U))) << 4U));
    MH_REG_MOD(tim->ccer, ccer_mask, ccer_val);
}

void tim_hall_sensor_enable(tim_reg_t *tim)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_SET(tim->cr2, TIM_CR2_TI1S_MASK);
    }
}

void tim_hall_sensor_disable(tim_reg_t *tim)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_CLR(tim->cr2, TIM_CR2_TI1S_MASK);
    }
}

void tim_remap_config(tim_reg_t *tim, uint16_t remap)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        tim->or_reg = remap;
    }
}

#define TIM_SMCR_OCCS_MASK MH_BIT(3U)

void tim_ocref_clear_source_set(tim_reg_t *tim, tim_ocref_clear_src_t src)
{
    MH_ASSERT(TIM_INSTANCE_VALID(tim));
    if (tim != NULL) {
        MH_REG_MOD(tim->smcr, TIM_SMCR_OCCS_MASK, (uint16_t)src & TIM_SMCR_OCCS_MASK);
    }
}
