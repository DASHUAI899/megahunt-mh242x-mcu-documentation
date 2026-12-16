/**
 * @file    mh242x_eth.c
 * @brief   Ethernet MAC and DMA driver implementation for MH242x series MCUs.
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

#include "mh242x_eth.h"
#include "mh242x_rcc.h"

#define ETH_MACMIIAR_CR_MASK   (0x0000001CUL)
#define ETH_MACMIIAR_CR_DIV42  (0x00000000UL)
#define ETH_MACMIIAR_CR_DIV62  (0x00000004UL)
#define ETH_MACMIIAR_CR_DIV16  (0x00000008UL)
#define ETH_MACMIIAR_CR_DIV26  (0x0000000CUL)
#define ETH_MACMIIAR_CR_DIV102 (0x00000010UL)
#define ETH_MACMIIAR_MW        MH_BIT(1U)
#define ETH_MACMIIAR_MB        MH_BIT(0U)
#define ETH_PHY_TIMEOUT        (0x0004FFFFUL)

__IO eth_dma_desc_t *g_eth_dma_tx_desc = NULL;
__IO eth_dma_desc_t *g_eth_dma_rx_desc = NULL;
eth_rx_frame_info_t  g_eth_rx_frame_info;

static void eth_reg_delay(volatile uint32_t count)
{
    while (count-- > 0UL) {
    }
}

void eth_deinit(void)
{
    rcc_ahb1_reset_enable(RCC_AHB1_ETHMAC);
    rcc_ahb1_reset_disable(RCC_AHB1_ETHMAC);
}

void eth_cfg_default(eth_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->auto_negotiation           = true;
    cfg->speed                      = ETH_SPEED_100M;
    cfg->duplex_mode                = ETH_MODE_FULLDUPLEX;
    cfg->checksum_offload           = false;
    cfg->watchdog                   = true;
    cfg->jabber                     = true;
    cfg->inter_frame_gap            = ETH_IFG_96BIT;
    cfg->carrier_sense              = true;
    cfg->receive_own                = true;
    cfg->loopback                   = false;
    cfg->retry_transmission         = false;
    cfg->auto_pad_crc_strip         = false;
    cfg->backoff_limit              = ETH_BACKOFF_LIMIT_10;
    cfg->deferral_check             = false;
    cfg->receive_all                = false;
    cfg->source_addr_filter         = ETH_SRC_ADDR_FILTER_DISABLE;
    cfg->pass_ctrl_frames           = ETH_PASS_CTRL_BLOCK_ALL;
    cfg->broadcast_frames           = true;
    cfg->dest_addr_filter           = ETH_DST_ADDR_FILTER_NORMAL;
    cfg->promiscuous_mode           = false;
    cfg->multicast_frames_filter    = ETH_MULTICAST_FILTER_PERFECT;
    cfg->unicast_frames_filter      = ETH_UNICAST_FILTER_PERFECT;
    cfg->hash_table_high            = 0UL;
    cfg->hash_table_low             = 0UL;
    cfg->pause_time                 = 0U;
    cfg->zero_quanta_pause          = false;
    cfg->pause_low_threshold        = ETH_PAUSE_LOW_MINUS4;
    cfg->unicast_pause_frame_detect = false;
    cfg->rx_flow_control            = false;
    cfg->tx_flow_control            = false;
    cfg->vlan_tag_comparison        = ETH_VLAN_TAG_CMP_16BIT;
    cfg->vlan_tag_id                = 0U;
    cfg->drop_tcpip_checksum_err    = true;
    cfg->rx_store_forward           = true;
    cfg->flush_rx_frame             = true;
    cfg->tx_store_forward           = true;
    cfg->tx_threshold_ctrl          = ETH_TX_THRESH_64B;
    cfg->forward_error_frames       = false;
    cfg->forward_undersized_frames  = false;
    cfg->rx_threshold_ctrl          = ETH_RX_THRESH_64B;
    cfg->second_frame_operate       = true;
    cfg->address_aligned_beats      = true;
    cfg->fixed_burst                = true;
    cfg->rx_dma_burst_len           = ETH_DMABMR_RDP_32BEAT;
    cfg->tx_dma_burst_len           = ETH_DMABMR_PBL_32BEAT;
    cfg->desc_skip_len              = 0U;
    cfg->dma_arbitration            = ETH_DMABMR_RTPR_2_1;
}

uint16_t eth_phy_read(uint16_t phy_addr, uint16_t phy_reg)
{
    uint32_t tmpreg;
    uint32_t timeout = 0UL;

    tmpreg = ETH->macmiiar & ETH_MACMIIAR_CR_MASK;
    tmpreg |= (((uint32_t)phy_addr << 11U) & 0x0000F800UL);
    tmpreg |= (((uint32_t)phy_reg << 6U) & 0x000007C0UL);
    tmpreg &= ~ETH_MACMIIAR_MW;
    tmpreg |= ETH_MACMIIAR_MB;

    ETH->macmiiar = tmpreg;
    while (((ETH->macmiiar & ETH_MACMIIAR_MB) != 0UL) && (timeout < ETH_PHY_TIMEOUT)) {
        timeout++;
    }
    if (timeout >= ETH_PHY_TIMEOUT) {
        return 0U;
    }
    return (uint16_t)(ETH->macmiidr & 0xFFFFUL);
}

uint32_t eth_phy_write(uint16_t phy_addr, uint16_t phy_reg, uint16_t val)
{
    uint32_t tmpreg;
    uint32_t timeout = 0UL;

    tmpreg = ETH->macmiiar & ETH_MACMIIAR_CR_MASK;
    tmpreg |= (((uint32_t)phy_addr << 11U) & 0x0000F800UL);
    tmpreg |= (((uint32_t)phy_reg << 6U) & 0x000007C0UL);
    tmpreg |= ETH_MACMIIAR_MW | ETH_MACMIIAR_MB;

    ETH->macmiidr = (uint32_t)val;
    ETH->macmiiar = tmpreg;
    while (((ETH->macmiiar & ETH_MACMIIAR_MB) != 0UL) && (timeout < ETH_PHY_TIMEOUT)) {
        timeout++;
    }
    return (timeout < ETH_PHY_TIMEOUT) ? ETH_SUCCESS : ETH_ERROR;
}

uint32_t eth_init(eth_cfg_t *cfg, uint16_t phy_addr)
{
    rcc_clocks_t clocks;
    uint32_t     hclk;
    uint32_t     cr_div;
    uint32_t     tmpreg;
    uint32_t     timeout = 0UL;

    if (cfg == NULL) {
        return ETH_ERROR;
    }

    rcc_clocks_get(&clocks);
    hclk = clocks.hclk;
    if (hclk < 35000000UL) {
        cr_div = ETH_MACMIIAR_CR_DIV16;
    } else if (hclk < 60000000UL) {
        cr_div = ETH_MACMIIAR_CR_DIV26;
    } else if (hclk < 100000000UL) {
        cr_div = ETH_MACMIIAR_CR_DIV42;
    } else if (hclk < 150000000UL) {
        cr_div = ETH_MACMIIAR_CR_DIV62;
    } else {
        cr_div = ETH_MACMIIAR_CR_DIV102;
    }
    MH_REG_MOD(ETH->macmiiar, ETH_MACMIIAR_CR_MASK, cr_div);

    if (eth_phy_write(phy_addr, PHY_BCR, PHY_RESET) == ETH_ERROR) {
        return ETH_ERROR;
    }
    eth_reg_delay(PHY_RESET_DELAY);

    if (cfg->auto_negotiation) {
        while (((eth_phy_read(phy_addr, PHY_BSR) & PHY_LINKED_STATUS) == 0U) && (timeout < PHY_READ_TO)) {
            timeout++;
        }
        if (timeout >= PHY_READ_TO) {
            return ETH_ERROR;
        }
        if (eth_phy_write(phy_addr, PHY_BCR, PHY_AUTONEGOTIATION) == ETH_ERROR) {
            return ETH_ERROR;
        }
        timeout = 0UL;
        while (((eth_phy_read(phy_addr, PHY_BSR) & PHY_AUTONEGO_COMPLETE) == 0U) && (timeout < PHY_READ_TO)) {
            timeout++;
        }
        if (timeout >= PHY_READ_TO) {
            return ETH_ERROR;
        }
        tmpreg = eth_phy_read(phy_addr, PHY_SR);
        cfg->duplex_mode = ((tmpreg & PHY_DUPLEX_STATUS) != 0UL) ? ETH_MODE_FULLDUPLEX : ETH_MODE_HALFDUPLEX;
        cfg->speed       = ((tmpreg & PHY_SPEED_STATUS) != 0UL) ? ETH_SPEED_100M : ETH_SPEED_10M;
    } else {
        uint16_t bcr = (uint16_t)(((cfg->duplex_mode >> 3U) & 0x0100U) | ((cfg->speed >> 1U) & 0x2000U));
        if (eth_phy_write(phy_addr, PHY_BCR, bcr) == ETH_ERROR) {
            return ETH_ERROR;
        }
        eth_reg_delay(PHY_CONFIG_DELAY);
    }

    /* Configure MACCR */
    tmpreg = (uint32_t)cfg->inter_frame_gap | (uint32_t)cfg->backoff_limit |
             cfg->speed | cfg->duplex_mode;
    if (!cfg->watchdog) {
        tmpreg |= ETH_MACCR_WD;
    }
    if (!cfg->jabber) {
        tmpreg |= ETH_MACCR_JD;
    }
    if (!cfg->carrier_sense) {
        tmpreg |= ETH_MACCR_CSD;
    }
    if (!cfg->receive_own) {
        tmpreg |= ETH_MACCR_ROD;
    }
    if (cfg->loopback) {
        tmpreg |= ETH_MACCR_LM;
    }
    if (cfg->checksum_offload) {
        tmpreg |= ETH_MACCR_IPCO;
    }
    if (!cfg->retry_transmission) {
        tmpreg |= ETH_MACCR_RD;
    }
    if (cfg->auto_pad_crc_strip) {
        tmpreg |= ETH_MACCR_APCS;
    }
    if (cfg->deferral_check) {
        tmpreg |= ETH_MACCR_DC;
    }
    ETH->maccr = tmpreg;
    (void)ETH->maccr;
    eth_reg_delay(ETH_REG_WRITE_DELAY);

    /* Configure MACFFR */
    tmpreg = (uint32_t)cfg->source_addr_filter | (uint32_t)cfg->pass_ctrl_frames |
             (uint32_t)cfg->dest_addr_filter | (uint32_t)cfg->multicast_frames_filter |
             (uint32_t)cfg->unicast_frames_filter;
    if (cfg->receive_all) {
        tmpreg |= ETH_MACFFR_RA;
    }
    if (!cfg->broadcast_frames) {
        tmpreg |= ETH_MACFFR_BFD;
    }
    if (cfg->promiscuous_mode) {
        tmpreg |= ETH_MACFFR_PM;
    }
    ETH->macffr = tmpreg;
    (void)ETH->macffr;
    eth_reg_delay(ETH_REG_WRITE_DELAY);

    /* Configure MACHTHR / MACHTLR */
    ETH->machthr = cfg->hash_table_high;
    ETH->machtlr = cfg->hash_table_low;

    /* Configure MACFCR */
    tmpreg = ((uint32_t)cfg->pause_time << 16U) | (uint32_t)cfg->pause_low_threshold;
    if (!cfg->zero_quanta_pause) {
        tmpreg |= ETH_MACFCR_ZQPD;
    }
    if (cfg->unicast_pause_frame_detect) {
        tmpreg |= ETH_MACFCR_UPFD;
    }
    if (cfg->rx_flow_control) {
        tmpreg |= ETH_MACFCR_RFCE;
    }
    if (cfg->tx_flow_control) {
        tmpreg |= ETH_MACFCR_TFCE;
    }
    ETH->macfcr = tmpreg;
    (void)ETH->macfcr;
    eth_reg_delay(ETH_REG_WRITE_DELAY);

    /* Configure MACVLANTR */
    ETH->macvlantr = (uint32_t)cfg->vlan_tag_comparison | (uint32_t)cfg->vlan_tag_id;
    (void)ETH->macvlantr;
    eth_reg_delay(ETH_REG_WRITE_DELAY);

    /* Configure DMAOMR */
    tmpreg = (uint32_t)cfg->tx_threshold_ctrl | (uint32_t)cfg->rx_threshold_ctrl;
    if (!cfg->drop_tcpip_checksum_err) {
        tmpreg |= ETH_DMAOMR_DTCEFD;
    }
    if (cfg->rx_store_forward) {
        tmpreg |= ETH_DMAOMR_RSF;
    }
    if (!cfg->flush_rx_frame) {
        tmpreg |= ETH_DMAOMR_DFRF;
    }
    if (cfg->tx_store_forward) {
        tmpreg |= ETH_DMAOMR_TSF;
    }
    if (cfg->forward_error_frames) {
        tmpreg |= ETH_DMAOMR_FEF;
    }
    if (cfg->forward_undersized_frames) {
        tmpreg |= ETH_DMAOMR_FUGF;
    }
    if (cfg->second_frame_operate) {
        tmpreg |= ETH_DMAOMR_OSF;
    }
    ETH->dmaomr = tmpreg;
    (void)ETH->dmaomr;
    eth_reg_delay(ETH_REG_WRITE_DELAY);

    /* Configure DMABMR */
    tmpreg = ETH_DMABMR_USP | cfg->rx_dma_burst_len | cfg->tx_dma_burst_len |
             cfg->dma_arbitration | (((uint32_t)cfg->desc_skip_len & 0x1FUL) << 2U);
    if (cfg->address_aligned_beats) {
        tmpreg |= ETH_DMABMR_AAB;
    }
    if (cfg->fixed_burst) {
        tmpreg |= ETH_DMABMR_FB;
    }
#ifdef USE_ENHANCED_DMA_DESCRIPTORS
    tmpreg |= ETH_DMABMR_EDE;
#endif
    ETH->dmabmr = tmpreg;
    (void)ETH->dmabmr;
    eth_reg_delay(ETH_REG_WRITE_DELAY);

    return ETH_SUCCESS;
}

void eth_software_reset(void)
{
    MH_REG_SET(ETH->dmabmr, ETH_DMABMR_SR);
}

bool eth_software_reset_is_active(void)
{
    return (ETH->dmabmr & ETH_DMABMR_SR) != 0UL;
}

void eth_start(void)
{
    MH_REG_SET(ETH->maccr, ETH_MACCR_TE);
    eth_reg_delay(ETH_REG_WRITE_DELAY);
    MH_REG_SET(ETH->maccr, ETH_MACCR_RE);
    eth_reg_delay(ETH_REG_WRITE_DELAY);

    MH_REG_SET(ETH->dmaomr, ETH_DMAOMR_FTF);
    eth_reg_delay(ETH_REG_WRITE_DELAY);
    MH_REG_SET(ETH->dmaomr, ETH_DMAOMR_ST);
    MH_REG_SET(ETH->dmaomr, ETH_DMAOMR_SR);
}

void eth_stop(void)
{
    MH_REG_CLR(ETH->dmaomr, ETH_DMAOMR_ST);
    MH_REG_CLR(ETH->dmaomr, ETH_DMAOMR_SR);
    MH_REG_CLR(ETH->maccr, ETH_MACCR_RE);
    eth_reg_delay(ETH_REG_WRITE_DELAY);
    MH_REG_SET(ETH->dmaomr, ETH_DMAOMR_FTF);
    eth_reg_delay(ETH_REG_WRITE_DELAY);
    MH_REG_CLR(ETH->maccr, ETH_MACCR_TE);
    eth_reg_delay(ETH_REG_WRITE_DELAY);
}

void eth_mac_addr_set(uint32_t mac_addr_reg, const uint8_t *addr)
{
    uint32_t hi;
    uint32_t lo;

    if (addr == NULL) {
        return;
    }
    hi = ((uint32_t)addr[5] << 8U) | (uint32_t)addr[4];
    lo = ((uint32_t)addr[3] << 24U) | ((uint32_t)addr[2] << 16U) |
         ((uint32_t)addr[1] << 8U) | (uint32_t)addr[0];

    *(__IO uint32_t *)(ETH_BASE + 0x40UL + mac_addr_reg) = hi;
    *(__IO uint32_t *)(ETH_BASE + 0x44UL + mac_addr_reg) = lo;
}

void eth_dma_tx_desc_chain_init(eth_dma_desc_t *tx_descs, uint8_t *tx_buf, uint32_t tx_count)
{
    uint32_t i;

    g_eth_dma_tx_desc = tx_descs;
    for (i = 0UL; i < tx_count; i++) {
        tx_descs[i].status           = ETH_DMATXDESC_TCH;
        tx_descs[i].buf1_addr        = (uint32_t)(&tx_buf[i * ETH_TX_BUF_SIZE]);
        tx_descs[i].control_buf_size = 0UL;
        if (i < (tx_count - 1UL)) {
            tx_descs[i].buf2_next_desc_addr = (uint32_t)(&tx_descs[i + 1UL]);
        } else {
            tx_descs[i].buf2_next_desc_addr = (uint32_t)tx_descs;
        }
    }
    ETH->dmatdlar = (uint32_t)tx_descs;
}

void eth_dma_rx_desc_chain_init(eth_dma_desc_t *rx_descs, uint8_t *rx_buf, uint32_t rx_count)
{
    uint32_t i;

    g_eth_dma_rx_desc             = rx_descs;
    g_eth_rx_frame_info.fs_rx_desc = NULL;
    g_eth_rx_frame_info.ls_rx_desc = NULL;
    g_eth_rx_frame_info.seg_count  = 0UL;

    for (i = 0UL; i < rx_count; i++) {
        rx_descs[i].status           = ETH_DMARXDESC_OWN;
        rx_descs[i].control_buf_size = ETH_DMARXDESC_RCH | (uint32_t)ETH_RX_BUF_SIZE;
        rx_descs[i].buf1_addr        = (uint32_t)(&rx_buf[i * ETH_RX_BUF_SIZE]);
        if (i < (rx_count - 1UL)) {
            rx_descs[i].buf2_next_desc_addr = (uint32_t)(&rx_descs[i + 1UL]);
        } else {
            rx_descs[i].buf2_next_desc_addr = (uint32_t)rx_descs;
        }
    }
    ETH->dmardlar = (uint32_t)rx_descs;
}

void eth_dma_rx_desc_it_enable(eth_dma_desc_t *rx_desc)
{
    if (rx_desc != NULL) {
        rx_desc->control_buf_size &= ~ETH_DMARXDESC_DIC;
    }
}

void eth_dma_rx_desc_it_disable(eth_dma_desc_t *rx_desc)
{
    if (rx_desc != NULL) {
        rx_desc->control_buf_size |= ETH_DMARXDESC_DIC;
    }
}

void eth_dma_tx_desc_checksum_set(eth_dma_desc_t *tx_desc, uint32_t checksum)
{
    if (tx_desc != NULL) {
        tx_desc->status |= checksum;
    }
}

uint32_t eth_frame_received_check(void)
{
    if (((g_eth_dma_rx_desc->status & ETH_DMARXDESC_OWN) == 0UL) &&
        ((g_eth_dma_rx_desc->status & ETH_DMARXDESC_LS) != 0UL)) {
        g_eth_rx_frame_info.seg_count++;
        if (g_eth_rx_frame_info.seg_count == 1UL) {
            g_eth_rx_frame_info.fs_rx_desc = g_eth_dma_rx_desc;
        }
        g_eth_rx_frame_info.ls_rx_desc = g_eth_dma_rx_desc;
        return 1UL;
    }
    if (((g_eth_dma_rx_desc->status & ETH_DMARXDESC_OWN) == 0UL) &&
        ((g_eth_dma_rx_desc->status & ETH_DMARXDESC_FS) != 0UL) &&
        ((g_eth_dma_rx_desc->status & ETH_DMARXDESC_LS) == 0UL)) {
        g_eth_rx_frame_info.fs_rx_desc = g_eth_dma_rx_desc;
        g_eth_rx_frame_info.ls_rx_desc = NULL;
        g_eth_rx_frame_info.seg_count  = 1UL;
        g_eth_dma_rx_desc              = (eth_dma_desc_t *)g_eth_dma_rx_desc->buf2_next_desc_addr;
    } else if (((g_eth_dma_rx_desc->status & ETH_DMARXDESC_OWN) == 0UL) &&
               ((g_eth_dma_rx_desc->status & ETH_DMARXDESC_FS) == 0UL) &&
               ((g_eth_dma_rx_desc->status & ETH_DMARXDESC_LS) == 0UL)) {
        g_eth_rx_frame_info.seg_count++;
        g_eth_dma_rx_desc = (eth_dma_desc_t *)g_eth_dma_rx_desc->buf2_next_desc_addr;
    }
    return 0UL;
}

eth_frame_t eth_rx_frame_get(void)
{
    eth_frame_t frame = {0UL, 0UL, NULL};

    frame.length     = ((g_eth_dma_rx_desc->status & ETH_DMARXDESC_FL) >> 16U) - 4UL;
    frame.buffer     = g_eth_rx_frame_info.fs_rx_desc->buf1_addr;
    frame.descriptor = (eth_dma_desc_t *)g_eth_rx_frame_info.fs_rx_desc;
    g_eth_dma_rx_desc = (eth_dma_desc_t *)g_eth_dma_rx_desc->buf2_next_desc_addr;
    return frame;
}

eth_frame_t eth_rx_frame_it_get(void)
{
    eth_frame_t frame = {0UL, 0UL, NULL};
    uint32_t    scan  = 0UL;

    while (((g_eth_dma_rx_desc->status & ETH_DMARXDESC_OWN) == 0UL) && (scan < ETH_RXBUFNB)) {
        scan++;
        if (((g_eth_dma_rx_desc->status & ETH_DMARXDESC_FS) != 0UL) &&
            ((g_eth_dma_rx_desc->status & ETH_DMARXDESC_LS) == 0UL)) {
            g_eth_rx_frame_info.fs_rx_desc = g_eth_dma_rx_desc;
            g_eth_rx_frame_info.seg_count  = 1UL;
            g_eth_dma_rx_desc              = (eth_dma_desc_t *)g_eth_dma_rx_desc->buf2_next_desc_addr;
        } else if (((g_eth_dma_rx_desc->status & ETH_DMARXDESC_LS) == 0UL) &&
                   ((g_eth_dma_rx_desc->status & ETH_DMARXDESC_FS) == 0UL)) {
            g_eth_rx_frame_info.seg_count++;
            g_eth_dma_rx_desc = (eth_dma_desc_t *)g_eth_dma_rx_desc->buf2_next_desc_addr;
        } else {
            if (g_eth_rx_frame_info.seg_count == 0UL) {
                g_eth_rx_frame_info.fs_rx_desc = g_eth_dma_rx_desc;
            }
            g_eth_rx_frame_info.seg_count++;
            g_eth_rx_frame_info.ls_rx_desc = g_eth_dma_rx_desc;
            frame.length                   = ((g_eth_dma_rx_desc->status & ETH_DMARXDESC_FL) >> 16U) - 4UL;
            frame.buffer                   = g_eth_rx_frame_info.fs_rx_desc->buf1_addr;
            frame.descriptor               = (eth_dma_desc_t *)g_eth_rx_frame_info.fs_rx_desc;
            g_eth_dma_rx_desc              = (eth_dma_desc_t *)g_eth_dma_rx_desc->buf2_next_desc_addr;
            return frame;
        }
    }
    return frame;
}

uint32_t eth_tx_desc_prepare(uint16_t frame_len)
{
    uint32_t             buf_count = 0UL;
    uint32_t             size      = 0UL;
    uint32_t             i;
    __IO eth_dma_desc_t *tx_desc;

    if ((g_eth_dma_tx_desc->status & ETH_DMATXDESC_OWN) != 0UL) {
        return ETH_ERROR;
    }

    tx_desc = g_eth_dma_tx_desc;
    if (frame_len > ETH_TX_BUF_SIZE) {
        buf_count = frame_len / ETH_TX_BUF_SIZE;
        if ((frame_len % ETH_TX_BUF_SIZE) != 0U) {
            buf_count++;
        }
    } else {
        buf_count = 1UL;
    }

    if (buf_count == 1UL) {
        tx_desc->status |= ETH_DMATXDESC_FS | ETH_DMATXDESC_LS;
        tx_desc->control_buf_size = (uint32_t)frame_len & ETH_DMATXDESC_TBS1;
        tx_desc->status |= ETH_DMATXDESC_OWN;
        tx_desc = (eth_dma_desc_t *)tx_desc->buf2_next_desc_addr;
    } else {
        for (i = 0UL; i < buf_count; i++) {
            tx_desc->status &= ~(ETH_DMATXDESC_FS | ETH_DMATXDESC_LS);
            if (i == 0UL) {
                tx_desc->status |= ETH_DMATXDESC_FS;
            }
            tx_desc->control_buf_size = ETH_TX_BUF_SIZE & ETH_DMATXDESC_TBS1;
            if (i == (buf_count - 1UL)) {
                tx_desc->status |= ETH_DMATXDESC_LS;
                size                      = (uint32_t)frame_len - (buf_count - 1UL) * ETH_TX_BUF_SIZE;
                tx_desc->control_buf_size = size & ETH_DMATXDESC_TBS1;
            }
            tx_desc->status |= ETH_DMATXDESC_OWN;
            tx_desc = (eth_dma_desc_t *)tx_desc->buf2_next_desc_addr;
        }
    }

    g_eth_dma_tx_desc = tx_desc;
    if ((ETH->dmasr & ETH_DMASR_TUS) != 0UL) {
        ETH->dmasr   = ETH_DMASR_TUS;
        ETH->dmatpdr = 0UL;
    }
    return ETH_SUCCESS;
}

void eth_dma_it_enable(uint32_t it)
{
    MH_REG_SET(ETH->dmaier, it);
}

void eth_dma_it_disable(uint32_t it)
{
    MH_REG_CLR(ETH->dmaier, it);
}

bool eth_dma_flag_get(uint32_t flag)
{
    return (ETH->dmasr & flag) != 0UL;
}

void eth_dma_it_flag_clear(uint32_t it)
{
    ETH->dmasr = it;
}

#define PHY_LOOPBACK_MASK         (0x4000U)
#define ETH_MACFCR_FCB_BPA_MASK   MH_BIT(0U)
#define ETH_MACA_HR_AE_MASK       MH_BIT(31U)
#define ETH_MACA_HR_SA_MASK       MH_BIT(30U)
#define ETH_MACA_HR_MBC_MASK      (0x3F000000UL)
#define ETH_DMASR_TS_MASK         (0x00700000UL)
#define ETH_DMASR_RS_MASK         (0x000E0000UL)
#define ETH_DMAMFBOCR_MFA_POS     (17U)
#define ETH_DMAMFBOCR_MFA_MASK    (0x0FFE0000UL)
#define ETH_DMAMFBOCR_MFC_MASK    (0x0000FFFFUL)
#define ETH_MACPMTCSR_PD_MASK     MH_BIT(0U)
#define ETH_MACPMTCSR_MPE_MASK    MH_BIT(1U)
#define ETH_MACPMTCSR_WFE_MASK    MH_BIT(2U)
#define ETH_MACPMTCSR_GU_MASK     MH_BIT(9U)
#define ETH_MACPMTCSR_WFFRPR_MASK MH_BIT(31U)
#define ETH_MMCCR_CR_MASK         MH_BIT(0U)
#define ETH_MMCCR_CSR_MASK        MH_BIT(1U)
#define ETH_MMCCR_ROR_MASK        MH_BIT(2U)
#define ETH_MMCCR_MCF_MASK        MH_BIT(3U)
#define ETH_MMCCR_MCP_MASK        MH_BIT(4U)
#define ETH_MMCCR_MCFHP_MASK      MH_BIT(5U)
#define ETH_MMC_IT_RX_MARKER      (0x10000000UL)

static void eth_reg_write_sync(__IO uint32_t *reg)
{
    volatile uint32_t tmp = *reg;
    _eth_delay_(0x00000001UL);
    *reg = tmp;
}

static __IO uint32_t *eth_mac_addr_hr_get(eth_mac_addr_t mac_addr_reg)
{
    return (__IO uint32_t *)((uintptr_t)&ETH->maca0hr + (uintptr_t)mac_addr_reg);
}

static __IO uint32_t *eth_mac_addr_lr_get(eth_mac_addr_t mac_addr_reg)
{
    return (__IO uint32_t *)((uintptr_t)&ETH->maca0lr + (uintptr_t)mac_addr_reg);
}

uint32_t eth_rx_pkt_size_get(const eth_dma_desc_t *rx_desc)
{
    if (rx_desc == NULL) {
        return 0UL;
    }
    if (((rx_desc->status & ETH_DMARXDESC_OWN) == 0UL) &&
        ((rx_desc->status & ETH_DMARXDESC_ES) == 0UL) &&
        ((rx_desc->status & ETH_DMARXDESC_LS) != 0UL) &&
        ((rx_desc->status & ETH_DMARXDESC_FS) != 0UL)) {
        return (rx_desc->status & ETH_DMARXDESC_FL) >> 16U;
    }
    return 0UL;
}

void eth_enhanced_desc_enable(void)
{
    MH_REG_SET(ETH->dmabmr, ETH_DMABMR_EDE);
}

void eth_enhanced_desc_disable(void)
{
    MH_REG_CLR(ETH->dmabmr, ETH_DMABMR_EDE);
}

uint32_t eth_phy_loopback_enable(uint16_t phy_addr)
{
    uint16_t val = eth_phy_read(phy_addr, PHY_BCR);
    val |= PHY_LOOPBACK_MASK;
    return (eth_phy_write(phy_addr, PHY_BCR, val) != 0UL) ? ETH_SUCCESS : ETH_ERROR;
}

uint32_t eth_phy_loopback_disable(uint16_t phy_addr)
{
    uint16_t val = eth_phy_read(phy_addr, PHY_BCR);
    val &= (uint16_t)(~PHY_LOOPBACK_MASK);
    return (eth_phy_write(phy_addr, PHY_BCR, val) != 0UL) ? ETH_SUCCESS : ETH_ERROR;
}

void eth_mac_tx_enable(void)
{
    MH_REG_SET(ETH->maccr, ETH_MACCR_TE);
    eth_reg_write_sync(&ETH->maccr);
}

void eth_mac_tx_disable(void)
{
    MH_REG_CLR(ETH->maccr, ETH_MACCR_TE);
    eth_reg_write_sync(&ETH->maccr);
}

void eth_mac_rx_enable(void)
{
    MH_REG_SET(ETH->maccr, ETH_MACCR_RE);
    eth_reg_write_sync(&ETH->maccr);
}

void eth_mac_rx_disable(void)
{
    MH_REG_CLR(ETH->maccr, ETH_MACCR_RE);
    eth_reg_write_sync(&ETH->maccr);
}

bool eth_flow_control_busy_get(void)
{
    return (ETH->macfcr & ETH_MACFCR_FCB_BPA_MASK) != 0UL;
}

void eth_pause_frame_initiate(void)
{
    MH_REG_SET(ETH->macfcr, ETH_MACFCR_FCB_BPA_MASK);
    eth_reg_write_sync(&ETH->macfcr);
}

void eth_back_pressure_enable(void)
{
    MH_REG_SET(ETH->macfcr, ETH_MACFCR_FCB_BPA_MASK);
    eth_reg_write_sync(&ETH->macfcr);
}

void eth_back_pressure_disable(void)
{
    MH_REG_CLR(ETH->macfcr, ETH_MACFCR_FCB_BPA_MASK);
    eth_reg_write_sync(&ETH->macfcr);
}

bool eth_mac_flag_get(eth_mac_flag_mask_t flag)
{
    return (ETH->macsr & flag) != 0UL;
}

bool eth_mac_it_flag_get(eth_mac_it_mask_t it)
{
    return (ETH->macsr & it) != 0UL;
}

void eth_mac_it_enable(eth_mac_it_mask_t it)
{
    /* MACIMR bits are active-high masks: 0 enables the interrupt */
    MH_REG_CLR(ETH->macimr, it);
}

void eth_mac_it_disable(eth_mac_it_mask_t it)
{
    MH_REG_SET(ETH->macimr, it);
}

void eth_mac_addr_get(eth_mac_addr_t mac_addr_reg, uint8_t *addr)
{
    uint32_t hi;
    uint32_t lo;

    if (addr == NULL) {
        return;
    }
    hi = *eth_mac_addr_hr_get(mac_addr_reg);
    lo = *eth_mac_addr_lr_get(mac_addr_reg);
    addr[5] = (uint8_t)((hi >> 8U) & 0xFFUL);
    addr[4] = (uint8_t)(hi & 0xFFUL);
    addr[3] = (uint8_t)((lo >> 24U) & 0xFFUL);
    addr[2] = (uint8_t)((lo >> 16U) & 0xFFUL);
    addr[1] = (uint8_t)((lo >> 8U) & 0xFFUL);
    addr[0] = (uint8_t)(lo & 0xFFUL);
}

void eth_mac_addr_filter_enable(eth_mac_addr_t mac_addr_reg)
{
    __IO uint32_t *hr = eth_mac_addr_hr_get(mac_addr_reg);
    MH_REG_SET(*hr, ETH_MACA_HR_AE_MASK);
    eth_reg_write_sync(hr);
}

void eth_mac_addr_filter_disable(eth_mac_addr_t mac_addr_reg)
{
    __IO uint32_t *hr = eth_mac_addr_hr_get(mac_addr_reg);
    MH_REG_CLR(*hr, ETH_MACA_HR_AE_MASK);
    eth_reg_write_sync(hr);
}

void eth_mac_addr_filter_config(eth_mac_addr_t mac_addr_reg, eth_mac_addr_filter_t filter)
{
    __IO uint32_t *hr = eth_mac_addr_hr_get(mac_addr_reg);
    MH_REG_MOD(*hr, ETH_MACA_HR_SA_MASK,
               (filter == ETH_MAC_ADDR_FILTER_SA) ? ETH_MACA_HR_SA_MASK : 0UL);
    eth_reg_write_sync(hr);
}

void eth_mac_addr_mask_bytes_set(eth_mac_addr_t mac_addr_reg, eth_mac_addr_byte_mask_t mask)
{
    __IO uint32_t *hr = eth_mac_addr_hr_get(mac_addr_reg);
    MH_REG_MOD(*hr, ETH_MACA_HR_MBC_MASK, mask & ETH_MACA_HR_MBC_MASK);
    eth_reg_write_sync(hr);
}

bool eth_dma_tx_desc_flag_get(const eth_dma_desc_t *tx_desc, uint32_t flag)
{
    return (tx_desc != NULL) && ((tx_desc->status & flag) != 0UL);
}

uint32_t eth_dma_tx_desc_collision_count_get(const eth_dma_desc_t *tx_desc)
{
    return (tx_desc != NULL) ? MH_FIELD_GET(ETH_DMATXDESC_CC_MASK, ETH_DMATXDESC_CC_POS, tx_desc->status) : 0UL;
}

void eth_dma_tx_desc_own_set(eth_dma_desc_t *tx_desc)
{
    if (tx_desc != NULL) {
        tx_desc->status |= ETH_DMATXDESC_OWN;
    }
}

void eth_dma_tx_desc_it_enable(eth_dma_desc_t *tx_desc)
{
    if (tx_desc != NULL) {
        tx_desc->status |= ETH_DMATXDESC_IC;
    }
}

void eth_dma_tx_desc_it_disable(eth_dma_desc_t *tx_desc)
{
    if (tx_desc != NULL) {
        tx_desc->status &= ~ETH_DMATXDESC_IC;
    }
}

void eth_dma_tx_desc_segment_set(eth_dma_desc_t *tx_desc, uint32_t segment)
{
    if (tx_desc != NULL) {
        tx_desc->status |= (segment & (ETH_DMATXDESC_FS | ETH_DMATXDESC_LS));
    }
}

void eth_dma_tx_desc_crc_enable(eth_dma_desc_t *tx_desc)
{
    if (tx_desc != NULL) {
        tx_desc->status &= ~ETH_DMATXDESC_DC;
    }
}

void eth_dma_tx_desc_crc_disable(eth_dma_desc_t *tx_desc)
{
    if (tx_desc != NULL) {
        tx_desc->status |= ETH_DMATXDESC_DC;
    }
}

void eth_dma_tx_desc_chained_enable(eth_dma_desc_t *tx_desc)
{
    if (tx_desc != NULL) {
        tx_desc->status |= ETH_DMATXDESC_TCH;
    }
}

void eth_dma_tx_desc_chained_disable(eth_dma_desc_t *tx_desc)
{
    if (tx_desc != NULL) {
        tx_desc->status &= ~ETH_DMATXDESC_TCH;
    }
}

void eth_dma_tx_desc_short_pad_enable(eth_dma_desc_t *tx_desc)
{
    if (tx_desc != NULL) {
        tx_desc->status &= ~ETH_DMATXDESC_DP;
    }
}

void eth_dma_tx_desc_short_pad_disable(eth_dma_desc_t *tx_desc)
{
    if (tx_desc != NULL) {
        tx_desc->status |= ETH_DMATXDESC_DP;
    }
}

void eth_dma_tx_desc_buf_size_set(eth_dma_desc_t *tx_desc, uint32_t buf1_size, uint32_t buf2_size)
{
    if (tx_desc != NULL) {
        tx_desc->control_buf_size = (buf1_size & ETH_DMATXDESC_TBS1) |
                                    MH_FIELD_PREP(ETH_DMATXDESC_TBS2, ETH_DMATXDESC_TBS2_POS, buf2_size);
    }
}

bool eth_dma_rx_desc_flag_get(const eth_dma_desc_t *rx_desc, uint32_t flag)
{
    return (rx_desc != NULL) && ((rx_desc->status & flag) != 0UL);
}

#ifdef USE_ENHANCED_DMA_DESCRIPTORS
bool eth_dma_rx_desc_ptp_ext_flag_get(const eth_dma_desc_t *rx_desc, uint32_t flag)
{
    return (rx_desc != NULL) && ((rx_desc->ext_status & flag) != 0UL);
}
#endif

void eth_dma_rx_desc_own_set(eth_dma_desc_t *rx_desc)
{
    if (rx_desc != NULL) {
        rx_desc->status |= ETH_DMARXDESC_OWN;
    }
}

uint32_t eth_dma_rx_desc_frame_len_get(const eth_dma_desc_t *rx_desc)
{
    return (rx_desc != NULL) ? ((rx_desc->status & ETH_DMARXDESC_FL) >> 16U) : 0UL;
}

void eth_dma_rx_desc_chained_enable(eth_dma_desc_t *rx_desc)
{
    if (rx_desc != NULL) {
        rx_desc->control_buf_size |= ETH_DMARXDESC_RCH;
    }
}

void eth_dma_rx_desc_chained_disable(eth_dma_desc_t *rx_desc)
{
    if (rx_desc != NULL) {
        rx_desc->control_buf_size &= ~ETH_DMARXDESC_RCH;
    }
}

uint32_t eth_dma_rx_desc_buf_size_get(const eth_dma_desc_t *rx_desc, eth_dma_rx_buf_t buf)
{
    if (rx_desc == NULL) {
        return 0UL;
    }
    if (buf == ETH_DMA_RX_BUF2) {
        return MH_FIELD_GET(ETH_DMARXDESC_RBS2, ETH_DMARXDESC_RBS2_POS, rx_desc->control_buf_size);
    }
    return rx_desc->control_buf_size & ETH_DMARXDESC_RBS1;
}

void eth_dma_flag_clear(eth_dma_flag_mask_t flag)
{
    ETH->dmasr = flag;
}

bool eth_dma_it_flag_get(eth_dma_it_mask_t it)
{
    return (ETH->dmasr & it) != 0UL;
}

uint32_t eth_dma_tx_state_get(void)
{
    return ETH->dmasr & ETH_DMASR_TS_MASK;
}

uint32_t eth_dma_rx_state_get(void)
{
    return ETH->dmasr & ETH_DMASR_RS_MASK;
}

void eth_dma_tx_fifo_flush(void)
{
    MH_REG_SET(ETH->dmaomr, ETH_DMAOMR_FTF);
    eth_reg_write_sync(&ETH->dmaomr);
}

bool eth_dma_tx_fifo_flush_is_active(void)
{
    return (ETH->dmaomr & ETH_DMAOMR_FTF) != 0UL;
}

void eth_dma_tx_enable(void)
{
    MH_REG_SET(ETH->dmaomr, ETH_DMAOMR_ST);
}

void eth_dma_tx_disable(void)
{
    MH_REG_CLR(ETH->dmaomr, ETH_DMAOMR_ST);
}

void eth_dma_rx_enable(void)
{
    MH_REG_SET(ETH->dmaomr, ETH_DMAOMR_SR);
}

void eth_dma_rx_disable(void)
{
    MH_REG_CLR(ETH->dmaomr, ETH_DMAOMR_SR);
}

bool eth_dma_overflow_get(eth_dma_overflow_mask_t overflow)
{
    return (ETH->dmamfbocr & overflow) != 0UL;
}

uint32_t eth_dma_rx_missed_frames_get(void)
{
    return MH_FIELD_GET(ETH_DMAMFBOCR_MFA_MASK, ETH_DMAMFBOCR_MFA_POS, ETH->dmamfbocr);
}

uint32_t eth_dma_buf_unavail_missed_frames_get(void)
{
    return ETH->dmamfbocr & ETH_DMAMFBOCR_MFC_MASK;
}

uint32_t eth_dma_curr_tx_desc_get(void)
{
    return ETH->dmachtdr;
}

uint32_t eth_dma_curr_rx_desc_get(void)
{
    return ETH->dmachrdr;
}

uint32_t eth_dma_curr_tx_buf_get(void)
{
    return ETH->dmachtbar;
}

uint32_t eth_dma_curr_rx_buf_get(void)
{
    return ETH->dmachrbar;
}

void eth_dma_tx_resume(void)
{
    ETH->dmatpdr = 0UL;
}

void eth_dma_rx_resume(void)
{
    ETH->dmarpdr = 0UL;
}

void eth_dma_rx_watchdog_set(uint8_t value)
{
    ETH->dmarswtr = (uint32_t)value;
}

void eth_pmt_wuffr_reset(void)
{
    MH_REG_SET(ETH->macpmtcsr, ETH_MACPMTCSR_WFFRPR_MASK);
    eth_reg_write_sync(&ETH->macpmtcsr);
}

void eth_pmt_wuffr_set(const uint32_t *buffer)
{
    uint32_t i;

    if (buffer == NULL) {
        return;
    }
    for (i = 0UL; i < 8UL; i++) {
        ETH->macrwuffr = buffer[i];
        eth_reg_write_sync(&ETH->macrwuffr);
    }
}

void eth_pmt_global_unicast_enable(void)
{
    MH_REG_SET(ETH->macpmtcsr, ETH_MACPMTCSR_GU_MASK);
    eth_reg_write_sync(&ETH->macpmtcsr);
}

void eth_pmt_global_unicast_disable(void)
{
    MH_REG_CLR(ETH->macpmtcsr, ETH_MACPMTCSR_GU_MASK);
    eth_reg_write_sync(&ETH->macpmtcsr);
}

bool eth_pmt_flag_get(eth_pmt_flag_mask_t flag)
{
    return (ETH->macpmtcsr & flag) != 0UL;
}

void eth_pmt_wakeup_frame_enable(void)
{
    MH_REG_SET(ETH->macpmtcsr, ETH_MACPMTCSR_WFE_MASK);
    eth_reg_write_sync(&ETH->macpmtcsr);
}

void eth_pmt_wakeup_frame_disable(void)
{
    MH_REG_CLR(ETH->macpmtcsr, ETH_MACPMTCSR_WFE_MASK);
    eth_reg_write_sync(&ETH->macpmtcsr);
}

void eth_pmt_magic_packet_enable(void)
{
    MH_REG_SET(ETH->macpmtcsr, ETH_MACPMTCSR_MPE_MASK);
    eth_reg_write_sync(&ETH->macpmtcsr);
}

void eth_pmt_magic_packet_disable(void)
{
    MH_REG_CLR(ETH->macpmtcsr, ETH_MACPMTCSR_MPE_MASK);
    eth_reg_write_sync(&ETH->macpmtcsr);
}

void eth_pmt_power_down_enable(void)
{
    MH_REG_SET(ETH->macpmtcsr, ETH_MACPMTCSR_PD_MASK);
    eth_reg_write_sync(&ETH->macpmtcsr);
}

void eth_pmt_power_down_disable(void)
{
    MH_REG_CLR(ETH->macpmtcsr, ETH_MACPMTCSR_PD_MASK);
    eth_reg_write_sync(&ETH->macpmtcsr);
}

void eth_mmc_counter_preset_full(void)
{
    MH_REG_SET(ETH->mmccr, ETH_MMCCR_MCFHP_MASK | ETH_MMCCR_MCP_MASK);
}

void eth_mmc_counter_preset_half(void)
{
    MH_REG_CLR(ETH->mmccr, ETH_MMCCR_MCFHP_MASK);
    MH_REG_SET(ETH->mmccr, ETH_MMCCR_MCP_MASK);
}

void eth_mmc_counter_freeze_enable(void)
{
    MH_REG_SET(ETH->mmccr, ETH_MMCCR_MCF_MASK);
}

void eth_mmc_counter_freeze_disable(void)
{
    MH_REG_CLR(ETH->mmccr, ETH_MMCCR_MCF_MASK);
}

void eth_mmc_reset_on_read_enable(void)
{
    MH_REG_SET(ETH->mmccr, ETH_MMCCR_ROR_MASK);
}

void eth_mmc_reset_on_read_disable(void)
{
    MH_REG_CLR(ETH->mmccr, ETH_MMCCR_ROR_MASK);
}

void eth_mmc_counter_rollover_enable(void)
{
    /* MMCCR.CSR stops rollover when set; clearing it enables rollover */
    MH_REG_CLR(ETH->mmccr, ETH_MMCCR_CSR_MASK);
}

void eth_mmc_counter_rollover_disable(void)
{
    MH_REG_SET(ETH->mmccr, ETH_MMCCR_CSR_MASK);
}

void eth_mmc_counters_reset(void)
{
    MH_REG_SET(ETH->mmccr, ETH_MMCCR_CR_MASK);
}

void eth_mmc_it_enable(eth_mmc_it_mask_t it)
{
    if ((it & ETH_MMC_IT_RX_MARKER) != 0UL) {
        MH_REG_CLR(ETH->mmcrimr, it & ~ETH_MMC_IT_RX_MARKER);
    } else {
        MH_REG_CLR(ETH->mmctimr, it);
    }
}

void eth_mmc_it_disable(eth_mmc_it_mask_t it)
{
    if ((it & ETH_MMC_IT_RX_MARKER) != 0UL) {
        MH_REG_SET(ETH->mmcrimr, it & ~ETH_MMC_IT_RX_MARKER);
    } else {
        MH_REG_SET(ETH->mmctimr, it);
    }
}

bool eth_mmc_it_flag_get(eth_mmc_it_mask_t it)
{
    if ((it & ETH_MMC_IT_RX_MARKER) != 0UL) {
        uint32_t bit = it & ~ETH_MMC_IT_RX_MARKER;
        return ((ETH->mmcrir & bit) != 0UL) && ((ETH->mmcrimr & bit) == 0UL);
    }
    return ((ETH->mmctir & it) != 0UL) && ((ETH->mmctimr & it) == 0UL);
}

uint32_t eth_mmc_reg_get(eth_mmc_reg_t reg)
{
    return *(__IO uint32_t *)(ETH_BASE + (uint32_t)reg);
}
