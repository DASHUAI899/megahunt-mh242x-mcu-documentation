/**
 * @file    mh242x_reg.h
 * @brief   Peripheral register map structures and bitfield definitions for MH242x series MCUs.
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

#ifndef MH242X_REG_H
#define MH242X_REG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* FLASH Register Block                                                      */
/* ========================================================================= */

typedef struct {
    __IO uint32_t acr;    /*!< 0x00: Access control register */
    __IO uint32_t keyr;   /*!< 0x04: Key register */
    __IO uint32_t optkeyr;/*!< 0x08: Option key register */
    __IO uint32_t sr;     /*!< 0x0C: Status register */
    __IO uint32_t cr;     /*!< 0x10: Control register */
    __IO uint32_t optcr;  /*!< 0x14: Option control register */
    __IO uint32_t optcr1; /*!< 0x18: Option control register 1 */
} flash_reg_t;

#define FLASH                     ((flash_reg_t *)FLASH_REG_BASE)

#define FLASH_ACR_LATENCY_POS     (0U)
#define FLASH_ACR_LATENCY_MASK    (0xFUL << FLASH_ACR_LATENCY_POS)
#define FLASH_ACR_LATENCY_0WS     (0x0UL << FLASH_ACR_LATENCY_POS)
#define FLASH_ACR_LATENCY_1WS     (0x1UL << FLASH_ACR_LATENCY_POS)
#define FLASH_ACR_LATENCY_2WS     (0x2UL << FLASH_ACR_LATENCY_POS)
#define FLASH_ACR_LATENCY_3WS     (0x3UL << FLASH_ACR_LATENCY_POS)
#define FLASH_ACR_LATENCY_4WS     (0x4UL << FLASH_ACR_LATENCY_POS)
#define FLASH_ACR_LATENCY_5WS     (0x5UL << FLASH_ACR_LATENCY_POS)
#define FLASH_ACR_LATENCY_6WS     (0x6UL << FLASH_ACR_LATENCY_POS)
#define FLASH_ACR_LATENCY_7WS     (0x7UL << FLASH_ACR_LATENCY_POS)
#define FLASH_ACR_PRFTEN          MH_BIT(8U)
#define FLASH_ACR_ICEN            MH_BIT(9U)
#define FLASH_ACR_DCEN            MH_BIT(10U)

/* ========================================================================= */
/* RCC Register Block                                                        */
/* ========================================================================= */

typedef struct {
    __IO uint32_t cr;        /*!< 0x00: Clock control register */
    __IO uint32_t pllcfgr;   /*!< 0x04: PLL configuration register */
    __IO uint32_t cfgr;      /*!< 0x08: Clock configuration register */
    __IO uint32_t cir;       /*!< 0x0C: Clock interrupt register */
    __IO uint32_t ahb1rstr;  /*!< 0x10: AHB1 peripheral reset register */
    __IO uint32_t ahb2rstr;  /*!< 0x14: AHB2 peripheral reset register */
    __IO uint32_t ahb3rstr;  /*!< 0x18: AHB3 peripheral reset register */
    uint32_t      reserved0; /*!< 0x1C: Reserved */
    __IO uint32_t apb1rstr;  /*!< 0x20: APB1 peripheral reset register */
    __IO uint32_t apb2rstr;  /*!< 0x24: APB2 peripheral reset register */
    uint32_t      reserved1[2];
    __IO uint32_t ahb1enr;   /*!< 0x30: AHB1 peripheral clock enable register */
    __IO uint32_t ahb2enr;   /*!< 0x34: AHB2 peripheral clock enable register */
    __IO uint32_t ahb3enr;   /*!< 0x38: AHB3 peripheral clock enable register */
    uint32_t      reserved2; /*!< 0x3C: Reserved */
    __IO uint32_t apb1enr;   /*!< 0x40: APB1 peripheral clock enable register */
    __IO uint32_t apb2enr;   /*!< 0x44: APB2 peripheral clock enable register */
    uint32_t      reserved3[2];
    __IO uint32_t ahb1lpenr; /*!< 0x50: AHB1 low-power clock enable register */
    __IO uint32_t ahb2lpenr; /*!< 0x54: AHB2 low-power clock enable register */
    __IO uint32_t ahb3lpenr; /*!< 0x58: AHB3 low-power clock enable register */
    uint32_t      reserved4; /*!< 0x5C: Reserved */
    __IO uint32_t apb1lpenr; /*!< 0x60: APB1 low-power clock enable register */
    __IO uint32_t apb2lpenr; /*!< 0x64: APB2 low-power clock enable register */
    uint32_t      reserved5[2];
    __IO uint32_t bdcr;      /*!< 0x70: Backup domain control register */
    __IO uint32_t csr;       /*!< 0x74: Clock control and status register */
    uint32_t      reserved6[2];
    __IO uint32_t sscgr;     /*!< 0x80: Spread spectrum clock generation register */
    __IO uint32_t plli2scfgr;/*!< 0x84: PLLI2S configuration register */
    uint32_t      reserved7[6];
    __IO uint32_t rsvd_a0;   /*!< 0xA0: Reserved/extended register */
    uint32_t      reserved8[19];
    __IO uint32_t cr2;       /*!< 0xF0: Extended clock control register 2 */
    __IO uint32_t cr3;       /*!< 0xF4: Extended clock control register 3 */
} rcc_reg_t;

#define RCC                       ((rcc_reg_t *)RCC_BASE)

/* RCC_CR bits */
#define RCC_CR_HSION_POS          (0U)
#define RCC_CR_HSION_MASK         (1UL << RCC_CR_HSION_POS)
#define RCC_CR_HSIRDY_POS         (1U)
#define RCC_CR_HSIRDY_MASK        (1UL << RCC_CR_HSIRDY_POS)
#define RCC_CR_HSEON_POS          (16U)
#define RCC_CR_HSEON_MASK         (1UL << RCC_CR_HSEON_POS)
#define RCC_CR_HSERDY_POS         (17U)
#define RCC_CR_HSERDY_MASK        (1UL << RCC_CR_HSERDY_POS)
#define RCC_CR_HSEBYP_POS         (18U)
#define RCC_CR_HSEBYP_MASK        (1UL << RCC_CR_HSEBYP_POS)
#define RCC_CR_CSSON_POS          (19U)
#define RCC_CR_CSSON_MASK         (1UL << RCC_CR_CSSON_POS)
#define RCC_CR_PLLON_POS          (24U)
#define RCC_CR_PLLON_MASK         (1UL << RCC_CR_PLLON_POS)
#define RCC_CR_PLLRDY_POS         (25U)
#define RCC_CR_PLLRDY_MASK        (1UL << RCC_CR_PLLRDY_POS)
#define RCC_CR_PLLI2SON_POS       (26U)
#define RCC_CR_PLLI2SON_MASK      (1UL << RCC_CR_PLLI2SON_POS)
#define RCC_CR_PLLI2SRDY_POS      (27U)
#define RCC_CR_PLLI2SRDY_MASK     (1UL << RCC_CR_PLLI2SRDY_POS)

/* RCC_PLLCFGR bits */
#define RCC_PLLCFGR_PLLM_POS      (0U)
#define RCC_PLLCFGR_PLLM_MASK     (0x3FUL << RCC_PLLCFGR_PLLM_POS)
#define RCC_PLLCFGR_PLLN_POS      (6U)
#define RCC_PLLCFGR_PLLN_MASK     (0x1FFUL << RCC_PLLCFGR_PLLN_POS)
#define RCC_PLLCFGR_PLLP_POS      (16U)
#define RCC_PLLCFGR_PLLP_MASK     (0x3UL << RCC_PLLCFGR_PLLP_POS)
#define RCC_PLLCFGR_PLLSRC_POS    (22U)
#define RCC_PLLCFGR_PLLSRC_MASK   (1UL << RCC_PLLCFGR_PLLSRC_POS)
#define RCC_PLLCFGR_PLLQ_POS      (24U)
#define RCC_PLLCFGR_PLLQ_MASK     (0xFUL << RCC_PLLCFGR_PLLQ_POS)

/* RCC_CFGR bits */
#define RCC_CFGR_SW_POS           (0U)
#define RCC_CFGR_SW_MASK          (0x3UL << RCC_CFGR_SW_POS)
#define RCC_CFGR_SWS_POS          (2U)
#define RCC_CFGR_SWS_MASK         (0x3UL << RCC_CFGR_SWS_POS)
#define RCC_CFGR_HPRE_POS         (4U)
#define RCC_CFGR_HPRE_MASK        (0xFUL << RCC_CFGR_HPRE_POS)
#define RCC_CFGR_PPRE1_POS        (10U)
#define RCC_CFGR_PPRE1_MASK       (0x7UL << RCC_CFGR_PPRE1_POS)
#define RCC_CFGR_PPRE2_POS        (13U)
#define RCC_CFGR_PPRE2_MASK       (0x7UL << RCC_CFGR_PPRE2_POS)

/* RCC_BDCR bits */
#define RCC_BDCR_LSEON_POS        (0U)
#define RCC_BDCR_LSEON_MASK       (1UL << RCC_BDCR_LSEON_POS)
#define RCC_BDCR_LSERDY_POS       (1U)
#define RCC_BDCR_LSERDY_MASK      (1UL << RCC_BDCR_LSERDY_POS)

/* RCC_CSR bits */
#define RCC_CSR_LSION_POS         (0U)
#define RCC_CSR_LSION_MASK        (1UL << RCC_CSR_LSION_POS)
#define RCC_CSR_LSIRDY_POS        (1U)
#define RCC_CSR_LSIRDY_MASK       (1UL << RCC_CSR_LSIRDY_POS)

/* ========================================================================= */
/* GPIO Register Block                                                       */
/* ========================================================================= */

typedef struct {
    __IO uint32_t moder;       /*!< 0x00: Port mode register */
    __IO uint32_t otyper;      /*!< 0x04: Port output type register */
    __IO uint32_t ospeedr;     /*!< 0x08: Port output speed register */
    __IO uint32_t pupdr;       /*!< 0x0C: Port pull-up/pull-down register */
    __I  uint32_t idr;         /*!< 0x10: Port input data register */
    __IO uint32_t odr;         /*!< 0x14: Port output data register */
    __O  uint32_t bsrr;        /*!< 0x18: Port bit set/reset register */
    __IO uint32_t lckr;        /*!< 0x1C: Port configuration lock register */
    __IO uint32_t afr[2];      /*!< 0x20-0x24: Alternate function registers (AF0-AF15) */
    uint32_t      reserved[2]; /*!< 0x28-0x2C: Reserved */
    __IO uint32_t afr1[2];     /*!< 0x30-0x34: Extended alternate function registers */
} gpio_reg_t;

#define GPIOA                     ((gpio_reg_t *)GPIOA_BASE)
#define GPIOB                     ((gpio_reg_t *)GPIOB_BASE)
#define GPIOC                     ((gpio_reg_t *)GPIOC_BASE)
#define GPIOD                     ((gpio_reg_t *)GPIOD_BASE)
#define GPIOE                     ((gpio_reg_t *)GPIOE_BASE)
#define GPIOF                     ((gpio_reg_t *)GPIOF_BASE)
#define GPIOG                     ((gpio_reg_t *)GPIOG_BASE)
#define GPIOH                     ((gpio_reg_t *)GPIOH_BASE)
#define GPIOI                     ((gpio_reg_t *)GPIOI_BASE)
#define GPIOJ                     ((gpio_reg_t *)GPIOJ_BASE)
#define GPIOK                     ((gpio_reg_t *)GPIOK_BASE)

/* ========================================================================= */
/* USART / UART Register Block                                               */
/* ========================================================================= */

typedef struct {
    __IO uint16_t sr;        /*!< 0x00: Status register */
    uint16_t      reserved0; /*!< 0x02: Reserved */
    __IO uint16_t dr;        /*!< 0x04: Data register */
    uint16_t      reserved1; /*!< 0x06: Reserved */
    __IO uint16_t brr;       /*!< 0x08: Baud rate register */
    uint16_t      reserved2; /*!< 0x0A: Reserved */
    __IO uint16_t cr1;       /*!< 0x0C: Control register 1 */
    uint16_t      reserved3; /*!< 0x0E: Reserved */
    __IO uint16_t cr2;       /*!< 0x10: Control register 2 */
    uint16_t      reserved4; /*!< 0x12: Reserved */
    __IO uint16_t cr3;       /*!< 0x14: Control register 3 */
    uint16_t      reserved5; /*!< 0x16: Reserved */
    __IO uint16_t gtpr;      /*!< 0x18: Guard time and prescaler register */
    uint16_t      reserved6; /*!< 0x1A: Reserved */
    __IO uint32_t cr4;       /*!< 0x1C: Extended control register 4 */
} usart_reg_t;

#define USART1                    ((usart_reg_t *)USART1_BASE)
#define USART2                    ((usart_reg_t *)USART2_BASE)
#define USART3                    ((usart_reg_t *)USART3_BASE)
#define UART4                     ((usart_reg_t *)UART4_BASE)
#define UART5                     ((usart_reg_t *)UART5_BASE)
#define USART6                    ((usart_reg_t *)USART6_BASE)
#define UART7                     ((usart_reg_t *)UART7_BASE)
#define UART8                     ((usart_reg_t *)UART8_BASE)

/* USART_SR bits */
#define USART_SR_PE_POS           (0U)
#define USART_SR_PE_MASK          (1U << USART_SR_PE_POS)
#define USART_SR_FE_POS           (1U)
#define USART_SR_FE_MASK          (1U << USART_SR_FE_POS)
#define USART_SR_NE_POS           (2U)
#define USART_SR_NE_MASK          (1U << USART_SR_NE_POS)
#define USART_SR_ORE_POS          (3U)
#define USART_SR_ORE_MASK         (1U << USART_SR_ORE_POS)
#define USART_SR_IDLE_POS         (4U)
#define USART_SR_IDLE_MASK        (1U << USART_SR_IDLE_POS)
#define USART_SR_RXNE_POS         (5U)
#define USART_SR_RXNE_MASK        (1U << USART_SR_RXNE_POS)
#define USART_SR_TC_POS           (6U)
#define USART_SR_TC_MASK          (1U << USART_SR_TC_POS)
#define USART_SR_TXE_POS          (7U)
#define USART_SR_TXE_MASK         (1U << USART_SR_TXE_POS)
#define USART_SR_LBD_POS          (8U)
#define USART_SR_LBD_MASK         (1U << USART_SR_LBD_POS)
#define USART_SR_CTS_POS          (9U)
#define USART_SR_CTS_MASK         (1U << USART_SR_CTS_POS)

/* USART_CR1 bits */
#define USART_CR1_SBK_POS         (0U)
#define USART_CR1_SBK_MASK        (1U << USART_CR1_SBK_POS)
#define USART_CR1_RWU_POS         (1U)
#define USART_CR1_RWU_MASK        (1U << USART_CR1_RWU_POS)
#define USART_CR1_RE_POS          (2U)
#define USART_CR1_RE_MASK         (1U << USART_CR1_RE_POS)
#define USART_CR1_TE_POS          (3U)
#define USART_CR1_TE_MASK         (1U << USART_CR1_TE_POS)
#define USART_CR1_IDLEIE_POS      (4U)
#define USART_CR1_IDLEIE_MASK     (1U << USART_CR1_IDLEIE_POS)
#define USART_CR1_RXNEIE_POS      (5U)
#define USART_CR1_RXNEIE_MASK     (1U << USART_CR1_RXNEIE_POS)
#define USART_CR1_TCIE_POS        (6U)
#define USART_CR1_TCIE_MASK       (1U << USART_CR1_TCIE_POS)
#define USART_CR1_TXEIE_POS       (7U)
#define USART_CR1_TXEIE_MASK      (1U << USART_CR1_TXEIE_POS)
#define USART_CR1_PEIE_POS        (8U)
#define USART_CR1_PEIE_MASK       (1U << USART_CR1_PEIE_POS)
#define USART_CR1_PS_POS          (9U)
#define USART_CR1_PS_MASK         (1U << USART_CR1_PS_POS)
#define USART_CR1_PCE_POS         (10U)
#define USART_CR1_PCE_MASK        (1U << USART_CR1_PCE_POS)
#define USART_CR1_WAKE_POS        (11U)
#define USART_CR1_WAKE_MASK       (1U << USART_CR1_WAKE_POS)
#define USART_CR1_M_POS           (12U)
#define USART_CR1_M_MASK          (1U << USART_CR1_M_POS)
#define USART_CR1_UE_POS          (13U)
#define USART_CR1_UE_MASK         (1U << USART_CR1_UE_POS)
#define USART_CR1_OVER8_POS       (15U)
#define USART_CR1_OVER8_MASK      (1U << USART_CR1_OVER8_POS)

/* USART_CR2 bits */
#define USART_CR2_LBDIE_POS       (6U)
#define USART_CR2_LBDIE_MASK      (1U << USART_CR2_LBDIE_POS)
#define USART_CR2_STOP_POS        (12U)
#define USART_CR2_STOP_MASK       (0x3U << USART_CR2_STOP_POS)

/* USART_CR3 bits */
#define USART_CR3_EIE_POS         (0U)
#define USART_CR3_EIE_MASK        (1U << USART_CR3_EIE_POS)
#define USART_CR3_HDSEL_POS       (3U)
#define USART_CR3_HDSEL_MASK      (1U << USART_CR3_HDSEL_POS)
#define USART_CR3_DMAR_POS        (6U)
#define USART_CR3_DMAR_MASK       (1U << USART_CR3_DMAR_POS)
#define USART_CR3_DMAT_POS        (7U)
#define USART_CR3_DMAT_MASK       (1U << USART_CR3_DMAT_POS)
#define USART_CR3_RTSE_POS        (8U)
#define USART_CR3_RTSE_MASK       (1U << USART_CR3_RTSE_POS)
#define USART_CR3_CTSE_POS        (9U)
#define USART_CR3_CTSE_MASK       (1U << USART_CR3_CTSE_POS)
#define USART_CR3_CTSIE_POS       (10U)
#define USART_CR3_CTSIE_MASK      (1U << USART_CR3_CTSIE_POS)
#define USART_CR3_ONEBIT_POS      (11U)
#define USART_CR3_ONEBIT_MASK     (1U << USART_CR3_ONEBIT_POS)

/* USART_CR4 bits */
#define USART_CR4_SWAP_POS        (18U)
#define USART_CR4_SWAP_MASK       (1UL << USART_CR4_SWAP_POS)

/* ========================================================================= */
/* DMA Controller Register Blocks                                            */
/* ========================================================================= */

typedef struct {
    __IO uint32_t cr;   /*!< 0x00: Stream configuration register */
    __IO uint32_t ndtr; /*!< 0x04: Stream number of data register */
    __IO uint32_t par;  /*!< 0x08: Stream peripheral address register */
    __IO uint32_t m0ar; /*!< 0x0C: Stream memory 0 address register */
    __IO uint32_t m1ar; /*!< 0x10: Stream memory 1 address register */
    __IO uint32_t fcr;  /*!< 0x14: Stream FIFO control register */
} dma_stream_reg_t;

typedef struct {
    __I  uint32_t lisr;  /*!< 0x00: Low interrupt status register */
    __I  uint32_t hisr;  /*!< 0x04: High interrupt status register */
    __O  uint32_t lifcr; /*!< 0x08: Low interrupt flag clear register */
    __O  uint32_t hifcr; /*!< 0x0C: High interrupt flag clear register */
} dma_reg_t;

#define DMA1                      ((dma_reg_t *)DMA1_BASE)
#define DMA1_Stream0              ((dma_stream_reg_t *)DMA1_STREAM0_BASE)
#define DMA1_Stream1              ((dma_stream_reg_t *)DMA1_STREAM1_BASE)
#define DMA1_Stream2              ((dma_stream_reg_t *)DMA1_STREAM2_BASE)
#define DMA1_Stream3              ((dma_stream_reg_t *)DMA1_STREAM3_BASE)
#define DMA1_Stream4              ((dma_stream_reg_t *)DMA1_STREAM4_BASE)
#define DMA1_Stream5              ((dma_stream_reg_t *)DMA1_STREAM5_BASE)
#define DMA1_Stream6              ((dma_stream_reg_t *)DMA1_STREAM6_BASE)
#define DMA1_Stream7              ((dma_stream_reg_t *)DMA1_STREAM7_BASE)

#define DMA2                      ((dma_reg_t *)DMA2_BASE)
#define DMA2_Stream0              ((dma_stream_reg_t *)DMA2_STREAM0_BASE)
#define DMA2_Stream1              ((dma_stream_reg_t *)DMA2_STREAM1_BASE)
#define DMA2_Stream2              ((dma_stream_reg_t *)DMA2_STREAM2_BASE)
#define DMA2_Stream3              ((dma_stream_reg_t *)DMA2_STREAM3_BASE)
#define DMA2_Stream4              ((dma_stream_reg_t *)DMA2_STREAM4_BASE)
#define DMA2_Stream5              ((dma_stream_reg_t *)DMA2_STREAM5_BASE)
#define DMA2_Stream6              ((dma_stream_reg_t *)DMA2_STREAM6_BASE)
#define DMA2_Stream7              ((dma_stream_reg_t *)DMA2_STREAM7_BASE)

/* DMA_SxCR bits */
#define DMA_CR_EN_POS             (0U)
#define DMA_CR_EN_MASK            (1UL << DMA_CR_EN_POS)
#define DMA_CR_DMEIE_POS          (1U)
#define DMA_CR_DMEIE_MASK         (1UL << DMA_CR_DMEIE_POS)
#define DMA_CR_TEIE_POS           (2U)
#define DMA_CR_TEIE_MASK          (1UL << DMA_CR_TEIE_POS)
#define DMA_CR_HTIE_POS           (3U)
#define DMA_CR_HTIE_MASK          (1UL << DMA_CR_HTIE_POS)
#define DMA_CR_TCIE_POS           (4U)
#define DMA_CR_TCIE_MASK          (1UL << DMA_CR_TCIE_POS)
#define DMA_CR_DIR_POS            (6U)
#define DMA_CR_DIR_MASK           (0x3UL << DMA_CR_DIR_POS)
#define DMA_CR_CIRC_POS           (8U)
#define DMA_CR_CIRC_MASK          (1UL << DMA_CR_CIRC_POS)
#define DMA_CR_PINC_POS           (9U)
#define DMA_CR_PINC_MASK          (1UL << DMA_CR_PINC_POS)
#define DMA_CR_MINC_POS           (10U)
#define DMA_CR_MINC_MASK          (1UL << DMA_CR_MINC_POS)
#define DMA_CR_PSIZE_POS          (11U)
#define DMA_CR_PSIZE_MASK         (0x3UL << DMA_CR_PSIZE_POS)
#define DMA_CR_MSIZE_POS          (13U)
#define DMA_CR_MSIZE_MASK         (0x3UL << DMA_CR_MSIZE_POS)
#define DMA_CR_PL_POS             (16U)
#define DMA_CR_PL_MASK            (0x3UL << DMA_CR_PL_POS)
#define DMA_CR_PBURST_POS         (21U)
#define DMA_CR_PBURST_MASK        (0x3UL << DMA_CR_PBURST_POS)
#define DMA_CR_MBURST_POS         (23U)
#define DMA_CR_MBURST_MASK        (0x3UL << DMA_CR_MBURST_POS)
#define DMA_CR_CHSEL_POS          (25U)
#define DMA_CR_CHSEL_MASK         (0x7UL << DMA_CR_CHSEL_POS)

/* DMA_SxFCR bits */
#define DMA_FCR_FTH_POS           (0U)
#define DMA_FCR_FTH_MASK          (0x3UL << DMA_FCR_FTH_POS)
#define DMA_FCR_DMDIS_POS         (2U)
#define DMA_FCR_DMDIS_MASK        (1UL << DMA_FCR_DMDIS_POS)
#define DMA_FCR_FEIE_POS          (7U)
#define DMA_FCR_FEIE_MASK         (1UL << DMA_FCR_FEIE_POS)

/* ========================================================================= */
/* ADC Register Blocks                                                       */
/* ========================================================================= */

typedef struct {
    __IO uint32_t sr;      /*!< 0x00: Status register */
    __IO uint32_t cr1;     /*!< 0x04: Control register 1 */
    __IO uint32_t cr2;     /*!< 0x08: Control register 2 */
    __IO uint32_t smpr1;   /*!< 0x0C: Sample time register 1 */
    __IO uint32_t smpr2;   /*!< 0x10: Sample time register 2 */
    __IO uint32_t jofr1;   /*!< 0x14: Injected channel data offset 1 */
    __IO uint32_t jofr2;   /*!< 0x18: Injected channel data offset 2 */
    __IO uint32_t jofr3;   /*!< 0x1C: Injected channel data offset 3 */
    __IO uint32_t jofr4;   /*!< 0x20: Injected channel data offset 4 */
    __IO uint32_t htr;     /*!< 0x24: Watchdog higher threshold */
    __IO uint32_t ltr;     /*!< 0x28: Watchdog lower threshold */
    __IO uint32_t sqr1;    /*!< 0x2C: Regular sequence register 1 */
    __IO uint32_t sqr2;    /*!< 0x30: Regular sequence register 2 */
    __IO uint32_t sqr3;    /*!< 0x34: Regular sequence register 3 */
    __IO uint32_t jsqr;    /*!< 0x38: Injected sequence register */
    __IO uint32_t jdr1;    /*!< 0x3C: Injected data register 1 */
    __IO uint32_t jdr2;    /*!< 0x40: Injected data register 2 */
    __IO uint32_t jdr3;    /*!< 0x44: Injected data register 3 */
    __IO uint32_t jdr4;    /*!< 0x48: Injected data register 4 */
    __IO uint32_t dr;      /*!< 0x4C: Regular data register */
    __IO uint32_t smp_sel; /*!< 0x50: Extended sample time select */
    __IO uint32_t smpr3;   /*!< 0x54: Extended sample time register 3 */
} adc_reg_t;

typedef struct {
    __IO uint32_t csr; /*!< 0x00: Common status register */
    __IO uint32_t ccr; /*!< 0x04: Common control register */
    __IO uint32_t cdr; /*!< 0x08: Common regular data register */
} adc_common_reg_t;

#define ADC1                      ((adc_reg_t *)ADC1_BASE)
#define ADC2                      ((adc_reg_t *)ADC2_BASE)
#define ADC3                      ((adc_reg_t *)ADC3_BASE)
#define ADC_COMMON                ((adc_common_reg_t *)ADC_COMMON_BASE)

#define ADC_CR1_SCAN_MASK         MH_BIT(8U)
#define ADC_CR1_RES_POS           (24U)
#define ADC_CR1_RES_MASK          (0x3UL << ADC_CR1_RES_POS)

#define ADC_CR2_ADON_MASK         MH_BIT(0U)
#define ADC_CR2_CONT_MASK         MH_BIT(1U)
#define ADC_CR2_DMA_MASK          MH_BIT(8U)
#define ADC_CR2_DDS_MASK          MH_BIT(9U)
#define ADC_CR2_ALIGN_MASK        MH_BIT(11U)
#define ADC_CR2_EXTSEL_POS        (24U)
#define ADC_CR2_EXTSEL_MASK       (0xFUL << ADC_CR2_EXTSEL_POS)
#define ADC_CR2_EXTEN_POS         (28U)
#define ADC_CR2_EXTEN_MASK        (0x3UL << ADC_CR2_EXTEN_POS)
#define ADC_CR2_SWSTART_MASK      MH_BIT(30U)

#define ADC_CCR_MULTI_POS         (0U)
#define ADC_CCR_MULTI_MASK        (0x1FUL << ADC_CCR_MULTI_POS)
#define ADC_CCR_DELAY_POS         (8U)
#define ADC_CCR_DELAY_MASK        (0xFUL << ADC_CCR_DELAY_POS)
#define ADC_CCR_DMA_POS           (14U)
#define ADC_CCR_DMA_MASK          (0x3UL << ADC_CCR_DMA_POS)
#define ADC_CCR_ADCPRE_POS        (16U)
#define ADC_CCR_ADCPRE_MASK       (0x3UL << ADC_CCR_ADCPRE_POS)
#define ADC_CCR_VBATE_MASK        MH_BIT(22U)
#define ADC_CCR_TSVREFE_MASK      MH_BIT(23U)

/* ========================================================================= */
/* PWR Register Block                                                        */
/* ========================================================================= */

typedef struct {
    __IO uint32_t cr;        /*!< 0x00: Power control register */
    __IO uint32_t csr;       /*!< 0x04: Power control/status register */
    uint32_t      reserved0; /*!< 0x08: Reserved */
    uint32_t      reserved1; /*!< 0x0C: Reserved */
    __IO uint32_t wkup;      /*!< 0x10: Wakeup control register */
} pwr_reg_t;

#define PWR                       ((pwr_reg_t *)PWR_BASE)

#define PWR_CR_DBP_MASK           MH_BIT(8U)
#define PWR_CSR_WUF_MASK          MH_BIT(0U)
#define PWR_CSR_SBF_MASK          MH_BIT(1U)
#define PWR_CSR_PVDO_MASK         MH_BIT(2U)
#define PWR_CSR_BRR_MASK          MH_BIT(3U)
#define PWR_CSR_EWUP_MASK         MH_BIT(8U)
#define PWR_CSR_BRE_MASK          MH_BIT(9U)

/* ========================================================================= */
/* RTC Register Block                                                        */
/* ========================================================================= */

typedef struct {
    __IO uint32_t tr;        /*!< 0x00: Time register */
    __IO uint32_t dr;        /*!< 0x04: Date register */
    __IO uint32_t cr;        /*!< 0x08: Control register */
    __IO uint32_t isr;       /*!< 0x0C: Initialization and status register */
    __IO uint32_t prer;      /*!< 0x10: Prescaler register */
    __IO uint32_t wutr;      /*!< 0x14: Wakeup timer register */
    __IO uint32_t calibr;    /*!< 0x18: Calibration register */
    __IO uint32_t alrmar;    /*!< 0x1C: Alarm A register */
    __IO uint32_t alrmbr;    /*!< 0x20: Alarm B register */
    __IO uint32_t wpr;       /*!< 0x24: Write protection register */
    __IO uint32_t ssr;       /*!< 0x28: Sub second register */
    __IO uint32_t shiftr;    /*!< 0x2C: Shift control register */
    __IO uint32_t tstr;      /*!< 0x30: Timestamp time register */
    __IO uint32_t tsdr;      /*!< 0x34: Timestamp date register */
    __IO uint32_t tsssr;     /*!< 0x38: Timestamp sub second register */
    __IO uint32_t calr;      /*!< 0x3C: Calibration register */
    __IO uint32_t tafcr;     /*!< 0x40: Tamper and AF configuration register */
    __IO uint32_t alrmassr;  /*!< 0x44: Alarm A sub second register */
    __IO uint32_t alrmbssr;  /*!< 0x48: Alarm B sub second register */
    uint32_t      reserved0; /*!< 0x4C: Reserved */
    __IO uint32_t bkpr[20];  /*!< 0x50-0x9C: Backup registers 0..19 */
} rtc_reg_t;

#define RTC                       ((rtc_reg_t *)RTC_BASE)

/* ========================================================================= */
/* EXTI Register Block                                                       */
/* ========================================================================= */

typedef struct {
    __IO uint32_t imr;   /*!< 0x00: Interrupt mask register */
    __IO uint32_t emr;   /*!< 0x04: Event mask register */
    __IO uint32_t rtsr;  /*!< 0x08: Rising trigger selection register */
    __IO uint32_t ftsr;  /*!< 0x0C: Falling trigger selection register */
    __IO uint32_t swier; /*!< 0x10: Software interrupt event register */
    __IO uint32_t pr;    /*!< 0x14: Pending register */
} exti_reg_t;

#define EXTI                      ((exti_reg_t *)EXTI_BASE)

/* ========================================================================= */
/* SYSCFG & MH Extended SYSCFG Register Blocks                               */
/* ========================================================================= */

typedef struct {
    __IO uint32_t memrmp;      /*!< 0x00: Memory remap register */
    __IO uint32_t pmc;         /*!< 0x04: Peripheral mode configuration register */
    __IO uint32_t exticr[4];   /*!< 0x08-0x14: External interrupt configuration registers */
    uint32_t      reserved[2]; /*!< 0x18-0x1C: Reserved */
    __IO uint32_t cmpcr;       /*!< 0x20: Compensation cell control register */
} syscfg_reg_t;

typedef struct {
    __IO uint32_t syscfg_lock;     /*!< 0x00: System configuration unlock register */
    uint32_t      reserved0[47];   /*!< 0x04-0xBF: Reserved */
    __IO uint32_t sensor_en;       /*!< 0xC0: Sensor enable */
    uint32_t      reserved1[2];    /*!< 0xC4-0xCB: Reserved */
    __IO uint32_t ssc_clk_en;      /*!< 0xCC: Crypto/SSC clock divider & enable */
} mhsyscfg_reg_t;

#define SYSCFG                    ((syscfg_reg_t *)SYSCFG_BASE)
#define MHSYSCFG                  ((mhsyscfg_reg_t *)MHSYSCFG_BASE)

/* ========================================================================= */
/* COMP Register Block                                                       */
/* ========================================================================= */

typedef struct {
    __IO uint32_t csr0;         /*!< 0x00: COMP1/COMP2 control & status register */
    __IO uint32_t ctrl0;        /*!< 0x04: COMP1/COMP2 extended control register */
    uint32_t      reserved0[10];/*!< 0x08-0x2F: Reserved */
    __IO uint32_t csr1;         /*!< 0x30: COMP3/COMP4 control & status register */
    __IO uint32_t ctrl1;        /*!< 0x34: COMP3/COMP4 extended control register */
} comp_reg_t;

#define COMP                      ((comp_reg_t *)COMP_BASE)

/* ========================================================================= */
/* CRC Register Block                                                        */
/* ========================================================================= */

typedef struct {
    __IO uint32_t dr;        /*!< 0x00: Data register */
    __IO uint8_t  idr;       /*!< 0x04: Independent data register */
    uint8_t       reserved0; /*!< 0x05: Reserved */
    uint16_t      reserved1; /*!< 0x06: Reserved */
    __IO uint32_t cr;        /*!< 0x08: Control register */
    __IO uint32_t csr;       /*!< 0x0C: Mode & polynomial control register */
    __IO uint32_t ini;       /*!< 0x10: Initial value register */
    __IO uint32_t xor_val;   /*!< 0x14: Final XOR value register */
} crc_reg_t;

#define CRC                       ((crc_reg_t *)CRC_BASE)

#define CRC_CR_RESET_MASK         MH_BIT(0U)

/* ========================================================================= */
/* RNG Register Block                                                        */
/* ========================================================================= */

typedef struct {
    __IO uint32_t cr; /*!< 0x00: Control register */
    __IO uint32_t sr; /*!< 0x04: Status register */
    __IO uint32_t dr; /*!< 0x08: Data register */
} rng_reg_t;

#define RNG                       ((rng_reg_t *)RNG_BASE)

#define RNG_CR_RNGEN_MASK         MH_BIT(2U)
#define RNG_CR_IE_MASK            MH_BIT(3U)
#define RNG_SR_DRDY_MASK          MH_BIT(0U)
#define RNG_SR_CECS_MASK          MH_BIT(1U)
#define RNG_SR_SECS_MASK          MH_BIT(2U)
#define RNG_SR_CEIS_MASK          MH_BIT(5U)
#define RNG_SR_SEIS_MASK          MH_BIT(6U)

/* ========================================================================= */
/* DAC Register Block                                                        */
/* ========================================================================= */

typedef struct {
    __IO uint32_t cr;      /*!< 0x00: Control register */
    __IO uint32_t swtrigr; /*!< 0x04: Software trigger register */
    __IO uint32_t dhr12r1; /*!< 0x08: Channel 1 12-bit right-aligned data */
    __IO uint32_t dhr12l1; /*!< 0x0C: Channel 1 12-bit left-aligned data */
    __IO uint32_t dhr8r1;  /*!< 0x10: Channel 1 8-bit right-aligned data */
    __IO uint32_t dhr12r2; /*!< 0x14: Channel 2 12-bit right-aligned data */
    __IO uint32_t dhr12l2; /*!< 0x18: Channel 2 12-bit left-aligned data */
    __IO uint32_t dhr8r2;  /*!< 0x1C: Channel 2 8-bit right-aligned data */
    __IO uint32_t dhr12rd; /*!< 0x20: Dual 12-bit right-aligned data */
    __IO uint32_t dhr12ld; /*!< 0x24: Dual 12-bit left-aligned data */
    __IO uint32_t dhr8rd;  /*!< 0x28: Dual 8-bit right-aligned data */
    __IO uint32_t dor1;    /*!< 0x2C: Channel 1 data output register */
    __IO uint32_t dor2;    /*!< 0x30: Channel 2 data output register */
    __IO uint32_t sr;      /*!< 0x34: Status register */
} dac_reg_t;

#define DAC                       ((dac_reg_t *)DAC_BASE)

/* ========================================================================= */
/* CAN / CAN FD Register Block                                               */
/* ========================================================================= */

typedef struct {
    __IO uint32_t tir;  /*!< TX mailbox identifier register */
    __IO uint32_t tdtr; /*!< TX mailbox data length & timestamp register */
    __IO uint32_t tdlr; /*!< TX mailbox data low register */
    __IO uint32_t tdhr; /*!< TX mailbox data high register */
} can_tx_mailbox_reg_t;

typedef struct {
    __IO uint32_t rir;  /*!< RX FIFO mailbox identifier register */
    __IO uint32_t rdtr; /*!< RX FIFO mailbox data length & timestamp register */
    __IO uint32_t rdlr; /*!< RX FIFO mailbox data low register */
    __IO uint32_t rdhr; /*!< RX FIFO mailbox data high register */
} can_fifo_mailbox_reg_t;

typedef struct {
    __IO uint32_t fr1; /*!< Filter bank register 1 */
    __IO uint32_t fr2; /*!< Filter bank register 2 */
} can_filter_reg_t;

typedef struct {
    __IO uint32_t          mcr;         /*!< 0x000: Master control register */
    __IO uint32_t          msr;         /*!< 0x004: Master status register */
    __IO uint32_t          tsr;         /*!< 0x008: Transmit status register */
    __IO uint32_t          rf0r;        /*!< 0x00C: Receive FIFO 0 register */
    __IO uint32_t          rf1r;        /*!< 0x010: Receive FIFO 1 register */
    __IO uint32_t          ier;         /*!< 0x014: Interrupt enable register */
    __IO uint32_t          esr;         /*!< 0x018: Error status register */
    __IO uint32_t          btr;         /*!< 0x01C: Bit timing register */
    __IO uint32_t          fdctl;       /*!< 0x020: CAN FD control register */
    __IO uint32_t          fdsr;        /*!< 0x024: CAN FD status register */
    __IO uint32_t          fdtdc;       /*!< 0x028: CAN FD transmitter delay compensation */
    __IO uint32_t          dbtr;        /*!< 0x02C: CAN FD data bit timing register */
    uint32_t               reserved0[84];
    can_tx_mailbox_reg_t   tx_mb[3];    /*!< 0x180-0x1AC: TX mailboxes 0..2 */
    can_fifo_mailbox_reg_t rx_fifo[2];  /*!< 0x1B0-0x1CC: RX FIFOs 0..1 */
    uint32_t               reserved1[12];
    __IO uint32_t          fmr;         /*!< 0x200: Filter master register */
    __IO uint32_t          fm1r;        /*!< 0x204: Filter mode register */
    uint32_t               reserved2;
    __IO uint32_t          fs1r;        /*!< 0x20C: Filter scale register */
    uint32_t               reserved3;
    __IO uint32_t          ffa1r;       /*!< 0x214: Filter FIFO assignment register */
    uint32_t               reserved4;
    __IO uint32_t          fa1r;        /*!< 0x21C: Filter activation register */
    uint32_t               reserved5[8];
    can_filter_reg_t       filter[28];  /*!< 0x240-0x31C: Filter banks 0..27 */
} can_reg_t;

#define CAN1                      ((can_reg_t *)CAN1_BASE)
#define CAN2                      ((can_reg_t *)CAN2_BASE)

/* ========================================================================= */
/* IWDG Register Block                                                       */
/* ========================================================================= */

typedef struct {
    __IO uint32_t kr;  /*!< 0x00: Key register */
    __IO uint32_t pr;  /*!< 0x04: Prescaler register */
    __IO uint32_t rlr; /*!< 0x08: Reload register */
    __IO uint32_t sr;  /*!< 0x0C: Status register */
} iwdg_reg_t;

#define IWDG                      ((iwdg_reg_t *)IWDG_BASE)

/* ========================================================================= */
/* WWDG Register Block                                                       */
/* ========================================================================= */

typedef struct {
    __IO uint32_t cr;  /*!< 0x00: Control register */
    __IO uint32_t cfr; /*!< 0x04: Configuration register */
    __IO uint32_t sr;  /*!< 0x08: Status register */
} wwdg_reg_t;

#define WWDG                      ((wwdg_reg_t *)WWDG_BASE)

#define WWDG_CR_WDGA_MASK         MH_BIT(7U)
#define WWDG_CFR_EWI_MASK         MH_BIT(9U)

/* ========================================================================= */
/* OPAMP Register Block (MH242x SYSCFG+0x38)                                 */
/* ========================================================================= */

typedef struct {
    __IO uint32_t ctrl; /*!< 0x00: OPAMP control register */
} opamp_reg_t;

#define OPAMP1                    ((opamp_reg_t *)(OPAMP_BASE + 0x00UL))
#define OPAMP2                    ((opamp_reg_t *)(OPAMP_BASE + 0x04UL))
#define OPAMP3                    ((opamp_reg_t *)(OPAMP_BASE + 0x08UL))
#define OPAMP4                    ((opamp_reg_t *)(OPAMP_BASE + 0x0CUL))

/* ========================================================================= */
/* TIM Register Block                                                        */
/* ========================================================================= */

typedef struct {
    __IO uint16_t cr1;        /*!< 0x00: Control register 1 */
    uint16_t      reserved0;
    __IO uint16_t cr2;        /*!< 0x04: Control register 2 */
    uint16_t      reserved1;
    __IO uint16_t smcr;       /*!< 0x08: Slave mode control register */
    uint16_t      reserved2;
    __IO uint16_t dier;       /*!< 0x0C: DMA/interrupt enable register */
    uint16_t      reserved3;
    __IO uint16_t sr;         /*!< 0x10: Status register */
    uint16_t      reserved4;
    __IO uint16_t egr;        /*!< 0x14: Event generation register */
    uint16_t      reserved5;
    __IO uint16_t ccmr1;      /*!< 0x18: Capture/compare mode register 1 */
    uint16_t      reserved6;
    __IO uint16_t ccmr2;      /*!< 0x1C: Capture/compare mode register 2 */
    uint16_t      reserved7;
    __IO uint16_t ccer;       /*!< 0x20: Capture/compare enable register */
    uint16_t      reserved8;
    __IO uint32_t cnt;        /*!< 0x24: Counter register */
    __IO uint16_t psc;        /*!< 0x28: Prescaler register */
    uint16_t      reserved9;
    __IO uint32_t arr;        /*!< 0x2C: Auto-reload register */
    __IO uint16_t rcr;        /*!< 0x30: Repetition counter register */
    uint16_t      reserved10;
    __IO uint32_t ccr1;       /*!< 0x34: Capture/compare register 1 */
    __IO uint32_t ccr2;       /*!< 0x38: Capture/compare register 2 */
    __IO uint32_t ccr3;       /*!< 0x3C: Capture/compare register 3 */
    __IO uint32_t ccr4;       /*!< 0x40: Capture/compare register 4 */
    __IO uint16_t bdtr;       /*!< 0x44: Break and dead-time register */
    uint16_t      reserved11;
    __IO uint16_t dcr;        /*!< 0x48: DMA control register */
    uint16_t      reserved12;
    __IO uint16_t dmar;       /*!< 0x4C: DMA address for full transfer */
    uint16_t      reserved13;
    __IO uint16_t or_reg;     /*!< 0x50: Option register */
    uint16_t      reserved14;
} tim_reg_t;

#define TIM1                      ((tim_reg_t *)TIM1_BASE)
#define TIM2                      ((tim_reg_t *)TIM2_BASE)
#define TIM3                      ((tim_reg_t *)TIM3_BASE)
#define TIM4                      ((tim_reg_t *)TIM4_BASE)
#define TIM5                      ((tim_reg_t *)TIM5_BASE)
#define TIM6                      ((tim_reg_t *)TIM6_BASE)
#define TIM7                      ((tim_reg_t *)TIM7_BASE)
#define TIM8                      ((tim_reg_t *)TIM8_BASE)
#define TIM9                      ((tim_reg_t *)TIM9_BASE)
#define TIM10                     ((tim_reg_t *)TIM10_BASE)
#define TIM11                     ((tim_reg_t *)TIM11_BASE)
#define TIM12                     ((tim_reg_t *)TIM12_BASE)
#define TIM13                     ((tim_reg_t *)TIM13_BASE)
#define TIM14                     ((tim_reg_t *)TIM14_BASE)
#define TIM20                     ((tim_reg_t *)TIM20_BASE)

/* ========================================================================= */
/* I2C Register Block                                                        */
/* ========================================================================= */

typedef struct {
    __IO uint16_t cr1;       /*!< 0x00: Control register 1 */
    uint16_t      reserved0;
    __IO uint16_t cr2;       /*!< 0x04: Control register 2 */
    uint16_t      reserved1;
    __IO uint16_t oar1;      /*!< 0x08: Own address register 1 */
    uint16_t      reserved2;
    __IO uint16_t oar2;      /*!< 0x0C: Own address register 2 */
    uint16_t      reserved3;
    __IO uint16_t dr;        /*!< 0x10: Data register */
    uint16_t      reserved4;
    __IO uint16_t sr1;       /*!< 0x14: Status register 1 */
    uint16_t      reserved5;
    __IO uint16_t sr2;       /*!< 0x18: Status register 2 */
    uint16_t      reserved6;
    __IO uint16_t ccr;       /*!< 0x1C: Clock control register */
    uint16_t      reserved7;
    __IO uint16_t trise;     /*!< 0x20: TRISE register */
    uint16_t      reserved8;
    __IO uint16_t fltr;      /*!< 0x24: FLTR register */
    uint16_t      reserved9;
} i2c_reg_t;

#define I2C1                      ((i2c_reg_t *)I2C1_BASE)
#define I2C2                      ((i2c_reg_t *)I2C2_BASE)
#define I2C3                      ((i2c_reg_t *)I2C3_BASE)

/* ========================================================================= */
/* SPI / I2S Register Block                                                  */
/* ========================================================================= */

typedef struct {
    __IO uint16_t cr1;       /*!< 0x00: Control register 1 */
    uint16_t      reserved0;
    __IO uint16_t cr2;       /*!< 0x04: Control register 2 */
    uint16_t      reserved1;
    __IO uint16_t sr;        /*!< 0x08: Status register */
    uint16_t      reserved2;
    __IO uint16_t dr;        /*!< 0x0C: Data register */
    uint16_t      reserved3;
    __IO uint16_t crcpr;     /*!< 0x10: CRC polynomial register */
    uint16_t      reserved4;
    __IO uint16_t rxcrcr;    /*!< 0x14: RX CRC register */
    uint16_t      reserved5;
    __IO uint16_t txcrcr;    /*!< 0x18: TX CRC register */
    uint16_t      reserved6;
    __IO uint16_t i2scfgr;   /*!< 0x1C: I2S configuration register */
    uint16_t      reserved7;
    __IO uint16_t i2spr;     /*!< 0x20: I2S prescaler register */
    uint16_t      reserved8;
} spi_reg_t;

#define SPI1                      ((spi_reg_t *)SPI1_BASE)
#define SPI2                      ((spi_reg_t *)SPI2_BASE)
#define SPI3                      ((spi_reg_t *)SPI3_BASE)
#define SPI4                      ((spi_reg_t *)SPI4_BASE)
#define SPI5                      ((spi_reg_t *)SPI5_BASE)
#define SPI6                      ((spi_reg_t *)SPI6_BASE)
#define I2S2EXT                   ((spi_reg_t *)I2S2EXT_BASE)
#define I2S3EXT                   ((spi_reg_t *)I2S3EXT_BASE)

/* ========================================================================= */
/* QSPI / OSPI Register Block (MH242x)                                       */
/* ========================================================================= */

typedef struct {
    __IO uint32_t cr;        /*!< 0x00: Control register */
    __IO uint32_t dcr;       /*!< 0x04: Device configuration register */
    __IO uint32_t sr;        /*!< 0x08: Status register */
    __IO uint32_t fcr;       /*!< 0x0C: Flag clear register */
    __IO uint32_t dlr;       /*!< 0x10: Data length register */
    __IO uint32_t ccr;       /*!< 0x14: Communication configuration register */
    __IO uint32_t ar;        /*!< 0x18: Address register */
    __IO uint32_t abr;       /*!< 0x1C: Alternate bytes register */
    __IO uint32_t dr;        /*!< 0x20: Data register */
    __IO uint32_t psmkr;     /*!< 0x24: Polling status mask register */
    __IO uint32_t psmar;     /*!< 0x28: Polling status match register */
    __IO uint32_t pir;       /*!< 0x2C: Polling interval register */
    __IO uint32_t lptr;      /*!< 0x30: Low-power timeout register */
    uint32_t      reserved0[3];
    __IO uint32_t cr0;       /*!< 0x40: Extended control 0 */
    uint32_t      reserved1[3];
    __IO uint32_t cfg;       /*!< 0x50: Extended configuration */
    uint32_t      reserved2[3];
    __IO uint32_t cr1;       /*!< 0x60: 8-bit data configuration */
    uint32_t      reserved3[2];
    __IO uint32_t wr_ccr;    /*!< 0x6C: Memory-mapped write CCR */
    __IO uint32_t dly0;      /*!< 0x70: Delay register 0 */
    __IO uint32_t dly1;      /*!< 0x74: Delay register 1 */
    __IO uint32_t dly2;      /*!< 0x78: Delay register 2 */
    __IO uint32_t dly3;      /*!< 0x7C: Delay register 3 */
} xspi_reg_t;

#define QUADSPI                   ((xspi_reg_t *)QSPI_REG_BASE)
#define OSPI                      ((xspi_reg_t *)OSPI_REG_BASE)

/* ========================================================================= */
/* SDIO Register Block                                                       */
/* ========================================================================= */

typedef struct {
    __IO uint32_t power;     /*!< 0x00: Power control register */
    __IO uint32_t clkcr;     /*!< 0x04: Clock control register */
    __IO uint32_t arg;       /*!< 0x08: Argument register */
    __IO uint32_t cmd;       /*!< 0x0C: Command register */
    __I  uint32_t respcmd;   /*!< 0x10: Command response register */
    __I  uint32_t resp1;     /*!< 0x14: Response 1 register */
    __I  uint32_t resp2;     /*!< 0x18: Response 2 register */
    __I  uint32_t resp3;     /*!< 0x1C: Response 3 register */
    __I  uint32_t resp4;     /*!< 0x20: Response 4 register */
    __IO uint32_t dtimer;    /*!< 0x24: Data timer register */
    __IO uint32_t dlen;      /*!< 0x28: Data length register */
    __IO uint32_t dctrl;     /*!< 0x2C: Data control register */
    __I  uint32_t dcount;    /*!< 0x30: Data counter register */
    __I  uint32_t sta;       /*!< 0x34: Status register */
    __IO uint32_t icr;       /*!< 0x38: Interrupt clear register */
    __IO uint32_t mask;      /*!< 0x3C: Mask register */
    uint32_t      reserved0[2];
    __I  uint32_t fifocnt;   /*!< 0x48: FIFO counter register */
    uint32_t      reserved1[13];
    __IO uint32_t fifo;      /*!< 0x80: Data FIFO register */
} sdio_reg_t;

#define SDIO                      ((sdio_reg_t *)SDIO_BASE)

/* ========================================================================= */
/* FSMC Bank1 Register Blocks                                                */
/* ========================================================================= */

typedef struct {
    __IO uint32_t btcr[8];   /*!< 0x00-0x1C: NOR/PSRAM BCR/BTR pairs */
} fsmc_bank1_reg_t;

typedef struct {
    __IO uint32_t bwtr[7];   /*!< 0x104-0x11C: NOR/PSRAM write timing registers */
} fsmc_bank1e_reg_t;

typedef struct {
    __IO uint32_t pcr;       /*!< 0x00: NAND Flash control register */
    __IO uint32_t sr;        /*!< 0x04: FIFO status and interrupt register */
    __IO uint32_t pmem;      /*!< 0x08: Common memory space timing register */
    __IO uint32_t patt;      /*!< 0x0C: Attribute memory space timing register */
    uint32_t      reserved0; /*!< 0x10: Reserved */
    __IO uint32_t eccr;      /*!< 0x14: ECC result register */
} fsmc_bank2_3_reg_t;

typedef struct {
    __IO uint32_t pcr;       /*!< 0x00: PC Card control register */
    __IO uint32_t sr;        /*!< 0x04: FIFO status and interrupt register */
    __IO uint32_t pmem;      /*!< 0x08: Common memory space timing register */
    __IO uint32_t patt;      /*!< 0x0C: Attribute memory space timing register */
    __IO uint32_t pio;       /*!< 0x10: I/O space timing register */
} fsmc_bank4_reg_t;

#define FSMC_BANK1                ((fsmc_bank1_reg_t *)FSMC_BANK1_BASE)
#define FSMC_BANK1E               ((fsmc_bank1e_reg_t *)FSMC_BANK1E_BASE)
#define FSMC_BANK2                ((fsmc_bank2_3_reg_t *)FSMC_BANK2_BASE)
#define FSMC_BANK3                ((fsmc_bank2_3_reg_t *)FSMC_BANK3_BASE)
#define FSMC_BANK4                ((fsmc_bank4_reg_t *)FSMC_BANK4_BASE)

/* ========================================================================= */
/* Ethernet MAC / DMA Register Block                                         */
/* ========================================================================= */

typedef struct {
    __IO uint32_t maccr;
    __IO uint32_t macffr;
    __IO uint32_t machthr;
    __IO uint32_t machtlr;
    __IO uint32_t macmiiar;
    __IO uint32_t macmiidr;
    __IO uint32_t macfcr;
    __IO uint32_t macvlantr;
    uint32_t      reserved0[2];
    __IO uint32_t macrwuffr;
    __IO uint32_t macpmtcsr;
    uint32_t      reserved1[2];
    __IO uint32_t macsr;
    __IO uint32_t macimr;
    __IO uint32_t maca0hr;
    __IO uint32_t maca0lr;
    __IO uint32_t maca1hr;
    __IO uint32_t maca1lr;
    __IO uint32_t maca2hr;
    __IO uint32_t maca2lr;
    __IO uint32_t maca3hr;
    __IO uint32_t maca3lr;
    uint32_t      reserved2[40];
    __IO uint32_t mmccr;
    __IO uint32_t mmcrir;
    __IO uint32_t mmctir;
    __IO uint32_t mmcrimr;
    __IO uint32_t mmctimr;
    uint32_t      reserved3[14];
    __IO uint32_t mmctgfsccr;
    __IO uint32_t mmctgfmsccr;
    uint32_t      reserved4[5];
    __IO uint32_t mmctgfcr;
    uint32_t      reserved5[10];
    __IO uint32_t mmcrfcecr;
    __IO uint32_t mmcrfaecr;
    uint32_t      reserved6[10];
    __IO uint32_t mmcrgufcr;
    uint32_t      reserved7[334];
    __IO uint32_t ptptscr;
    __IO uint32_t ptpssir;
    __IO uint32_t ptptshr;
    __IO uint32_t ptptslr;
    __IO uint32_t ptptshur;
    __IO uint32_t ptptslur;
    __IO uint32_t ptptsar;
    __IO uint32_t ptptthr;
    __IO uint32_t ptpttlr;
    uint32_t      reserved8;
    __IO uint32_t ptptssr;
    uint32_t      reserved9[565];
    __IO uint32_t dmabmr;
    __IO uint32_t dmatpdr;
    __IO uint32_t dmarpdr;
    __IO uint32_t dmardlar;
    __IO uint32_t dmatdlar;
    __IO uint32_t dmasr;
    __IO uint32_t dmaomr;
    __IO uint32_t dmaier;
    __IO uint32_t dmamfbocr;
    __IO uint32_t dmarswtr;
    uint32_t      reserved10[8];
    __IO uint32_t dmachtdr;
    __IO uint32_t dmachrdr;
    __IO uint32_t dmachtbar;
    __IO uint32_t dmachrbar;
} eth_reg_t;

#define ETH                       ((eth_reg_t *)ETH_BASE)

/* ========================================================================= */
/* DBGMCU Register Block                                                     */
/* ========================================================================= */

typedef struct {
    __IO uint32_t idcode; /*!< 0x00: MCU device ID code */
    __IO uint32_t cr;     /*!< 0x04: Debug MCU configuration register */
    __IO uint32_t apb1fz; /*!< 0x08: Debug MCU APB1 freeze register */
    __IO uint32_t apb2fz; /*!< 0x0C: Debug MCU APB2 freeze register */
} dbgmcu_reg_t;

#define DBGMCU                    ((dbgmcu_reg_t *)DBGMCU_BASE)

/* ========================================================================= */
/* SDRAM Register Block                                                      */
/* ========================================================================= */

typedef struct {
    __IO uint32_t sconr;      /*!< 0x00: SDRAM configuration register */
    __IO uint32_t stmg0r;     /*!< 0x04: SDRAM timing register 0 */
    __IO uint32_t stmg1r;     /*!< 0x08: SDRAM timing register 1 */
    __IO uint32_t sctlr;      /*!< 0x0C: SDRAM control register */
    __IO uint32_t srefr;      /*!< 0x10: SDRAM refresh register */
    __IO uint32_t scslr0_low; /*!< 0x14: SDRAM chip select 0 low register */
    __IO uint32_t scslr1_low; /*!< 0x18: SDRAM chip select 1 low register */
    uint32_t      reserved0[14];
    __IO uint32_t smskr0;     /*!< 0x54: SDRAM address mask register 0 */
    __IO uint32_t smskr1;     /*!< 0x58: SDRAM address mask register 1 */
} sdram_reg_t;

#define SDRAM                     ((sdram_reg_t *)SDRAM_BASE)

/* ========================================================================= */
/* DCMI Register Block                                                       */
/* ========================================================================= */

typedef struct {
    __IO uint32_t cr;      /*!< 0x00: Control register */
    __IO uint32_t sr;      /*!< 0x04: Status register */
    __IO uint32_t risr;    /*!< 0x08: Raw interrupt status register */
    __IO uint32_t ier;     /*!< 0x0C: Interrupt enable register */
    __IO uint32_t misr;    /*!< 0x10: Masked interrupt status register */
    __IO uint32_t icr;     /*!< 0x14: Interrupt clear register */
    __IO uint32_t escr;    /*!< 0x18: Embedded synchronization code register */
    __IO uint32_t esur;    /*!< 0x1C: Embedded synchronization unmask register */
    __IO uint32_t cwstrtr; /*!< 0x20: Crop window start register */
    __IO uint32_t cwsizer; /*!< 0x24: Crop window size register */
    __IO uint32_t dr;      /*!< 0x28: Data register */
} dcmi_reg_t;

#define DCMI                      ((dcmi_reg_t *)DCMI_BASE)

/* ========================================================================= */
/* LTDC Register Blocks                                                      */
/* ========================================================================= */

typedef struct {
    uint32_t      reserved0[2];
    __IO uint32_t sscr;         /*!< 0x08: Synchronization size configuration register */
    __IO uint32_t bpcr;         /*!< 0x0C: Back porch configuration register */
    __IO uint32_t awcr;         /*!< 0x10: Active width configuration register */
    __IO uint32_t twcr;         /*!< 0x14: Total width configuration register */
    __IO uint32_t gcr;          /*!< 0x18: Global control register */
    uint32_t      reserved1[2];
    __IO uint32_t srcr;         /*!< 0x24: Shadow reload configuration register */
    uint32_t      reserved2;
    __IO uint32_t bccr;         /*!< 0x2C: Background color configuration register */
    uint32_t      reserved3;
    __IO uint32_t ier;          /*!< 0x34: Interrupt enable register */
    __IO uint32_t isr;          /*!< 0x38: Interrupt status register */
    __IO uint32_t icr;          /*!< 0x3C: Interrupt clear register */
    __IO uint32_t lipcr;        /*!< 0x40: Line interrupt position configuration register */
    __IO uint32_t cpsr;         /*!< 0x44: Current position status register */
    __IO uint32_t cdsr;         /*!< 0x48: Current display status register */
    uint32_t      reserved4[5];
    __IO uint32_t cfg0;         /*!< 0x60: Extended configuration register 0 */
} ltdc_reg_t;

typedef struct {
    __IO uint32_t cr;           /*!< 0x00: Layer control register */
    __IO uint32_t whpcr;        /*!< 0x04: Window horizontal position register */
    __IO uint32_t wvpcr;        /*!< 0x08: Window vertical position register */
    __IO uint32_t ckcr;         /*!< 0x0C: Color keying configuration register */
    __IO uint32_t pfcr;         /*!< 0x10: Pixel format configuration register */
    __IO uint32_t cacr;         /*!< 0x14: Constant alpha configuration register */
    __IO uint32_t dccr;         /*!< 0x18: Default color configuration register */
    __IO uint32_t bfcr;         /*!< 0x1C: Blending factors configuration register */
    uint32_t      reserved0[2];
    __IO uint32_t cfbar;        /*!< 0x28: Color frame buffer address register */
    __IO uint32_t cfblr;        /*!< 0x2C: Color frame buffer length register */
    __IO uint32_t cfblnr;       /*!< 0x30: Color frame buffer line number register */
    uint32_t      reserved1[3];
    __IO uint32_t clutwr;       /*!< 0x40: CLUT write register */
} ltdc_layer_reg_t;

#define LTDC                      ((ltdc_reg_t *)LTDC_BASE)
#define LTDC_LAYER1               ((ltdc_layer_reg_t *)LTDC_LAYER1_BASE)
#define LTDC_LAYER2               ((ltdc_layer_reg_t *)LTDC_LAYER2_BASE)

/* ========================================================================= */
/* DMA2D Register Block                                                      */
/* ========================================================================= */

typedef struct {
    __IO uint32_t cr;           /*!< 0x00: Control register */
    __IO uint32_t isr;          /*!< 0x04: Interrupt status register */
    __IO uint32_t ifcr;         /*!< 0x08: Interrupt flag clear register */
    __IO uint32_t fgmar;        /*!< 0x0C: Foreground memory address register */
    __IO uint32_t fgor;         /*!< 0x10: Foreground offset register */
    __IO uint32_t bgmar;        /*!< 0x14: Background memory address register */
    __IO uint32_t bgor;         /*!< 0x18: Background offset register */
    __IO uint32_t fgpfccr;      /*!< 0x1C: Foreground PFC control register */
    __IO uint32_t fgcolr;       /*!< 0x20: Foreground color register */
    __IO uint32_t bgpfccr;      /*!< 0x24: Background PFC control register */
    __IO uint32_t bgcolr;       /*!< 0x28: Background color register */
    __IO uint32_t fgcmar;       /*!< 0x2C: Foreground CLUT memory address register */
    __IO uint32_t bgcmar;       /*!< 0x30: Background CLUT memory address register */
    __IO uint32_t opfccr;       /*!< 0x34: Output PFC control register */
    __IO uint32_t ocolr;        /*!< 0x38: Output color register */
    __IO uint32_t omar;         /*!< 0x3C: Output memory address register */
    __IO uint32_t oor;          /*!< 0x40: Output offset register */
    __IO uint32_t nlr;          /*!< 0x44: Number of line register */
    __IO uint32_t lwr;          /*!< 0x48: Line watermark register */
    __IO uint32_t amtcr;        /*!< 0x4C: AHB master timer configuration register */
    uint32_t      reserved0[236];
    __IO uint32_t fgclut[256];  /*!< 0x400: Foreground CLUT */
    __IO uint32_t bgclut[256];  /*!< 0x800: Background CLUT */
} dma2d_reg_t;

#define DMA2D                     ((dma2d_reg_t *)DMA2D_BASE)

#ifdef __cplusplus
}
#endif

#endif /* MH242X_REG_H */
