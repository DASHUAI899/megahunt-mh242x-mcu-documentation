/**
 * @file    mh242x_rcc.c
 * @brief   Reset and Clock Control (RCC) driver implementation for MH242x series MCUs.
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

#include "mh242x_rcc.h"

static const uint8_t s_ahb_div_shift[16] = {
    0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U,
    1U, 2U, 3U, 4U, 6U, 7U, 8U, 9U
};

static const uint8_t s_apb_div_shift[8] = {
    0U, 0U, 0U, 0U, 1U, 2U, 3U, 4U
};

void rcc_deinit(void)
{
    MH_REG_SET(RCC->cr, RCC_CR_HSION_MASK);
    RCC->cfgr = 0x00000000UL;
    MH_REG_CLR(RCC->cr, RCC_CR_HSEON_MASK | RCC_CR_CSSON_MASK | RCC_CR_PLLON_MASK |
                            RCC_CR_PLLI2SON_MASK);
    RCC->pllcfgr = 0x24003010UL;
    MH_REG_CLR(RCC->cr, RCC_CR_HSEBYP_MASK);
    RCC->cir = 0x00000000UL;
}

void rcc_hsi_enable(void)
{
    MH_REG_SET(RCC->cr, RCC_CR_HSION_MASK);
}

void rcc_hsi_disable(void)
{
    MH_REG_CLR(RCC->cr, RCC_CR_HSION_MASK);
}

void rcc_hse_enable(void)
{
    MH_REG_SET(RCC->cr, RCC_CR_HSEON_MASK);
}

void rcc_hse_disable(void)
{
    MH_REG_CLR(RCC->cr, RCC_CR_HSEON_MASK);
}

void rcc_hse_bypass_enable(void)
{
    MH_REG_SET(RCC->cr, RCC_CR_HSEBYP_MASK);
}

void rcc_hse_bypass_disable(void)
{
    MH_REG_CLR(RCC->cr, RCC_CR_HSEBYP_MASK);
}

void rcc_lsi_enable(void)
{
    MH_REG_SET(RCC->csr, RCC_CSR_LSION_MASK);
}

void rcc_lsi_disable(void)
{
    MH_REG_CLR(RCC->csr, RCC_CSR_LSION_MASK);
}

void rcc_lse_enable(void)
{
    MH_REG_SET(RCC->bdcr, RCC_BDCR_LSEON_MASK);
}

void rcc_lse_disable(void)
{
    MH_REG_CLR(RCC->bdcr, RCC_BDCR_LSEON_MASK);
}

void rcc_pll_cfg_default(rcc_pll_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    cfg->source = RCC_PLL_SRC_HSE;
    cfg->m      = 25U;
    cfg->n      = 480U;
    cfg->p      = 2U;
    cfg->q      = 10U;
}

mh_status_t rcc_pll_config(const rcc_pll_cfg_t *cfg)
{
    uint32_t pllp_bits;

    if (cfg == NULL) {
        return MH_ERR_PARAM;
    }
    if ((cfg->m < 2U) || (cfg->m > 63U) || (cfg->n < 50U) || (cfg->n > 511U) ||
        (cfg->q < 2U) || (cfg->q > 15U)) {
        return MH_ERR_PARAM;
    }

    switch (cfg->p) {
    case 2U:
        pllp_bits = 0UL;
        break;
    case 4U:
        pllp_bits = 1UL;
        break;
    case 6U:
        pllp_bits = 2UL;
        break;
    case 8U:
        pllp_bits = 3UL;
        break;
    default:
        return MH_ERR_PARAM;
    }

    RCC->pllcfgr = ((cfg->m << RCC_PLLCFGR_PLLM_POS) & RCC_PLLCFGR_PLLM_MASK) |
                   ((cfg->n << RCC_PLLCFGR_PLLN_POS) & RCC_PLLCFGR_PLLN_MASK) |
                   ((pllp_bits << RCC_PLLCFGR_PLLP_POS) & RCC_PLLCFGR_PLLP_MASK) |
                   (((uint32_t)cfg->source << RCC_PLLCFGR_PLLSRC_POS) & RCC_PLLCFGR_PLLSRC_MASK) |
                   ((cfg->q << RCC_PLLCFGR_PLLQ_POS) & RCC_PLLCFGR_PLLQ_MASK);

    return MH_OK;
}

void rcc_pll_enable(void)
{
    MH_REG_SET(RCC->cr, RCC_CR_PLLON_MASK);
}

void rcc_pll_disable(void)
{
    MH_REG_CLR(RCC->cr, RCC_CR_PLLON_MASK);
}

void rcc_sysclk_source_set(rcc_sysclk_src_t source)
{
    MH_REG_MOD(RCC->cfgr, RCC_CFGR_SW_MASK, ((uint32_t)source << RCC_CFGR_SW_POS));
}

rcc_sysclk_src_t rcc_sysclk_source_get(void)
{
    uint32_t sws = (RCC->cfgr & RCC_CFGR_SWS_MASK) >> RCC_CFGR_SWS_POS;
    return (rcc_sysclk_src_t)sws;
}

void rcc_hclk_prescaler_set(rcc_hclk_div_t div)
{
    MH_REG_MOD(RCC->cfgr, RCC_CFGR_HPRE_MASK, ((uint32_t)div << RCC_CFGR_HPRE_POS));
}

void rcc_pclk1_prescaler_set(rcc_pclk_div_t div)
{
    MH_REG_MOD(RCC->cfgr, RCC_CFGR_PPRE1_MASK, ((uint32_t)div << RCC_CFGR_PPRE1_POS));
}

void rcc_pclk2_prescaler_set(rcc_pclk_div_t div)
{
    MH_REG_MOD(RCC->cfgr, RCC_CFGR_PPRE2_MASK, ((uint32_t)div << RCC_CFGR_PPRE2_POS));
}

bool rcc_flag_get(rcc_flag_t flag)
{
    switch (flag) {
    case RCC_FLAG_HSIRDY:
        return (RCC->cr & RCC_CR_HSIRDY_MASK) != 0UL;
    case RCC_FLAG_HSERDY:
        return (RCC->cr & RCC_CR_HSERDY_MASK) != 0UL;
    case RCC_FLAG_PLLRDY:
        return (RCC->cr & RCC_CR_PLLRDY_MASK) != 0UL;
    case RCC_FLAG_LSERDY:
        return (RCC->bdcr & RCC_BDCR_LSERDY_MASK) != 0UL;
    case RCC_FLAG_LSIRDY:
        return (RCC->csr & RCC_CSR_LSIRDY_MASK) != 0UL;
    case RCC_FLAG_PLLI2SRDY:
        return (RCC->cr & MH_BIT(27U)) != 0UL;
    default:
        return false;
    }
}

void rcc_plli2s_config(uint32_t plli2sn, uint32_t plli2sr, uint32_t plli2sq)
{
    RCC->plli2scfgr = ((plli2sn & 0x1FFUL) << 6U) |
                      ((plli2sq & 0x0FUL) << 24U) |
                      ((plli2sr & 0x07UL) << 28U);
}

void rcc_plli2s_enable(void)
{
    MH_REG_SET(RCC->cr, MH_BIT(26U));
}

void rcc_plli2s_disable(void)
{
    MH_REG_CLR(RCC->cr, MH_BIT(26U));
}

void rcc_i2s_clock_source_set(bool use_ext_clk)
{
    if (use_ext_clk) {
        MH_REG_SET(RCC->cfgr, MH_BIT(23U));
    } else {
        MH_REG_CLR(RCC->cfgr, MH_BIT(23U));
    }
}

void rcc_flag_wait(rcc_flag_t flag, bool expected)
{
    while (rcc_flag_get(flag) != expected) {
    }
}

void rcc_ahb1_clock_enable(uint32_t periph)
{
    MH_REG_SET(RCC->ahb1enr, periph);
}

void rcc_ahb1_clock_disable(uint32_t periph)
{
    MH_REG_CLR(RCC->ahb1enr, periph);
}

void rcc_ahb2_clock_enable(uint32_t periph)
{
    MH_REG_SET(RCC->ahb2enr, periph);
}

void rcc_ahb2_clock_disable(uint32_t periph)
{
    MH_REG_CLR(RCC->ahb2enr, periph);
}

void rcc_ahb3_clock_enable(uint32_t periph)
{
    MH_REG_SET(RCC->ahb3enr, periph);
}

void rcc_ahb3_clock_disable(uint32_t periph)
{
    MH_REG_CLR(RCC->ahb3enr, periph);
}

void rcc_ahb4_clock_enable(uint32_t periph)
{
    MH_REG_SET(RCC->cr3, periph);
}

void rcc_ahb4_clock_disable(uint32_t periph)
{
    MH_REG_CLR(RCC->cr3, periph);
}

void rcc_apb1_clock_enable(uint32_t periph)
{
    MH_REG_SET(RCC->apb1enr, periph);
}

void rcc_apb1_clock_disable(uint32_t periph)
{
    MH_REG_CLR(RCC->apb1enr, periph);
}

void rcc_apb2_clock_enable(uint32_t periph)
{
    MH_REG_SET(RCC->apb2enr, periph);
}

void rcc_apb2_clock_disable(uint32_t periph)
{
    MH_REG_CLR(RCC->apb2enr, periph);
}

void rcc_ahb1_reset_enable(uint32_t periph)
{
    MH_REG_SET(RCC->ahb1rstr, periph);
}

void rcc_ahb1_reset_disable(uint32_t periph)
{
    MH_REG_CLR(RCC->ahb1rstr, periph);
}

void rcc_ahb2_reset_enable(uint32_t periph)
{
    MH_REG_SET(RCC->ahb2rstr, periph);
}

void rcc_ahb2_reset_disable(uint32_t periph)
{
    MH_REG_CLR(RCC->ahb2rstr, periph);
}

void rcc_ahb3_reset_enable(uint32_t periph)
{
    MH_REG_SET(RCC->ahb3rstr, periph);
}

void rcc_ahb3_reset_disable(uint32_t periph)
{
    MH_REG_CLR(RCC->ahb3rstr, periph);
}

#define RCC_AHB4_RST_SHIFT        (8U)
#define RCC_CFGR_MCO1_MASK        (0x3UL << 21U)
#define RCC_CFGR_MCO1PRE_POS      (24U)
#define RCC_CFGR_MCO1PRE_MASK     (0x7UL << RCC_CFGR_MCO1PRE_POS)
#define RCC_CFGR_MCO2PRE_POS      (27U)
#define RCC_CFGR_MCO2PRE_MASK     (0x7UL << RCC_CFGR_MCO2PRE_POS)
#define RCC_CFGR_MCO2_POS         (30U)
#define RCC_CFGR_MCO2_MASK        (0x3UL << RCC_CFGR_MCO2_POS)
#define RCC_BDCR_RTCSEL_MASK      (0x3UL << 8U)
#define RCC_BDCR_RTCEN_MASK       MH_BIT(15U)
#define RCC_CR2_CRYPT_EN_MASK     MH_BIT(0U)
#define MHSYSCFG_UNLOCK_KEY       (0xCDED3526UL)
#define MHSYSCFG_SSC_CLK_DIV_MASK (0x0CUL)

void rcc_ahb4_reset_enable(uint32_t periph)
{
    MH_REG_SET(RCC->cr3, periph << RCC_AHB4_RST_SHIFT);
}

void rcc_ahb4_reset_disable(uint32_t periph)
{
    MH_REG_CLR(RCC->cr3, periph << RCC_AHB4_RST_SHIFT);
}

void rcc_apb1_reset_enable(uint32_t periph)
{
    MH_REG_SET(RCC->apb1rstr, periph);
}

void rcc_apb1_reset_disable(uint32_t periph)
{
    MH_REG_CLR(RCC->apb1rstr, periph);
}

void rcc_apb2_reset_enable(uint32_t periph)
{
    MH_REG_SET(RCC->apb2rstr, periph);
}

void rcc_apb2_reset_disable(uint32_t periph)
{
    MH_REG_CLR(RCC->apb2rstr, periph);
}

void rcc_clocks_get(rcc_clocks_t *clocks)
{
    uint32_t sws;
    uint32_t hpre_idx;
    uint32_t ppre1_idx;
    uint32_t ppre2_idx;

    MH_ASSERT(clocks != NULL);
    if (clocks == NULL) {
        return;
    }

    sws = (RCC->cfgr & RCC_CFGR_SWS_MASK) >> RCC_CFGR_SWS_POS;
    switch (sws) {
    case 0UL:
        clocks->sysclk = HSI_VALUE;
        break;
    case 1UL:
        clocks->sysclk = HSE_VALUE;
        break;
    case 2UL: {
        uint32_t src  = (RCC->pllcfgr & RCC_PLLCFGR_PLLSRC_MASK) >> RCC_PLLCFGR_PLLSRC_POS;
        uint32_t pllm = (RCC->pllcfgr & RCC_PLLCFGR_PLLM_MASK) >> RCC_PLLCFGR_PLLM_POS;
        uint32_t plln = (RCC->pllcfgr & RCC_PLLCFGR_PLLN_MASK) >> RCC_PLLCFGR_PLLN_POS;
        uint32_t pllp = (((RCC->pllcfgr & RCC_PLLCFGR_PLLP_MASK) >> RCC_PLLCFGR_PLLP_POS) + 1UL) * 2UL;
        uint32_t fin  = (src != 0UL) ? HSE_VALUE : HSI_VALUE;

        if (pllm == 0UL) {
            pllm = 1UL;
        }
        clocks->sysclk = (uint32_t)(((uint64_t)fin * (uint64_t)plln) /
                                    ((uint64_t)pllm * (uint64_t)pllp));
        break;
    }
    default:
        clocks->sysclk = HSI_VALUE;
        break;
    }

    hpre_idx  = (RCC->cfgr & RCC_CFGR_HPRE_MASK) >> RCC_CFGR_HPRE_POS;
    ppre1_idx = (RCC->cfgr & RCC_CFGR_PPRE1_MASK) >> RCC_CFGR_PPRE1_POS;
    ppre2_idx = (RCC->cfgr & RCC_CFGR_PPRE2_MASK) >> RCC_CFGR_PPRE2_POS;

    clocks->hclk  = clocks->sysclk >> s_ahb_div_shift[hpre_idx];
    clocks->pclk1 = clocks->hclk >> s_apb_div_shift[ppre1_idx];
    clocks->pclk2 = clocks->hclk >> s_apb_div_shift[ppre2_idx];
}

void rcc_mco1_config(rcc_mco1_src_t source, rcc_mco_div_t div)
{
    uint32_t clr = RCC_CFGR_MCO1_MASK | RCC_CFGR_MCO1PRE_MASK;
    uint32_t set = ((uint32_t)source & RCC_CFGR_MCO1_MASK) |
                   MH_FIELD_PREP(RCC_CFGR_MCO1PRE_MASK, RCC_CFGR_MCO1PRE_POS, div);
    MH_REG_MOD(RCC->cfgr, clr, set);
}

void rcc_mco2_config(rcc_mco2_src_t source, rcc_mco_div_t div)
{
    uint32_t clr = RCC_CFGR_MCO2_MASK | RCC_CFGR_MCO2PRE_MASK;
    uint32_t set = MH_FIELD_PREP(RCC_CFGR_MCO2_MASK, RCC_CFGR_MCO2_POS, source) |
                   MH_FIELD_PREP(RCC_CFGR_MCO2PRE_MASK, RCC_CFGR_MCO2PRE_POS, div);
    MH_REG_MOD(RCC->cfgr, clr, set);
}

void rcc_rtc_clock_source_set(rcc_rtc_clk_src_t source)
{
    MH_REG_MOD(RCC->bdcr, RCC_BDCR_RTCSEL_MASK, (uint32_t)source & RCC_BDCR_RTCSEL_MASK);
}

void rcc_rtc_clock_enable(void)
{
    MH_REG_SET(RCC->bdcr, RCC_BDCR_RTCEN_MASK);
}

void rcc_rtc_clock_disable(void)
{
    MH_REG_CLR(RCC->bdcr, RCC_BDCR_RTCEN_MASK);
}

void rcc_crypt_clock_config(rcc_crypt_clk_div_t div)
{
    MH_REG_SET(RCC->cr2, RCC_CR2_CRYPT_EN_MASK);
    MHSYSCFG->syscfg_lock = MHSYSCFG_UNLOCK_KEY;
    MH_REG_MOD(MHSYSCFG->ssc_clk_en, MHSYSCFG_SSC_CLK_DIV_MASK,
               (uint32_t)div & MHSYSCFG_SSC_CLK_DIV_MASK);
}

#define RCC_CIR_READY_MASK (RCC_IT_LSIRDY | RCC_IT_LSERDY | RCC_IT_HSIRDY | RCC_IT_HSERDY | \
                            RCC_IT_PLLRDY | RCC_IT_PLLI2SRDY)
#define RCC_CIR_ENABLE_POS (8U)
#define RCC_CIR_CLEAR_POS  (16U)
#define RCC_CSR_RMVF_MASK  MH_BIT(24U)
#define RCC_BDCR_BDRST_MASK MH_BIT(16U)

void rcc_it_enable(rcc_it_mask_t sources)
{
    const uint32_t enables = RCC_CIR_READY_MASK << RCC_CIR_ENABLE_POS;

    RCC->cir = (RCC->cir & enables) | ((sources & RCC_CIR_READY_MASK) << RCC_CIR_ENABLE_POS);
}

void rcc_it_disable(rcc_it_mask_t sources)
{
    const uint32_t remaining = (RCC_CIR_READY_MASK & ~sources) << RCC_CIR_ENABLE_POS;

    RCC->cir = RCC->cir & remaining;
}

bool rcc_it_flag_get(rcc_it_mask_t sources)
{
    return (RCC->cir & sources & (RCC_CIR_READY_MASK | RCC_IT_CSS)) != 0UL;
}

void rcc_it_flag_clear(rcc_it_mask_t sources)
{
    uint32_t enables = RCC->cir & (RCC_CIR_READY_MASK << RCC_CIR_ENABLE_POS);
    uint32_t pending = sources & (RCC_CIR_READY_MASK | RCC_IT_CSS);

    RCC->cir = enables | (pending << RCC_CIR_CLEAR_POS);
}

void rcc_reset_flags_clear(void)
{
    MH_REG_SET(RCC->csr, RCC_CSR_RMVF_MASK);
}

void rcc_clock_security_enable(void)
{
    MH_REG_SET(RCC->cr, RCC_CR_CSSON_MASK);
}

void rcc_clock_security_disable(void)
{
    MH_REG_CLR(RCC->cr, RCC_CR_CSSON_MASK);
}

void rcc_backup_domain_reset(void)
{
    MH_REG_SET(RCC->bdcr, RCC_BDCR_BDRST_MASK);
    MH_REG_CLR(RCC->bdcr, RCC_BDCR_BDRST_MASK);
}

void rcc_hsi_calibration_set(uint8_t trim_val)
{
    MH_REG_MOD(RCC->cr, (0x1FUL << 3U), MH_FIELD_PREP((0x1FUL << 3U), 3U, trim_val));
}

void rcc_lse_high_drive_set(bool high_drive)
{
    if (high_drive) {
        MH_REG_SET(RCC->bdcr, MH_BIT(3U));
    } else {
        MH_REG_CLR(RCC->bdcr, MH_BIT(3U));
    }
}

void rcc_ahb1_lp_clock_enable(rcc_ahb1_periph_t periph)
{
    MH_REG_SET(RCC->ahb1lpenr, periph);
}

void rcc_ahb1_lp_clock_disable(rcc_ahb1_periph_t periph)
{
    MH_REG_CLR(RCC->ahb1lpenr, periph);
}

void rcc_ahb2_lp_clock_enable(rcc_ahb2_periph_t periph)
{
    MH_REG_SET(RCC->ahb2lpenr, periph);
}

void rcc_ahb2_lp_clock_disable(rcc_ahb2_periph_t periph)
{
    MH_REG_CLR(RCC->ahb2lpenr, periph);
}

void rcc_ahb3_lp_clock_enable(rcc_ahb3_periph_t periph)
{
    MH_REG_SET(RCC->ahb3lpenr, periph);
}

void rcc_ahb3_lp_clock_disable(rcc_ahb3_periph_t periph)
{
    MH_REG_CLR(RCC->ahb3lpenr, periph);
}

void rcc_apb1_lp_clock_enable(rcc_apb1_periph_t periph)
{
    MH_REG_SET(RCC->apb1lpenr, periph);
}

void rcc_apb1_lp_clock_disable(rcc_apb1_periph_t periph)
{
    MH_REG_CLR(RCC->apb1lpenr, periph);
}

void rcc_apb2_lp_clock_enable(rcc_apb2_periph_t periph)
{
    MH_REG_SET(RCC->apb2lpenr, periph);
}

void rcc_apb2_lp_clock_disable(rcc_apb2_periph_t periph)
{
    MH_REG_CLR(RCC->apb2lpenr, periph);
}
