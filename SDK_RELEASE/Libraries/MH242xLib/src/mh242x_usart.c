/**
 * @file    mh242x_usart.c
 * @brief   USART / UART peripheral driver implementation for MH242x series MCUs.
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

#include "mh242x_usart.h"
#include "mh242x_rcc.h"

void usart_deinit(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart == USART1) {
        rcc_apb2_reset_enable(RCC_APB2_USART1);
        rcc_apb2_reset_disable(RCC_APB2_USART1);
    } else if (usart == USART2) {
        rcc_apb1_reset_enable(RCC_APB1_USART2);
        rcc_apb1_reset_disable(RCC_APB1_USART2);
    } else if (usart == USART3) {
        rcc_apb1_reset_enable(RCC_APB1_USART3);
        rcc_apb1_reset_disable(RCC_APB1_USART3);
    } else if (usart == UART4) {
        rcc_apb1_reset_enable(RCC_APB1_UART4);
        rcc_apb1_reset_disable(RCC_APB1_UART4);
    } else if (usart == UART5) {
        rcc_apb1_reset_enable(RCC_APB1_UART5);
        rcc_apb1_reset_disable(RCC_APB1_UART5);
    } else if (usart == USART6) {
        rcc_apb2_reset_enable(RCC_APB2_USART6);
        rcc_apb2_reset_disable(RCC_APB2_USART6);
    } else if (usart == UART7) {
        rcc_apb1_reset_enable(RCC_APB1_UART7);
        rcc_apb1_reset_disable(RCC_APB1_UART7);
    } else if (usart == UART8) {
        rcc_apb1_reset_enable(RCC_APB1_UART8);
        rcc_apb1_reset_disable(RCC_APB1_UART8);
    }
}

void usart_cfg_default(usart_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    cfg->baudrate  = 115200UL;
    cfg->word_len  = USART_WORD_LEN_8B;
    cfg->stop_bits = USART_STOP_BITS_1;
    cfg->parity    = USART_PARITY_NONE;
    cfg->flow_ctrl = USART_FLOW_CTRL_NONE;
    cfg->mode      = USART_MODE_TX_RX;
}

mh_status_t usart_baudrate_set(usart_reg_t *usart, uint32_t baudrate)
{
    rcc_clocks_t clocks;
    uint32_t     pclk;
    uint32_t     usartdiv;

    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if ((usart == NULL) || (baudrate == 0UL)) {
        return MH_ERR_PARAM;
    }

    rcc_clocks_get(&clocks);
    if ((usart == USART1) || (usart == USART6)) {
        pclk = clocks.pclk2;
    } else {
        pclk = clocks.pclk1;
    }

    /* Compute rounded fixed-point divider without 32-bit overflow at high PCLK (e.g. 240 MHz) */
    usartdiv = (uint32_t)(((uint64_t)pclk + ((uint64_t)baudrate / 2ULL)) / (uint64_t)baudrate);

    if ((usart->cr1 & USART_CR1_OVER8_MASK) != 0U) {
        /* OVER8=1: BRR[15:4] = mantissa, BRR[3] = 0, BRR[2:0] = fraction */
        uint32_t mantissa = usartdiv >> 3U;
        uint32_t fraction = usartdiv & 0x07UL;
        usart->brr        = (uint16_t)((mantissa << 4U) | fraction);
    } else {
        /* OVER8=0: BRR[15:4] = mantissa, BRR[3:0] = fraction */
        usart->brr = (uint16_t)usartdiv;
    }

    return MH_OK;
}

mh_status_t usart_init(usart_reg_t *usart, const usart_cfg_t *cfg)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if ((usart == NULL) || (cfg == NULL) || (cfg->baudrate == 0UL)) {
        return MH_ERR_PARAM;
    }

    /* Configure stop bits in CR2 */
    MH_REG_MOD(usart->cr2, USART_CR2_STOP_MASK, (uint16_t)cfg->stop_bits);

    /* Configure word length, parity, and TX/RX mode in CR1 */
    MH_REG_MOD(usart->cr1,
               (uint16_t)(USART_CR1_M_MASK | USART_CR1_PCE_MASK | USART_CR1_PS_MASK |
                          USART_CR1_TE_MASK | USART_CR1_RE_MASK),
               (uint16_t)((uint16_t)cfg->word_len | (uint16_t)cfg->parity |
                          (cfg->mode & USART_MODE_TX_RX)));

    /* Configure hardware flow control in CR3 (not available on UART4/UART5/UART7/UART8) */
    if ((usart != UART4) && (usart != UART5) && (usart != UART7) && (usart != UART8)) {
        MH_REG_MOD(usart->cr3,
                   (uint16_t)(USART_CR3_RTSE_MASK | USART_CR3_CTSE_MASK),
                   (uint16_t)cfg->flow_ctrl);
    }

    return usart_baudrate_set(usart, cfg->baudrate);
}

void usart_enable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    MH_REG_SET(usart->cr1, USART_CR1_UE_MASK);
}

void usart_disable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    MH_REG_CLR(usart->cr1, USART_CR1_UE_MASK);
}

void usart_oversampling8_enable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    MH_REG_SET(usart->cr1, USART_CR1_OVER8_MASK);
}

void usart_oversampling8_disable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    MH_REG_CLR(usart->cr1, USART_CR1_OVER8_MASK);
}

void usart_onebit_enable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    MH_REG_SET(usart->cr3, USART_CR3_ONEBIT_MASK);
}

void usart_onebit_disable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    MH_REG_CLR(usart->cr3, USART_CR3_ONEBIT_MASK);
}

void usart_halfduplex_enable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    MH_REG_SET(usart->cr3, USART_CR3_HDSEL_MASK);
}

void usart_halfduplex_disable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    MH_REG_CLR(usart->cr3, USART_CR3_HDSEL_MASK);
}

void usart_txrx_swap_enable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    MH_REG_SET(usart->cr4, USART_CR4_SWAP_MASK);
}

void usart_txrx_swap_disable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    MH_REG_CLR(usart->cr4, USART_CR4_SWAP_MASK);
}

void usart_data_send(usart_reg_t *usart, uint16_t data)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    usart->dr = (uint16_t)(data & 0x01FFU);
}

uint16_t usart_data_recv(const usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    return (uint16_t)(usart->dr & 0x01FFU);
}

void usart_dma_enable(usart_reg_t *usart, uint16_t dma_req)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    MH_REG_SET(usart->cr3, (uint16_t)(dma_req & (USART_DMA_RX | USART_DMA_TX)));
}

void usart_dma_disable(usart_reg_t *usart, uint16_t dma_req)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    MH_REG_CLR(usart->cr3, (uint16_t)(dma_req & (USART_DMA_RX | USART_DMA_TX)));
}

bool usart_flag_get(const usart_reg_t *usart, uint16_t flag)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    return (usart->sr & flag) != 0U;
}

void usart_flag_clear(usart_reg_t *usart, uint16_t flag)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    usart->sr = (uint16_t)(~flag);
}

void usart_flag_clear_idle(const usart_reg_t *usart)
{
    volatile uint16_t dummy;

    MH_ASSERT(USART_INSTANCE_VALID(usart));
    /* Hardware sequence to clear IDLE/ORE/NE/FE/PE: read SR followed by DR */
    dummy = usart->sr;
    dummy = usart->dr;
    (void)dummy;
}

void usart_it_enable(usart_reg_t *usart, uint32_t it)
{
    uint16_t cr1_mask = 0U;

    MH_ASSERT(USART_INSTANCE_VALID(usart));

    if ((it & USART_IT_PE) != 0UL) {
        cr1_mask |= USART_CR1_PEIE_MASK;
    }
    if ((it & USART_IT_TXE) != 0UL) {
        cr1_mask |= USART_CR1_TXEIE_MASK;
    }
    if ((it & USART_IT_TC) != 0UL) {
        cr1_mask |= USART_CR1_TCIE_MASK;
    }
    if ((it & USART_IT_RXNE) != 0UL) {
        cr1_mask |= USART_CR1_RXNEIE_MASK;
    }
    if ((it & USART_IT_IDLE) != 0UL) {
        cr1_mask |= USART_CR1_IDLEIE_MASK;
    }
    if (cr1_mask != 0U) {
        MH_REG_SET(usart->cr1, cr1_mask);
    }
    if ((it & USART_IT_LBD) != 0UL) {
        MH_REG_SET(usart->cr2, USART_CR2_LBDIE_MASK);
    }
    if ((it & USART_IT_CTS) != 0UL) {
        MH_REG_SET(usart->cr3, USART_CR3_CTSIE_MASK);
    }
    if ((it & USART_IT_ERR) != 0UL) {
        MH_REG_SET(usart->cr3, USART_CR3_EIE_MASK);
    }
}

void usart_it_disable(usart_reg_t *usart, uint32_t it)
{
    uint16_t cr1_mask = 0U;

    MH_ASSERT(USART_INSTANCE_VALID(usart));

    if ((it & USART_IT_PE) != 0UL) {
        cr1_mask |= USART_CR1_PEIE_MASK;
    }
    if ((it & USART_IT_TXE) != 0UL) {
        cr1_mask |= USART_CR1_TXEIE_MASK;
    }
    if ((it & USART_IT_TC) != 0UL) {
        cr1_mask |= USART_CR1_TCIE_MASK;
    }
    if ((it & USART_IT_RXNE) != 0UL) {
        cr1_mask |= USART_CR1_RXNEIE_MASK;
    }
    if ((it & USART_IT_IDLE) != 0UL) {
        cr1_mask |= USART_CR1_IDLEIE_MASK;
    }
    if (cr1_mask != 0U) {
        MH_REG_CLR(usart->cr1, cr1_mask);
    }
    if ((it & USART_IT_LBD) != 0UL) {
        MH_REG_CLR(usart->cr2, USART_CR2_LBDIE_MASK);
    }
    if ((it & USART_IT_CTS) != 0UL) {
        MH_REG_CLR(usart->cr3, USART_CR3_CTSIE_MASK);
    }
    if ((it & USART_IT_ERR) != 0UL) {
        MH_REG_CLR(usart->cr3, USART_CR3_EIE_MASK);
    }
}

bool usart_it_flag_get(const usart_reg_t *usart, uint32_t it)
{
    uint16_t sr;
    uint16_t cr1;

    MH_ASSERT(USART_INSTANCE_VALID(usart));

    sr  = usart->sr;
    cr1 = usart->cr1;

    if (((it & USART_IT_PE) != 0UL) && ((cr1 & USART_CR1_PEIE_MASK) != 0U) && ((sr & USART_SR_PE_MASK) != 0U)) {
        return true;
    }
    if (((it & USART_IT_TXE) != 0UL) && ((cr1 & USART_CR1_TXEIE_MASK) != 0U) && ((sr & USART_SR_TXE_MASK) != 0U)) {
        return true;
    }
    if (((it & USART_IT_TC) != 0UL) && ((cr1 & USART_CR1_TCIE_MASK) != 0U) && ((sr & USART_SR_TC_MASK) != 0U)) {
        return true;
    }
    if (((it & USART_IT_RXNE) != 0UL) && ((cr1 & USART_CR1_RXNEIE_MASK) != 0U) && ((sr & USART_SR_RXNE_MASK) != 0U)) {
        return true;
    }
    if (((it & USART_IT_IDLE) != 0UL) && ((cr1 & USART_CR1_IDLEIE_MASK) != 0U) && ((sr & USART_SR_IDLE_MASK) != 0U)) {
        return true;
    }
    if (((it & USART_IT_LBD) != 0UL) && ((usart->cr2 & USART_CR2_LBDIE_MASK) != 0U) && ((sr & USART_SR_LBD_MASK) != 0U)) {
        return true;
    }
    if (((it & USART_IT_CTS) != 0UL) && ((usart->cr3 & USART_CR3_CTSIE_MASK) != 0U) && ((sr & USART_SR_CTS_MASK) != 0U)) {
        return true;
    }
    if (((it & USART_IT_ERR) != 0UL) && ((usart->cr3 & USART_CR3_EIE_MASK) != 0U) &&
        ((sr & (USART_SR_FE_MASK | USART_SR_NE_MASK | USART_SR_ORE_MASK)) != 0U)) {
        return true;
    }
    return false;
}

void usart_it_flag_clear(usart_reg_t *usart, uint32_t it)
{
    uint16_t sr_mask = 0U;

    MH_ASSERT(USART_INSTANCE_VALID(usart));

    if ((it & USART_IT_TC) != 0UL) {
        sr_mask |= USART_FLAG_TC;
    }
    if ((it & USART_IT_RXNE) != 0UL) {
        sr_mask |= USART_FLAG_RXNE;
    }
    if ((it & USART_IT_LBD) != 0UL) {
        sr_mask |= USART_FLAG_LBD;
    }
    if ((it & USART_IT_CTS) != 0UL) {
        sr_mask |= USART_FLAG_CTS;
    }
    if (sr_mask != 0U) {
        usart_flag_clear(usart, sr_mask);
    }
    if ((it & (USART_IT_IDLE | USART_IT_PE | USART_IT_ERR)) != 0UL) {
        usart_flag_clear_idle(usart);
    }
}

#define USART_CR2_ADD_MASK     (0x000FU)
#define USART_CR2_LBDL_MASK    MH_BIT(5U)
#define USART_CR2_LBCL_MASK    MH_BIT(8U)
#define USART_CR2_CPHA_MASK    MH_BIT(9U)
#define USART_CR2_CPOL_MASK    MH_BIT(10U)
#define USART_CR2_CLKEN_MASK   MH_BIT(11U)
#define USART_CR2_LINEN_MASK   MH_BIT(14U)
#define USART_CR2_CLOCK_MASK   (USART_CR2_CLKEN_MASK | USART_CR2_CPOL_MASK | \
                                USART_CR2_CPHA_MASK  | USART_CR2_LBCL_MASK)
#define USART_CR3_IREN_MASK    MH_BIT(1U)
#define USART_CR3_IRLP_MASK    MH_BIT(2U)
#define USART_CR3_NACK_MASK    MH_BIT(4U)
#define USART_CR3_SCEN_MASK    MH_BIT(5U)
#define USART_GTPR_PSC_MASK    (0x00FFU)
#define USART_GTPR_GT_POS      (8U)
#define USART_GTPR_GT_MASK     (0xFF00U)

void usart_clock_cfg_default(usart_clock_cfg_t *cfg)
{
    if (cfg != NULL) {
        cfg->clock_enable   = false;
        cfg->cpol           = USART_CPOL_LOW;
        cfg->cpha           = USART_CPHA_1EDGE;
        cfg->last_bit_clock = false;
    }
}

void usart_clock_init(usart_reg_t *usart, const usart_clock_cfg_t *cfg)
{
    uint16_t val;

    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if ((usart == NULL) || (cfg == NULL)) {
        return;
    }

    val = (uint16_t)((cfg->clock_enable ? USART_CR2_CLKEN_MASK : 0U) |
                     ((uint16_t)cfg->cpol & USART_CR2_CPOL_MASK) |
                     ((uint16_t)cfg->cpha & USART_CR2_CPHA_MASK) |
                     (cfg->last_bit_clock ? USART_CR2_LBCL_MASK : 0U));
    MH_REG_MOD(usart->cr2, USART_CR2_CLOCK_MASK, val);
}

void usart_prescaler_set(usart_reg_t *usart, uint8_t prescaler)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_MOD(usart->gtpr, USART_GTPR_PSC_MASK, (uint16_t)prescaler);
    }
}

void usart_address_set(usart_reg_t *usart, uint8_t address)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_MOD(usart->cr2, USART_CR2_ADD_MASK, (uint16_t)(address & USART_CR2_ADD_MASK));
    }
}

void usart_wakeup_method_set(usart_reg_t *usart, usart_wakeup_t method)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_MOD(usart->cr1, USART_CR1_WAKE_MASK, (uint16_t)method & USART_CR1_WAKE_MASK);
    }
}

void usart_receiver_wakeup_enable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_SET(usart->cr1, USART_CR1_RWU_MASK);
    }
}

void usart_receiver_wakeup_disable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_CLR(usart->cr1, USART_CR1_RWU_MASK);
    }
}

void usart_lin_break_detect_len_set(usart_reg_t *usart, usart_lin_break_len_t len)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_MOD(usart->cr2, USART_CR2_LBDL_MASK, (uint16_t)len & USART_CR2_LBDL_MASK);
    }
}

void usart_lin_enable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_SET(usart->cr2, USART_CR2_LINEN_MASK);
    }
}

void usart_lin_disable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_CLR(usart->cr2, USART_CR2_LINEN_MASK);
    }
}

void usart_break_send(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_SET(usart->cr1, USART_CR1_SBK_MASK);
    }
}

void usart_smartcard_enable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_SET(usart->cr3, USART_CR3_SCEN_MASK);
    }
}

void usart_smartcard_disable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_CLR(usart->cr3, USART_CR3_SCEN_MASK);
    }
}

void usart_smartcard_nack_enable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_SET(usart->cr3, USART_CR3_NACK_MASK);
    }
}

void usart_smartcard_nack_disable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_CLR(usart->cr3, USART_CR3_NACK_MASK);
    }
}

void usart_guard_time_set(usart_reg_t *usart, uint8_t guard_time)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_MOD(usart->gtpr, USART_GTPR_GT_MASK,
                   (uint16_t)MH_FIELD_PREP(USART_GTPR_GT_MASK, USART_GTPR_GT_POS, guard_time));
    }
}

void usart_irda_mode_set(usart_reg_t *usart, usart_irda_mode_t mode)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_MOD(usart->cr3, USART_CR3_IRLP_MASK, (uint16_t)mode & USART_CR3_IRLP_MASK);
    }
}

void usart_irda_enable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_SET(usart->cr3, USART_CR3_IREN_MASK);
    }
}

void usart_irda_disable(usart_reg_t *usart)
{
    MH_ASSERT(USART_INSTANCE_VALID(usart));
    if (usart != NULL) {
        MH_REG_CLR(usart->cr3, USART_CR3_IREN_MASK);
    }
}
