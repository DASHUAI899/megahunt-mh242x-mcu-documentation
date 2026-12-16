/**
 * @file    mh242x_rcc.h
 * @brief   Reset and Clock Control (RCC) driver interface for MH242x series MCUs.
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

#ifndef MH242X_RCC_H
#define MH242X_RCC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* AHB1 peripheral clock/reset bitmasks */
#define RCC_AHB1_GPIOA        MH_BIT(0U)
#define RCC_AHB1_GPIOB        MH_BIT(1U)
#define RCC_AHB1_GPIOC        MH_BIT(2U)
#define RCC_AHB1_GPIOD        MH_BIT(3U)
#define RCC_AHB1_GPIOE        MH_BIT(4U)
#define RCC_AHB1_GPIOF        MH_BIT(5U)
#define RCC_AHB1_GPIOG        MH_BIT(6U)
#define RCC_AHB1_GPIOH        MH_BIT(7U)
#define RCC_AHB1_GPIOI        MH_BIT(8U)
#define RCC_AHB1_GPIOJ        MH_BIT(9U)
#define RCC_AHB1_GPIOK        MH_BIT(10U)
#define RCC_AHB1_CRC          MH_BIT(12U)
#define RCC_AHB1_BKPSRAM      MH_BIT(18U)
#define RCC_AHB1_CCMDATARAM   MH_BIT(20U)
#define RCC_AHB1_DMA1         MH_BIT(21U)
#define RCC_AHB1_DMA2         MH_BIT(22U)
#define RCC_AHB1_DMA2D        MH_BIT(23U)
#define RCC_AHB1_ETHMAC       MH_BIT(25U)
#define RCC_AHB1_ETHMACTX     MH_BIT(26U)
#define RCC_AHB1_ETHMACRX     MH_BIT(27U)
#define RCC_AHB1_ETHMACPTP    MH_BIT(28U)
#define RCC_AHB1_OTGHS        MH_BIT(29U)
#define RCC_AHB1_OTGHSULPI    MH_BIT(30U)
typedef uint32_t rcc_ahb1_periph_t;

/* AHB2 peripheral clock/reset bitmasks */
#define RCC_AHB2_DCMI         MH_BIT(0U)
#define RCC_AHB2_CRYP         MH_BIT(4U)
#define RCC_AHB2_HASH         MH_BIT(5U)
#define RCC_AHB2_RNG          MH_BIT(6U)
#define RCC_AHB2_OTGFS        MH_BIT(7U)
typedef uint32_t rcc_ahb2_periph_t;

/* AHB3 peripheral clock/reset bitmasks */
#define RCC_AHB3_FSMC         MH_BIT(0U)
#define RCC_AHB3_OSPI         MH_BIT(1U)
#define RCC_AHB3_QSPI         MH_BIT(2U)
typedef uint32_t rcc_ahb3_periph_t;

/* AHB4 peripheral clock/reset bitmasks (RCC->cr3) */
#define RCC_AHB4_LTDC         MH_BIT(0U)
#define RCC_AHB4_SDRAM        MH_BIT(1U)
typedef uint32_t rcc_ahb4_periph_t;

/* APB1 peripheral clock/reset bitmasks */
#define RCC_APB1_TIM2         MH_BIT(0U)
#define RCC_APB1_TIM3         MH_BIT(1U)
#define RCC_APB1_TIM4         MH_BIT(2U)
#define RCC_APB1_TIM5         MH_BIT(3U)
#define RCC_APB1_TIM6         MH_BIT(4U)
#define RCC_APB1_TIM7         MH_BIT(5U)
#define RCC_APB1_TIM12        MH_BIT(6U)
#define RCC_APB1_TIM13        MH_BIT(7U)
#define RCC_APB1_TIM14        MH_BIT(8U)
#define RCC_APB1_WWDG         MH_BIT(11U)
#define RCC_APB1_SPI2         MH_BIT(14U)
#define RCC_APB1_SPI3         MH_BIT(15U)
#define RCC_APB1_USART2       MH_BIT(17U)
#define RCC_APB1_USART3       MH_BIT(18U)
#define RCC_APB1_UART4        MH_BIT(19U)
#define RCC_APB1_UART5        MH_BIT(20U)
#define RCC_APB1_I2C1         MH_BIT(21U)
#define RCC_APB1_I2C2         MH_BIT(22U)
#define RCC_APB1_I2C3         MH_BIT(23U)
#define RCC_APB1_CAN1         MH_BIT(25U)
#define RCC_APB1_CAN2         MH_BIT(26U)
#define RCC_APB1_PWR          MH_BIT(28U)
#define RCC_APB1_DAC          MH_BIT(29U)
#define RCC_APB1_UART7        MH_BIT(30U)
#define RCC_APB1_UART8        MH_BIT(31U)
typedef uint32_t rcc_apb1_periph_t;

/* APB2 peripheral clock/reset bitmasks */
#define RCC_APB2_TIM1         MH_BIT(0U)
#define RCC_APB2_TIM8         MH_BIT(1U)
#define RCC_APB2_USART1       MH_BIT(4U)
#define RCC_APB2_USART6       MH_BIT(5U)
#define RCC_APB2_ADC1         MH_BIT(8U)
#define RCC_APB2_ADC2         MH_BIT(9U)
#define RCC_APB2_ADC3         MH_BIT(10U)
#define RCC_APB2_SDIO         MH_BIT(11U)
#define RCC_APB2_SPI1         MH_BIT(12U)
#define RCC_APB2_SPI4         MH_BIT(13U)
#define RCC_APB2_SYSCFG       MH_BIT(14U)
#define RCC_APB2_TIM9         MH_BIT(16U)
#define RCC_APB2_TIM10        MH_BIT(17U)
#define RCC_APB2_TIM11        MH_BIT(18U)
#define RCC_APB2_TIM20        MH_BIT(19U)
#define RCC_APB2_SPI5         MH_BIT(20U)
#define RCC_APB2_SPI6         MH_BIT(21U)
#define RCC_APB2_SAI1         MH_BIT(22U)
#define RCC_APB2_LTDC         MH_BIT(26U)
typedef uint32_t rcc_apb2_periph_t;

/**
 * @brief Main PLL clock source selection.
 */
typedef enum {
    RCC_PLL_SRC_HSI = 0x00U, /*!< Internal high-speed oscillator */
    RCC_PLL_SRC_HSE = 0x01U  /*!< External high-speed oscillator */
} rcc_pll_src_t;

/**
 * @brief System clock source selection.
 */
typedef enum {
    RCC_SYSCLK_SRC_HSI = 0x00U, /*!< HSI selected as system clock */
    RCC_SYSCLK_SRC_HSE = 0x01U, /*!< HSE selected as system clock */
    RCC_SYSCLK_SRC_PLL = 0x02U  /*!< PLL selected as system clock */
} rcc_sysclk_src_t;

/**
 * @brief AHB (HCLK) clock prescaler values.
 */
typedef enum {
    RCC_HCLK_DIV1   = 0x00U,
    RCC_HCLK_DIV2   = 0x08U,
    RCC_HCLK_DIV4   = 0x09U,
    RCC_HCLK_DIV8   = 0x0AU,
    RCC_HCLK_DIV16  = 0x0BU,
    RCC_HCLK_DIV64  = 0x0CU,
    RCC_HCLK_DIV128 = 0x0DU,
    RCC_HCLK_DIV256 = 0x0EU,
    RCC_HCLK_DIV512 = 0x0FU
} rcc_hclk_div_t;

/**
 * @brief APB1 / APB2 (PCLK) prescaler values.
 */
typedef enum {
    RCC_PCLK_DIV1  = 0x00U,
    RCC_PCLK_DIV2  = 0x04U,
    RCC_PCLK_DIV4  = 0x05U,
    RCC_PCLK_DIV8  = 0x06U,
    RCC_PCLK_DIV16 = 0x07U
} rcc_pclk_div_t;

/**
 * @brief RCC oscillator and PLL status flags.
 */
typedef enum {
    RCC_FLAG_HSIRDY    = 0U, /*!< HSI ready flag */
    RCC_FLAG_HSERDY    = 1U, /*!< HSE ready flag */
    RCC_FLAG_PLLRDY    = 2U, /*!< Main PLL ready flag */
    RCC_FLAG_LSERDY    = 3U, /*!< LSE ready flag */
    RCC_FLAG_LSIRDY    = 4U, /*!< LSI ready flag */
    RCC_FLAG_PLLI2SRDY = 5U  /*!< PLLI2S ready flag */
} rcc_flag_t;

/**
 * @brief Main PLL configuration parameters.
 */
typedef struct {
    rcc_pll_src_t source; /*!< PLL input clock source */
    uint32_t      m;      /*!< Division factor M (2..63) */
    uint32_t      n;      /*!< Multiplication factor N (50..511) */
    uint32_t      p;      /*!< System clock division factor P (2, 4, 6, 8) */
    uint32_t      q;      /*!< USB/SDIO/RNG division factor Q (2..15) */
} rcc_pll_cfg_t;

/**
 * @brief Computed bus clock frequencies in Hz.
 */
typedef struct {
    uint32_t sysclk; /*!< System clock frequency (Hz) */
    uint32_t hclk;   /*!< AHB clock frequency (Hz) */
    uint32_t pclk1;  /*!< APB1 clock frequency (Hz) */
    uint32_t pclk2;  /*!< APB2 clock frequency (Hz) */
} rcc_clocks_t;

/**
 * @brief  Reset RCC clock configuration to its default HSI state.
 */
void rcc_deinit(void);

/* Oscillator control */
void rcc_hsi_enable(void);
void rcc_hsi_disable(void);
void rcc_hse_enable(void);
void rcc_hse_disable(void);
/**
 * @brief  Enable RCC hse bypass.
 */
void rcc_hse_bypass_enable(void);
/**
 * @brief  Disable RCC hse bypass.
 */
void rcc_hse_bypass_disable(void);
/**
 * @brief  Enable RCC lsi.
 */
void rcc_lsi_enable(void);
/**
 * @brief  Disable RCC lsi.
 */
void rcc_lsi_disable(void);
/**
 * @brief  Enable RCC lse.
 */
void rcc_lse_enable(void);
/**
 * @brief  Disable RCC lse.
 */
void rcc_lse_disable(void);

/* PLL configuration and control */
void        rcc_pll_cfg_default(rcc_pll_cfg_t *cfg);
/**
 * @brief  Configure RCC pll.
 * @param  cfg  Pointer to the module configuration structure.
 * @retval MH_OK on success, or negative mh_status_t error code.
 */
mh_status_t rcc_pll_config(const rcc_pll_cfg_t *cfg);
/**
 * @brief  Enable RCC pll.
 */
void        rcc_pll_enable(void);
/**
 * @brief  Disable RCC pll.
 */
void        rcc_pll_disable(void);
/**
 * @brief  Configure RCC plli2s.
 * @param  plli2sn  Parameter plli2sn.
 * @param  plli2sr  Parameter plli2sr.
 * @param  plli2sq  Parameter plli2sq.
 */
void        rcc_plli2s_config(uint32_t plli2sn, uint32_t plli2sr, uint32_t plli2sq);
/**
 * @brief  Enable RCC plli2s.
 */
void        rcc_plli2s_enable(void);
/**
 * @brief  Disable RCC plli2s.
 */
void        rcc_plli2s_disable(void);
/**
 * @brief  Set RCC i2s clock source.
 * @param  use_ext_clk  Parameter use_ext_clk.
 */
void        rcc_i2s_clock_source_set(bool use_ext_clk);

/* System and bus clock selection */
void             rcc_sysclk_source_set(rcc_sysclk_src_t source);
/**
 * @brief  Get RCC sysclk source.
 * @retval Operation result (rcc_sysclk_src_t).
 */
rcc_sysclk_src_t rcc_sysclk_source_get(void);
/**
 * @brief  Set RCC hclk prescaler.
 * @param  div  Parameter div.
 */
void             rcc_hclk_prescaler_set(rcc_hclk_div_t div);
/**
 * @brief  Set RCC pclk1 prescaler.
 * @param  div  Parameter div.
 */
void             rcc_pclk1_prescaler_set(rcc_pclk_div_t div);
/**
 * @brief  Set RCC pclk2 prescaler.
 * @param  div  Parameter div.
 */
void             rcc_pclk2_prescaler_set(rcc_pclk_div_t div);

/* Status flags */
bool rcc_flag_get(rcc_flag_t flag);
/**
 * @brief  RCC flag wait operation.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @param  expected  Parameter expected.
 */
void rcc_flag_wait(rcc_flag_t flag, bool expected);

/* Bus-specific peripheral clock enable / disable */
void rcc_ahb1_clock_enable(rcc_ahb1_periph_t periph);
/**
 * @brief  Disable RCC ahb1 clock.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb1_clock_disable(rcc_ahb1_periph_t periph);
/**
 * @brief  Enable RCC ahb2 clock.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb2_clock_enable(rcc_ahb2_periph_t periph);
/**
 * @brief  Disable RCC ahb2 clock.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb2_clock_disable(rcc_ahb2_periph_t periph);
/**
 * @brief  Enable RCC ahb3 clock.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb3_clock_enable(rcc_ahb3_periph_t periph);
/**
 * @brief  Disable RCC ahb3 clock.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb3_clock_disable(rcc_ahb3_periph_t periph);
/**
 * @brief  Enable RCC ahb4 clock.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb4_clock_enable(rcc_ahb4_periph_t periph);
/**
 * @brief  Disable RCC ahb4 clock.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb4_clock_disable(rcc_ahb4_periph_t periph);
/**
 * @brief  Enable RCC apb1 clock.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_apb1_clock_enable(rcc_apb1_periph_t periph);
/**
 * @brief  Disable RCC apb1 clock.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_apb1_clock_disable(rcc_apb1_periph_t periph);
/**
 * @brief  Enable RCC apb2 clock.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_apb2_clock_enable(rcc_apb2_periph_t periph);
/**
 * @brief  Disable RCC apb2 clock.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_apb2_clock_disable(rcc_apb2_periph_t periph);

/* Bus-specific peripheral reset assert / release */
void rcc_ahb1_reset_enable(rcc_ahb1_periph_t periph);
/**
 * @brief  Disable RCC ahb1 reset.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb1_reset_disable(rcc_ahb1_periph_t periph);
/**
 * @brief  Enable RCC ahb2 reset.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb2_reset_enable(rcc_ahb2_periph_t periph);
/**
 * @brief  Disable RCC ahb2 reset.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb2_reset_disable(rcc_ahb2_periph_t periph);
/**
 * @brief  Enable RCC ahb3 reset.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb3_reset_enable(rcc_ahb3_periph_t periph);
/**
 * @brief  Disable RCC ahb3 reset.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb3_reset_disable(rcc_ahb3_periph_t periph);
/**
 * @brief  Enable RCC ahb4 reset.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb4_reset_enable(rcc_ahb4_periph_t periph);
/**
 * @brief  Disable RCC ahb4 reset.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_ahb4_reset_disable(rcc_ahb4_periph_t periph);
/**
 * @brief  Enable RCC apb1 reset.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_apb1_reset_enable(rcc_apb1_periph_t periph);
/**
 * @brief  Disable RCC apb1 reset.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_apb1_reset_disable(rcc_apb1_periph_t periph);
/**
 * @brief  Enable RCC apb2 reset.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_apb2_reset_enable(rcc_apb2_periph_t periph);
/**
 * @brief  Disable RCC apb2 reset.
 * @param  periph  Peripheral clock/reset bitmask (supports bitwise OR on the same bus).
 */
void rcc_apb2_reset_disable(rcc_apb2_periph_t periph);

/**
 * @brief Crypto engine clock divider values (MHSYSCFG->ssc_clk_en bits [3:2]).
 */
typedef enum {
    RCC_CRYPT_CLK_DIV1 = 0x00U,
    RCC_CRYPT_CLK_DIV2 = 0x04U,
    RCC_CRYPT_CLK_DIV4 = 0x08U,
    RCC_CRYPT_CLK_DIV8 = 0x0CU
} rcc_crypt_clk_div_t;

/**
 * @brief MCO1 clock source selection (RCC->cfgr bits [22:21]).
 */
typedef enum {
    RCC_MCO1_SRC_HSI = (0x0UL << 21U),
    RCC_MCO1_SRC_LSE = (0x1UL << 21U),
    RCC_MCO1_SRC_HSE = (0x2UL << 21U),
    RCC_MCO1_SRC_PLL = (0x3UL << 21U)
} rcc_mco1_src_t;

/**
 * @brief MCO2 clock source selection (RCC->cfgr bits [31:30]).
 */
typedef enum {
    RCC_MCO2_SRC_SYSCLK = 0x0U,
    RCC_MCO2_SRC_PLLI2S = 0x1U,
    RCC_MCO2_SRC_HSE    = 0x2U,
    RCC_MCO2_SRC_PLL    = 0x3U
} rcc_mco2_src_t;

/**
 * @brief MCO1 / MCO2 output prescaler values.
 */
typedef enum {
    RCC_MCO_DIV1 = 0x0U,
    RCC_MCO_DIV2 = 0x4U,
    RCC_MCO_DIV3 = 0x5U,
    RCC_MCO_DIV4 = 0x6U,
    RCC_MCO_DIV5 = 0x7U
} rcc_mco_div_t;

/**
 * @brief RTC clock source selection (RCC->bdcr bits [9:8]).
 */
typedef enum {
    RCC_RTC_CLK_NONE = 0x000UL,
    RCC_RTC_CLK_LSE  = 0x100UL,
    RCC_RTC_CLK_LSI  = 0x200UL,
    RCC_RTC_CLK_HSE  = 0x300UL
} rcc_rtc_clk_src_t;

/* Clock frequency query */
void rcc_clocks_get(rcc_clocks_t *clocks);

/* MCO and RTC clock configuration */
void rcc_mco1_config(rcc_mco1_src_t source, rcc_mco_div_t div);
/**
 * @brief  Configure RCC mco2.
 * @param  source  Parameter source.
 * @param  div  Parameter div.
 */
void rcc_mco2_config(rcc_mco2_src_t source, rcc_mco_div_t div);
/**
 * @brief  Set RCC rtc clock source.
 * @param  source  Parameter source.
 */
void rcc_rtc_clock_source_set(rcc_rtc_clk_src_t source);
/**
 * @brief  Enable RCC rtc clock.
 */
void rcc_rtc_clock_enable(void);
/**
 * @brief  Disable RCC rtc clock.
 */
void rcc_rtc_clock_disable(void);

/* Crypto clock configuration */
void rcc_crypt_clock_config(rcc_crypt_clk_div_t div);

#define RCC_IT_LSIRDY    MH_BIT(0U)
#define RCC_IT_LSERDY    MH_BIT(1U)
#define RCC_IT_HSIRDY    MH_BIT(2U)
#define RCC_IT_HSERDY    MH_BIT(3U)
#define RCC_IT_PLLRDY    MH_BIT(4U)
#define RCC_IT_PLLI2SRDY MH_BIT(5U)
#define RCC_IT_CSS       MH_BIT(7U)
typedef uint32_t rcc_it_mask_t;

/** @brief Enable selected oscillator-ready interrupts. */
void rcc_it_enable(rcc_it_mask_t sources);
/** @brief Disable selected oscillator-ready interrupts. */
void rcc_it_disable(rcc_it_mask_t sources);
/** @brief Check whether selected ready or clock security pending flags are set. */
bool rcc_it_flag_get(rcc_it_mask_t sources);
/** @brief Clear selected ready or clock security pending flags. */
void rcc_it_flag_clear(rcc_it_mask_t sources);
/** @brief Clear RCC reset-cause flags. */
void rcc_reset_flags_clear(void);
/** @brief Enable the clock security system. */
void rcc_clock_security_enable(void);
/** @brief Disable the clock security system. */
void rcc_clock_security_disable(void);
/** @brief Assert and release backup-domain reset. Enable backup write access first. */
void rcc_backup_domain_reset(void);

/** @brief Adjust internal HSI oscillator calibration trimming value (0..31). */
void rcc_hsi_calibration_set(uint8_t trim_val);

/** @brief Configure LSE oscillator drive mode (true = high drive, false = low power). */
void rcc_lse_high_drive_set(bool high_drive);

/** @brief Enable/disable peripheral clocks during Sleep (low-power) mode. */
void rcc_ahb1_lp_clock_enable(rcc_ahb1_periph_t periph);
void rcc_ahb1_lp_clock_disable(rcc_ahb1_periph_t periph);
void rcc_ahb2_lp_clock_enable(rcc_ahb2_periph_t periph);
void rcc_ahb2_lp_clock_disable(rcc_ahb2_periph_t periph);
void rcc_ahb3_lp_clock_enable(rcc_ahb3_periph_t periph);
void rcc_ahb3_lp_clock_disable(rcc_ahb3_periph_t periph);
void rcc_apb1_lp_clock_enable(rcc_apb1_periph_t periph);
void rcc_apb1_lp_clock_disable(rcc_apb1_periph_t periph);
void rcc_apb2_lp_clock_enable(rcc_apb2_periph_t periph);
void rcc_apb2_lp_clock_disable(rcc_apb2_periph_t periph);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_RCC_H */
