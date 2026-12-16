/**
 * @file    mh242x_eth.h
 * @brief   Ethernet MAC and DMA driver interface for MH242x series MCUs.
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

#ifndef MH242X_ETH_H
#define MH242X_ETH_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Packet & PHY timeout defaults (must precede mh24xx_eth_conf.h) */
#define ETH_MAX_PACKET_SIZE       (1524U)
#define PHY_READ_TO               (0x0004FFFFUL)

#include "mh24xx_eth_conf.h"

/* Ethernet return status */
#define ETH_ERROR                 (0UL)
#define ETH_SUCCESS               (1UL)

/* Buffer & packet constants */
#ifndef ETH_RX_BUF_SIZE
#define ETH_RX_BUF_SIZE           (1524U)
#endif
#ifndef ETH_TX_BUF_SIZE
#define ETH_TX_BUF_SIZE           (1524U)
#endif
#ifndef ETH_RXBUFNB
#define ETH_RXBUFNB               (4U)
#endif
#ifndef ETH_TXBUFNB
#define ETH_TXBUFNB               (4U)
#endif

/* MAC register bitmasks */
#define ETH_MACCR_WD              MH_BIT(23U)
#define ETH_MACCR_JD              MH_BIT(22U)
#define ETH_MACCR_IFG_96BIT       (0x00000000UL)
#define ETH_MACCR_CSD             MH_BIT(16U)
#define ETH_MACCR_FES             MH_BIT(14U)
#define ETH_MACCR_ROD             MH_BIT(13U)
#define ETH_MACCR_LM              MH_BIT(12U)
#define ETH_MACCR_DM              MH_BIT(11U)
#define ETH_MACCR_IPCO            MH_BIT(10U)
#define ETH_MACCR_RD              MH_BIT(9U)
#define ETH_MACCR_APCS            MH_BIT(7U)
#define ETH_MACCR_BL_10           (0x00000000UL)
#define ETH_MACCR_DC              MH_BIT(4U)
#define ETH_MACCR_TE              MH_BIT(3U)
#define ETH_MACCR_RE              MH_BIT(2U)

#define ETH_MACFFR_RA             (0x80000000UL)
#define ETH_MACFFR_PCF_BLOCKALL   (0x00000040UL)
#define ETH_MACFFR_BFD            MH_BIT(5U)
#define ETH_MACFFR_PAM            MH_BIT(4U)
#define ETH_MACFFR_DAIF           MH_BIT(3U)
#define ETH_MACFFR_HM             MH_BIT(2U)
#define ETH_MACFFR_HU             MH_BIT(1U)
#define ETH_MACFFR_PM             MH_BIT(0U)

#define ETH_MACFCR_ZQPD           MH_BIT(7U)
#define ETH_MACFCR_PLT_MINUS4     (0x00000000UL)
#define ETH_MACFCR_UPFD           MH_BIT(3U)
#define ETH_MACFCR_RFCE           MH_BIT(2U)
#define ETH_MACFCR_TFCE           MH_BIT(1U)

/* DMA register bitmasks */
#define ETH_DMAOMR_DTCEFD         MH_BIT(26U)
#define ETH_DMAOMR_RSF            MH_BIT(25U)
#define ETH_DMAOMR_DFRF           MH_BIT(24U)
#define ETH_DMAOMR_TSF            MH_BIT(21U)
#define ETH_DMAOMR_FTF            MH_BIT(20U)
#define ETH_DMAOMR_ST             MH_BIT(13U)
#define ETH_DMAOMR_FEF            MH_BIT(7U)
#define ETH_DMAOMR_FUGF           MH_BIT(6U)
#define ETH_DMAOMR_OSF            MH_BIT(2U)
#define ETH_DMAOMR_SR             MH_BIT(1U)

#define ETH_DMABMR_AAB            MH_BIT(25U)
#define ETH_DMABMR_USP            MH_BIT(23U)
#define ETH_DMABMR_RDP_32BEAT     (32UL << 17U)
#define ETH_DMABMR_FB             MH_BIT(16U)
#define ETH_DMABMR_RTPR_2_1       (0x00004000UL)
#define ETH_DMABMR_PBL_32BEAT     (32UL << 8U)
#define ETH_DMABMR_EDE            MH_BIT(7U)
#define ETH_DMABMR_SR             MH_BIT(0U)

#define ETH_DMASR_TUS             MH_BIT(2U)
#define ETH_DMASR_RBUS            MH_BIT(7U)
#define ETH_DMASR_RS              MH_BIT(6U)
#define ETH_DMASR_NIS             MH_BIT(16U)

/* DMA interrupt & flag bitmasks (combinable with bitwise OR) */
#define ETH_DMA_IT_T              MH_BIT(0U)
#define ETH_DMA_IT_R              MH_BIT(6U)
#define ETH_DMA_IT_NIS            MH_BIT(16U)
typedef uint32_t eth_dma_it_mask_t;

#define ETH_DMA_FLAG_T            MH_BIT(0U)
#define ETH_DMA_FLAG_R            MH_BIT(6U)
#define ETH_DMA_FLAG_RBUS         MH_BIT(7U)
#define ETH_DMA_FLAG_TUS          MH_BIT(2U)
typedef uint32_t eth_dma_flag_mask_t;

/* MAC address register indices */
#define ETH_MAC_ADDR0             (0x00000000UL)
#define ETH_MAC_ADDR1             (0x00000008UL)
#define ETH_MAC_ADDR2             (0x00000010UL)
#define ETH_MAC_ADDR3             (0x00000018UL)
typedef uint32_t eth_mac_addr_t;

/* TX/RX descriptor bits */
#define ETH_DMATXDESC_OWN         (0x80000000UL)
#define ETH_DMATXDESC_IC          (0x40000000UL)
#define ETH_DMATXDESC_LS          (0x20000000UL)
#define ETH_DMATXDESC_FS          (0x10000000UL)
#define ETH_DMATXDESC_TCH         (0x00100000UL)
#define ETH_DMATXDESC_CIC_FULL    (0x00C00000UL)
#define ETH_DMATXDESC_CIC_DISABLE (0x00000000UL)
typedef uint32_t eth_checksum_t;
#define ETH_DMATXDESC_TBS1        (0x00001FFFUL)

#define ETH_DMARXDESC_OWN         (0x80000000UL)
#define ETH_DMARXDESC_FL          (0x3FFF0000UL)
#define ETH_DMARXDESC_ES          (0x00008000UL)
#define ETH_DMARXDESC_FS          (0x00000200UL)
#define ETH_DMARXDESC_LS          (0x00000100UL)
#define ETH_DMARXDESC_DIC         (0x80000000UL)
#define ETH_DMARXDESC_RCH         (0x00004000UL)
#define ETH_DMARXDESC_RBS1        (0x00001FFFUL)

#ifdef USE_ENHANCED_DMA_DESCRIPTORS
/* RDES4 single-bit flags for eth_dma_rx_desc_ptp_ext_flag_get(). */
#define ETH_DMARXDESC_EXT_PTP_VERSION     MH_BIT(13U)
#define ETH_DMARXDESC_EXT_PTP_FRAME_TYPE  MH_BIT(12U)
#define ETH_DMARXDESC_EXT_IPV6            MH_BIT(7U)
#define ETH_DMARXDESC_EXT_IPV4            MH_BIT(6U)
#define ETH_DMARXDESC_EXT_CSUM_BYPASS     MH_BIT(5U)
#define ETH_DMARXDESC_EXT_PAYLOAD_ERROR   MH_BIT(4U)
#define ETH_DMARXDESC_EXT_HEADER_ERROR    MH_BIT(3U)

/* Compare (desc->ext_status & field_mask) with the encoded value. */
#define ETH_DMARXDESC_EXT_PTP_MSG_MASK                (0x0F00UL)
#define ETH_DMARXDESC_EXT_PTP_SYNC                    (0x0100UL)
#define ETH_DMARXDESC_EXT_PTP_FOLLOW_UP               (0x0200UL)
#define ETH_DMARXDESC_EXT_PTP_DELAY_REQ               (0x0300UL)
#define ETH_DMARXDESC_EXT_PTP_DELAY_RESP              (0x0400UL)
#define ETH_DMARXDESC_EXT_PTP_PDELAY_REQ_OR_ANNOUNCE  (0x0500UL)
#define ETH_DMARXDESC_EXT_PTP_PDELAY_RESP_OR_MGMT     (0x0600UL)
#define ETH_DMARXDESC_EXT_PTP_PDELAY_FUP_OR_SIGNAL    (0x0700UL)
#define ETH_DMARXDESC_EXT_IP_PAYLOAD_MASK             (0x0007UL)
#define ETH_DMARXDESC_EXT_IP_UDP                      (0x0001UL)
#define ETH_DMARXDESC_EXT_IP_TCP                      (0x0002UL)
#define ETH_DMARXDESC_EXT_IP_ICMP                     (0x0003UL)
#endif

/* Standard PHY registers & bits */
#define PHY_BCR                   (0x00U)
#define PHY_BSR                   (0x01U)
#define PHY_RESET                 (0x8000U)
#define PHY_AUTONEGOTIATION       (0x1000U)
#define PHY_AUTONEGO_COMPLETE     (0x0020U)
#ifndef PHY_LINKED_STATUS
#define PHY_LINKED_STATUS         (0x0004U)
#endif
#define PHY_FULLDUPLEX_100M       (0x2100U)
#define PHY_HALFDUPLEX_100M       (0x2000U)
#define PHY_FULLDUPLEX_10M        (0x0100U)
#define PHY_HALFDUPLEX_10M        (0x0000U)

#define ETH_SPEED_10M             (0x00000000UL)
#define ETH_SPEED_100M            ETH_MACCR_FES
#define ETH_MODE_HALFDUPLEX       (0x00000000UL)
#define ETH_MODE_FULLDUPLEX       ETH_MACCR_DM

/* MACCR / MACFFR / MACFCR / MACVLANTR / DMAOMR configuration enums */
typedef enum {
    ETH_IFG_96BIT = 0x00000000UL,
    ETH_IFG_88BIT = 0x00020000UL,
    ETH_IFG_80BIT = 0x00040000UL,
    ETH_IFG_72BIT = 0x00060000UL,
    ETH_IFG_64BIT = 0x00080000UL,
    ETH_IFG_56BIT = 0x000A0000UL,
    ETH_IFG_48BIT = 0x000C0000UL,
    ETH_IFG_40BIT = 0x000E0000UL
} eth_ifg_t;

typedef enum {
    ETH_BACKOFF_LIMIT_10 = 0x00000000UL,
    ETH_BACKOFF_LIMIT_8  = 0x00000020UL,
    ETH_BACKOFF_LIMIT_4  = 0x00000040UL,
    ETH_BACKOFF_LIMIT_1  = 0x00000060UL
} eth_backoff_limit_t;

typedef enum {
    ETH_SRC_ADDR_FILTER_DISABLE = 0x00000000UL,
    ETH_SRC_ADDR_FILTER_NORMAL  = 0x00000200UL,
    ETH_SRC_ADDR_FILTER_INVERSE = 0x00000300UL
} eth_src_addr_filter_t;

typedef enum {
    ETH_PASS_CTRL_BLOCK_ALL      = 0x00000040UL,
    ETH_PASS_CTRL_FORWARD_ALL    = 0x00000080UL,
    ETH_PASS_CTRL_FORWARD_PASSED = 0x000000C0UL
} eth_pass_ctrl_frames_t;

typedef enum {
    ETH_DST_ADDR_FILTER_NORMAL  = 0x00000000UL,
    ETH_DST_ADDR_FILTER_INVERSE = 0x00000008UL
} eth_dst_addr_filter_t;

typedef enum {
    ETH_MULTICAST_FILTER_PERFECT      = 0x00000000UL,
    ETH_MULTICAST_FILTER_NONE         = 0x00000010UL,
    ETH_MULTICAST_FILTER_HASH         = 0x00000004UL,
    ETH_MULTICAST_FILTER_PERFECT_HASH = 0x00000404UL
} eth_multicast_filter_t;

typedef enum {
    ETH_UNICAST_FILTER_PERFECT      = 0x00000000UL,
    ETH_UNICAST_FILTER_HASH         = 0x00000002UL,
    ETH_UNICAST_FILTER_PERFECT_HASH = 0x00000402UL
} eth_unicast_filter_t;

typedef enum {
    ETH_PAUSE_LOW_MINUS4   = 0x00000000UL,
    ETH_PAUSE_LOW_MINUS28  = 0x00000010UL,
    ETH_PAUSE_LOW_MINUS144 = 0x00000020UL,
    ETH_PAUSE_LOW_MINUS256 = 0x00000030UL
} eth_pause_low_thresh_t;

typedef enum {
    ETH_VLAN_TAG_CMP_16BIT = 0x00000000UL,
    ETH_VLAN_TAG_CMP_12BIT = 0x00010000UL
} eth_vlan_tag_cmp_t;

typedef enum {
    ETH_TX_THRESH_64B  = 0x00000000UL,
    ETH_TX_THRESH_128B = 0x00004000UL,
    ETH_TX_THRESH_192B = 0x00008000UL,
    ETH_TX_THRESH_256B = 0x0000C000UL,
    ETH_TX_THRESH_40B  = 0x00010000UL,
    ETH_TX_THRESH_32B  = 0x00014000UL,
    ETH_TX_THRESH_24B  = 0x00018000UL,
    ETH_TX_THRESH_16B  = 0x0001C000UL
} eth_tx_thresh_t;

typedef enum {
    ETH_RX_THRESH_64B  = 0x00000000UL,
    ETH_RX_THRESH_32B  = 0x00000008UL,
    ETH_RX_THRESH_96B  = 0x00000010UL,
    ETH_RX_THRESH_128B = 0x00000018UL
} eth_rx_thresh_t;

typedef struct {
    bool                   auto_negotiation;
    uint32_t               speed;
    uint32_t               duplex_mode;
    bool                   checksum_offload;
    bool                   watchdog;
    bool                   jabber;
    eth_ifg_t              inter_frame_gap;
    bool                   carrier_sense;
    bool                   receive_own;
    bool                   loopback;
    bool                   retry_transmission;
    bool                   auto_pad_crc_strip;
    eth_backoff_limit_t    backoff_limit;
    bool                   deferral_check;
    bool                   receive_all;
    eth_src_addr_filter_t  source_addr_filter;
    eth_pass_ctrl_frames_t pass_ctrl_frames;
    bool                   broadcast_frames;
    eth_dst_addr_filter_t  dest_addr_filter;
    bool                   promiscuous_mode;
    eth_multicast_filter_t multicast_frames_filter;
    eth_unicast_filter_t   unicast_frames_filter;
    uint32_t               hash_table_high;
    uint32_t               hash_table_low;
    uint16_t               pause_time;
    bool                   zero_quanta_pause;
    eth_pause_low_thresh_t pause_low_threshold;
    bool                   unicast_pause_frame_detect;
    bool                   rx_flow_control;
    bool                   tx_flow_control;
    eth_vlan_tag_cmp_t     vlan_tag_comparison;
    uint16_t               vlan_tag_id;
    bool                   drop_tcpip_checksum_err;
    bool                   rx_store_forward;
    bool                   flush_rx_frame;
    bool                   tx_store_forward;
    eth_tx_thresh_t        tx_threshold_ctrl;
    bool                   forward_error_frames;
    bool                   forward_undersized_frames;
    eth_rx_thresh_t        rx_threshold_ctrl;
    bool                   second_frame_operate;
    bool                   address_aligned_beats;
    bool                   fixed_burst;
    uint32_t               rx_dma_burst_len;
    uint32_t               tx_dma_burst_len;
    uint8_t                desc_skip_len;
    uint32_t               dma_arbitration;
} eth_cfg_t;

typedef struct {
    __IO uint32_t status;
    uint32_t      control_buf_size;
    uint32_t      buf1_addr;
    uint32_t      buf2_next_desc_addr;
#ifdef USE_ENHANCED_DMA_DESCRIPTORS
    uint32_t      ext_status;
    uint32_t      reserved1;
    uint32_t      timestamp_low;
    uint32_t      timestamp_high;
#endif
} eth_dma_desc_t;

typedef struct {
    uint32_t        length;
    uint32_t        buffer;
    eth_dma_desc_t *descriptor;
} eth_frame_t;

typedef struct {
    __IO eth_dma_desc_t *fs_rx_desc;
    __IO eth_dma_desc_t *ls_rx_desc;
    __IO uint32_t        seg_count;
} eth_rx_frame_info_t;

extern __IO eth_dma_desc_t *g_eth_dma_tx_desc;
extern __IO eth_dma_desc_t *g_eth_dma_rx_desc;
extern eth_rx_frame_info_t  g_eth_rx_frame_info;

/**
 * @brief  Reset ETH peripheral to its default state.
 */
void        eth_deinit(void);
/**
 * @brief  Fill ETH configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void        eth_cfg_default(eth_cfg_t *cfg);
/**
 * @brief  Initialize ETH peripheral according to cfg.
 * @param  cfg  Pointer to the module configuration structure.
 * @param  phy_addr  5-bit PHY MDIO address (0..31).
 * @retval Operation result (uint32_t).
 */
uint32_t    eth_init(eth_cfg_t *cfg, uint16_t phy_addr);
/**
 * @brief  ETH software reset operation.
 */
void        eth_software_reset(void);
/**
 * @brief  ETH software reset is active operation.
 * @retval true if active/set, false otherwise.
 */
bool        eth_software_reset_is_active(void);
/**
 * @brief  ETH start operation.
 */
void        eth_start(void);
/**
 * @brief  ETH stop operation.
 */
void        eth_stop(void);
/**
 * @brief  ETH phy read operation.
 * @param  phy_addr  5-bit PHY MDIO address (0..31).
 * @param  phy_reg  5-bit PHY register address (0..31).
 * @retval Operation result (uint16_t).
 */
uint16_t    eth_phy_read(uint16_t phy_addr, uint16_t phy_reg);
/**
 * @brief  ETH phy write operation.
 * @param  phy_addr  5-bit PHY MDIO address (0..31).
 * @param  phy_reg  5-bit PHY register address (0..31).
 * @param  val  Parameter val.
 * @retval Operation result (uint32_t).
 */
uint32_t    eth_phy_write(uint16_t phy_addr, uint16_t phy_reg, uint16_t val);
/**
 * @brief  Set ETH mac addr.
 * @param  mac_addr_reg  Parameter mac_addr_reg.
 * @param  addr  Target address.
 */
void        eth_mac_addr_set(eth_mac_addr_t mac_addr_reg, const uint8_t *addr);

/**
 * @brief  ETH dma rx desc chain init operation.
 * @param  rx_descs  Parameter rx_descs.
 * @param  rx_buf  Parameter rx_buf.
 * @param  rx_count  Parameter rx_count.
 */
void        eth_dma_rx_desc_chain_init(eth_dma_desc_t *rx_descs, uint8_t *rx_buf, uint32_t rx_count);
/**
 * @brief  ETH dma tx desc chain init operation.
 * @param  tx_descs  Parameter tx_descs.
 * @param  tx_buf  Parameter tx_buf.
 * @param  tx_count  Parameter tx_count.
 */
void        eth_dma_tx_desc_chain_init(eth_dma_desc_t *tx_descs, uint8_t *tx_buf, uint32_t tx_count);
/**
 * @brief  Enable ETH dma rx desc it.
 * @param  rx_desc  Parameter rx_desc.
 */
void        eth_dma_rx_desc_it_enable(eth_dma_desc_t *rx_desc);
/**
 * @brief  Disable ETH dma rx desc it.
 * @param  rx_desc  Parameter rx_desc.
 */
void        eth_dma_rx_desc_it_disable(eth_dma_desc_t *rx_desc);
/**
 * @brief  Set ETH dma tx desc checksum.
 * @param  tx_desc  Parameter tx_desc.
 * @param  checksum  Parameter checksum.
 */
void        eth_dma_tx_desc_checksum_set(eth_dma_desc_t *tx_desc, eth_checksum_t checksum);

/**
 * @brief  ETH frame received check operation.
 * @retval Operation result (uint32_t).
 */
uint32_t    eth_frame_received_check(void);
/**
 * @brief  Get ETH rx frame.
 * @retval Operation result (eth_frame_t).
 */
eth_frame_t eth_rx_frame_get(void);
/**
 * @brief  Get ETH rx frame it.
 * @retval Operation result (eth_frame_t).
 */
eth_frame_t eth_rx_frame_it_get(void);
/**
 * @brief  ETH tx desc prepare operation.
 * @param  frame_len  Parameter frame_len.
 * @retval Operation result (uint32_t).
 */
uint32_t    eth_tx_desc_prepare(uint16_t frame_len);

/**
 * @brief  Enable ETH dma it.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void        eth_dma_it_enable(eth_dma_it_mask_t it);
/**
 * @brief  Disable ETH dma it.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void        eth_dma_it_disable(eth_dma_it_mask_t it);
/**
 * @brief  Get ETH dma flag.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool        eth_dma_flag_get(eth_dma_flag_mask_t flag);
/**
 * @brief  ETH dma it flag clear operation.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void        eth_dma_it_flag_clear(eth_dma_it_mask_t it);

/* MAC status / interrupt bitmasks */
#define ETH_MAC_FLAG_PMT           MH_BIT(3U)
#define ETH_MAC_FLAG_MMC           MH_BIT(4U)
#define ETH_MAC_FLAG_MMCR          MH_BIT(5U)
#define ETH_MAC_FLAG_MMCT          MH_BIT(6U)
#define ETH_MAC_FLAG_TST           MH_BIT(9U)
typedef uint32_t eth_mac_flag_mask_t;

#define ETH_MAC_IT_PMT             MH_BIT(3U)
#define ETH_MAC_IT_MMC             MH_BIT(4U)
#define ETH_MAC_IT_MMCR            MH_BIT(5U)
#define ETH_MAC_IT_MMCT            MH_BIT(6U)
#define ETH_MAC_IT_TST             MH_BIT(9U)
typedef uint32_t eth_mac_it_mask_t;

/* MAC address filter mode & byte mask */
typedef enum {
    ETH_MAC_ADDR_FILTER_SA = 0U, /*!< Match against Source Address */
    ETH_MAC_ADDR_FILTER_DA = 1U  /*!< Match against Destination Address */
} eth_mac_addr_filter_t;

#define ETH_MAC_ADDR_MASK_BYTE1    MH_BIT(24U)
#define ETH_MAC_ADDR_MASK_BYTE2    MH_BIT(25U)
#define ETH_MAC_ADDR_MASK_BYTE3    MH_BIT(26U)
#define ETH_MAC_ADDR_MASK_BYTE4    MH_BIT(27U)
#define ETH_MAC_ADDR_MASK_BYTE5    MH_BIT(28U)
#define ETH_MAC_ADDR_MASK_BYTE6    MH_BIT(29U)
typedef uint32_t eth_mac_addr_byte_mask_t;

/* Descriptor extra bitmasks & buffer selector */
#define ETH_DMATXDESC_DC           MH_BIT(27U) /*!< Disable CRC */
#define ETH_DMATXDESC_DP           MH_BIT(26U) /*!< Disable Padding */
#define ETH_DMATXDESC_CC_POS       (3U)
#define ETH_DMATXDESC_CC_MASK      (0x00000078UL)
#define ETH_DMATXDESC_TBS2_POS     (16U)
#define ETH_DMATXDESC_TBS2         (0x1FFF0000UL)
#define ETH_DMARXDESC_RBS2_POS     (16U)
#define ETH_DMARXDESC_RBS2         (0x1FFF0000UL)

typedef enum {
    ETH_DMA_RX_BUF1 = 0U,
    ETH_DMA_RX_BUF2 = 1U
} eth_dma_rx_buf_t;

/* DMA transmit / receive process states (DMASR[22:20] / DMASR[19:17]) */
#define ETH_DMA_TX_STATE_STOPPED   (0x00000000UL)
#define ETH_DMA_TX_STATE_FETCHING  (0x00100000UL)
#define ETH_DMA_TX_STATE_WAITING   (0x00200000UL)
#define ETH_DMA_TX_STATE_READING   (0x00300000UL)
#define ETH_DMA_TX_STATE_SUSPENDED (0x00600000UL)
#define ETH_DMA_TX_STATE_CLOSING   (0x00700000UL)

#define ETH_DMA_RX_STATE_STOPPED   (0x00000000UL)
#define ETH_DMA_RX_STATE_FETCHING  (0x00020000UL)
#define ETH_DMA_RX_STATE_WAITING   (0x00060000UL)
#define ETH_DMA_RX_STATE_SUSPENDED (0x00080000UL)
#define ETH_DMA_RX_STATE_CLOSING   (0x000A0000UL)
#define ETH_DMA_RX_STATE_QUEUING   (0x000E0000UL)

/* DMA missed-frame / FIFO overflow flags (DMAMFBOCR) */
#define ETH_DMA_OVERFLOW_RXFIFO    MH_BIT(28U)
#define ETH_DMA_OVERFLOW_MISSED    MH_BIT(16U)
typedef uint32_t eth_dma_overflow_mask_t;

/* PMT status flags (MACPMTCSR) */
#define ETH_PMT_FLAG_MPR           MH_BIT(5U)
#define ETH_PMT_FLAG_WUFR          MH_BIT(6U)
#define ETH_PMT_FLAG_WUFFRPR       MH_BIT(31U)
typedef uint32_t eth_pmt_flag_mask_t;

/* MMC interrupt bitmasks (bit 28 distinguishes RX vs TX) */
#define ETH_MMC_IT_TGF             MH_BIT(21U)
#define ETH_MMC_IT_TGFMSC          MH_BIT(15U)
#define ETH_MMC_IT_TGFSC           MH_BIT(14U)
#define ETH_MMC_IT_RGUF            (0x10020000UL)
#define ETH_MMC_IT_RFAE            (0x10000040UL)
#define ETH_MMC_IT_RFCE            (0x10000020UL)
typedef uint32_t eth_mmc_it_mask_t;

/* MMC register offsets relative to ETH_BASE */
typedef enum {
    ETH_MMC_REG_CR       = 0x0100U,
    ETH_MMC_REG_RIR      = 0x0104U,
    ETH_MMC_REG_TIR      = 0x0108U,
    ETH_MMC_REG_RIMR     = 0x010CU,
    ETH_MMC_REG_TIMR     = 0x0110U,
    ETH_MMC_REG_TGFSCCR  = 0x014CU,
    ETH_MMC_REG_TGFMSCCR = 0x0150U,
    ETH_MMC_REG_TGFCR    = 0x0168U,
    ETH_MMC_REG_RFCECR   = 0x0194U,
    ETH_MMC_REG_RFAECR   = 0x0198U,
    ETH_MMC_REG_RGUFCR   = 0x01C4U
} eth_mmc_reg_t;

/* Packet size, enhanced descriptors, PHY loopback, and MAC controls */
/** @brief Return the frame length (bytes) stored in a received DMA descriptor. */
uint32_t eth_rx_pkt_size_get(const eth_dma_desc_t *rx_desc);
/** @brief Enable enhanced DMA descriptor format (DMABMR.EDE). */
void     eth_enhanced_desc_enable(void);
/** @brief Disable enhanced DMA descriptor format (DMABMR.EDE). */
void     eth_enhanced_desc_disable(void);
/** @brief Enable PHY internal loopback mode via MDIO BCR. */
uint32_t eth_phy_loopback_enable(uint16_t phy_addr);
/** @brief Disable PHY internal loopback mode via MDIO BCR. */
uint32_t eth_phy_loopback_disable(uint16_t phy_addr);
/** @brief Enable MAC transmission (MACCR.TE). */
void     eth_mac_tx_enable(void);
/** @brief Disable MAC transmission (MACCR.TE). */
void     eth_mac_tx_disable(void);
/** @brief Enable MAC reception (MACCR.RE). */
void     eth_mac_rx_enable(void);
/** @brief Disable MAC reception (MACCR.RE). */
void     eth_mac_rx_disable(void);
/** @brief Check whether MAC flow control pause frame transmission is busy (MACFCR.FCB). */
bool     eth_flow_control_busy_get(void);
/** @brief Initiate transmission of a Pause Control Frame in full-duplex mode. */
void     eth_pause_frame_initiate(void);
/** @brief Enable back-pressure activation in half-duplex mode (MACFCR.BPA). */
void     eth_back_pressure_enable(void);
/** @brief Disable back-pressure activation in half-duplex mode (MACFCR.BPA). */
void     eth_back_pressure_disable(void);
/** @brief Check whether a MAC status flag is set (MACSR). */
bool     eth_mac_flag_get(eth_mac_flag_mask_t flag);
/** @brief Check whether a MAC interrupt is active (MACSR). */
bool     eth_mac_it_flag_get(eth_mac_it_mask_t it);
/** @brief Enable selected MAC interrupts (clears mask bits in MACIMR). */
void     eth_mac_it_enable(eth_mac_it_mask_t it);
/** @brief Disable selected MAC interrupts (sets mask bits in MACIMR). */
void     eth_mac_it_disable(eth_mac_it_mask_t it);
/** @brief Read a 6-byte MAC address from MACA0..MACA3 into addr[0..5]. */
void     eth_mac_addr_get(eth_mac_addr_t mac_addr_reg, uint8_t *addr);
/** @brief Enable perfect filtering for MAC address 1..3 (MACAxHR.AE). */
void     eth_mac_addr_filter_enable(eth_mac_addr_t mac_addr_reg);
/** @brief Disable perfect filtering for MAC address 1..3 (MACAxHR.AE). */
void     eth_mac_addr_filter_disable(eth_mac_addr_t mac_addr_reg);
/** @brief Configure MAC address 1..3 filter to match Source or Destination address. */
void     eth_mac_addr_filter_config(eth_mac_addr_t mac_addr_reg, eth_mac_addr_filter_t filter);
/** @brief Configure byte comparison mask bits (MBC) for MAC address 1..3. */
void     eth_mac_addr_mask_bytes_set(eth_mac_addr_t mac_addr_reg, eth_mac_addr_byte_mask_t mask);

/* Tx/Rx descriptor helpers */
/** @brief Check whether a flag is set in a Tx DMA descriptor status word. */
bool     eth_dma_tx_desc_flag_get(const eth_dma_desc_t *tx_desc, uint32_t flag);
/** @brief Return the collision count (0..15) from a Tx DMA descriptor. */
uint32_t eth_dma_tx_desc_collision_count_get(const eth_dma_desc_t *tx_desc);
/** @brief Set the OWN bit of a Tx DMA descriptor to hand it to DMA. */
void     eth_dma_tx_desc_own_set(eth_dma_desc_t *tx_desc);
/** @brief Enable interrupt-on-completion for a Tx DMA descriptor (TDES0.IC). */
void     eth_dma_tx_desc_it_enable(eth_dma_desc_t *tx_desc);
/** @brief Disable interrupt-on-completion for a Tx DMA descriptor (TDES0.IC). */
void     eth_dma_tx_desc_it_disable(eth_dma_desc_t *tx_desc);
/** @brief Set first/last segment flags (ETH_DMATXDESC_FS / LS) on a Tx DMA descriptor. */
void     eth_dma_tx_desc_segment_set(eth_dma_desc_t *tx_desc, uint32_t segment);
/** @brief Enable hardware CRC insertion for a Tx DMA descriptor (clears TDES0.DC). */
void     eth_dma_tx_desc_crc_enable(eth_dma_desc_t *tx_desc);
/** @brief Disable hardware CRC insertion for a Tx DMA descriptor (sets TDES0.DC). */
void     eth_dma_tx_desc_crc_disable(eth_dma_desc_t *tx_desc);
/** @brief Enable second-address chained mode on a Tx DMA descriptor (TDES0.TCH). */
void     eth_dma_tx_desc_chained_enable(eth_dma_desc_t *tx_desc);
/** @brief Disable second-address chained mode on a Tx DMA descriptor (TDES0.TCH). */
void     eth_dma_tx_desc_chained_disable(eth_dma_desc_t *tx_desc);
/** @brief Enable short-frame padding on a Tx DMA descriptor (clears TDES0.DP). */
void     eth_dma_tx_desc_short_pad_enable(eth_dma_desc_t *tx_desc);
/** @brief Disable short-frame padding on a Tx DMA descriptor (sets TDES0.DP). */
void     eth_dma_tx_desc_short_pad_disable(eth_dma_desc_t *tx_desc);
/** @brief Set Buffer 1 and Buffer 2 sizes on a Tx DMA descriptor. */
void     eth_dma_tx_desc_buf_size_set(eth_dma_desc_t *tx_desc, uint32_t buf1_size, uint32_t buf2_size);
/** @brief Check whether a flag is set in an Rx DMA descriptor status word. */
bool     eth_dma_rx_desc_flag_get(const eth_dma_desc_t *rx_desc, uint32_t flag);
#ifdef USE_ENHANCED_DMA_DESCRIPTORS
/** @brief Test any selected RDES4 flag. Use masked equality for PTP message and IP payload types. */
bool     eth_dma_rx_desc_ptp_ext_flag_get(const eth_dma_desc_t *rx_desc, uint32_t flag);
#endif
/** @brief Set the OWN bit of an Rx DMA descriptor to hand it back to DMA. */
void     eth_dma_rx_desc_own_set(eth_dma_desc_t *rx_desc);
/** @brief Return the received frame length (bytes) from an Rx DMA descriptor. */
uint32_t eth_dma_rx_desc_frame_len_get(const eth_dma_desc_t *rx_desc);
/** @brief Enable second-address chained mode on an Rx DMA descriptor (RDES1.RCH). */
void     eth_dma_rx_desc_chained_enable(eth_dma_desc_t *rx_desc);
/** @brief Disable second-address chained mode on an Rx DMA descriptor (RDES1.RCH). */
void     eth_dma_rx_desc_chained_disable(eth_dma_desc_t *rx_desc);
/** @brief Return Buffer 1 or Buffer 2 size from an Rx DMA descriptor. */
uint32_t eth_dma_rx_desc_buf_size_get(const eth_dma_desc_t *rx_desc, eth_dma_rx_buf_t buf);

/* DMA state, control, FIFO flush, counters, and current pointers */
/** @brief Clear selected DMA status flags in DMASR. */
void     eth_dma_flag_clear(eth_dma_flag_mask_t flag);
/** @brief Check whether a DMA interrupt flag is set (DMASR). */
bool     eth_dma_it_flag_get(eth_dma_it_mask_t it);
/** @brief Return the current DMA transmit process state (DMASR[22:20]). */
uint32_t eth_dma_tx_state_get(void);
/** @brief Return the current DMA receive process state (DMASR[19:17]). */
uint32_t eth_dma_rx_state_get(void);
/** @brief Trigger a DMA transmit FIFO flush (DMAOMR.FTF). */
void     eth_dma_tx_fifo_flush(void);
/** @brief Check whether a DMA transmit FIFO flush is still in progress. */
bool     eth_dma_tx_fifo_flush_is_active(void);
/** @brief Start DMA transmission (DMAOMR.ST). */
void     eth_dma_tx_enable(void);
/** @brief Stop DMA transmission (DMAOMR.ST). */
void     eth_dma_tx_disable(void);
/** @brief Start DMA reception (DMAOMR.SR). */
void     eth_dma_rx_enable(void);
/** @brief Stop DMA reception (DMAOMR.SR). */
void     eth_dma_rx_disable(void);
/** @brief Check DMA missed-frame or Rx FIFO overflow bit in DMAMFBOCR. */
bool     eth_dma_overflow_get(eth_dma_overflow_mask_t overflow);
/** @brief Return the count of frames missed due to Rx FIFO overflow (DMAMFBOCR[27:17]). */
uint32_t eth_dma_rx_missed_frames_get(void);
/** @brief Return the count of frames missed due to unavailable Rx buffers (DMAMFBOCR[15:0]). */
uint32_t eth_dma_buf_unavail_missed_frames_get(void);
/** @brief Return the current host transmit descriptor address (DMACHTDR). */
uint32_t eth_dma_curr_tx_desc_get(void);
/** @brief Return the current host receive descriptor address (DMACHRDR). */
uint32_t eth_dma_curr_rx_desc_get(void);
/** @brief Return the current host transmit buffer address (DMACHTBAR). */
uint32_t eth_dma_curr_tx_buf_get(void);
/** @brief Return the current host receive buffer address (DMACHRBAR). */
uint32_t eth_dma_curr_rx_buf_get(void);
/** @brief Issue a transmit poll demand to resume suspended DMA Tx (DMATPDR = 0). */
void     eth_dma_tx_resume(void);
/** @brief Issue a receive poll demand to resume suspended DMA Rx (DMARPDR = 0). */
void     eth_dma_rx_resume(void);
/** @brief Set the receive status watchdog timer count (DMARSWTR[7:0]). */
void     eth_dma_rx_watchdog_set(uint8_t value);

/* Power Management (PMT) */
/** @brief Reset the Remote Wake-Up Frame Filter Register pointer (MACPMTCSR.WFFRPR). */
void     eth_pmt_wuffr_reset(void);
/** @brief Write 8 consecutive 32-bit words into the Wake-Up Frame Filter register. */
void     eth_pmt_wuffr_set(const uint32_t *buffer);
/** @brief Enable Global Unicast wake-up detection (MACPMTCSR.GU). */
void     eth_pmt_global_unicast_enable(void);
/** @brief Disable Global Unicast wake-up detection (MACPMTCSR.GU). */
void     eth_pmt_global_unicast_disable(void);
/** @brief Check whether a PMT status flag is set (MACPMTCSR). */
bool     eth_pmt_flag_get(eth_pmt_flag_mask_t flag);
/** @brief Enable Wake-Up Frame detection (MACPMTCSR.WFE). */
void     eth_pmt_wakeup_frame_enable(void);
/** @brief Disable Wake-Up Frame detection (MACPMTCSR.WFE). */
void     eth_pmt_wakeup_frame_disable(void);
/** @brief Enable Magic Packet detection (MACPMTCSR.MPE). */
void     eth_pmt_magic_packet_enable(void);
/** @brief Disable Magic Packet detection (MACPMTCSR.MPE). */
void     eth_pmt_magic_packet_disable(void);
/** @brief Enter MAC Power-Down mode (MACPMTCSR.PD). */
void     eth_pmt_power_down_enable(void);
/** @brief Exit MAC Power-Down mode (MACPMTCSR.PD). */
void     eth_pmt_power_down_disable(void);

/* MAC Management Counters (MMC) */
/** @brief Preset MMC counters to almost-full values (MMCCR.MCFHP | MCP). */
void     eth_mmc_counter_preset_full(void);
/** @brief Preset MMC counters to almost-half values (MMCCR.MCP). */
void     eth_mmc_counter_preset_half(void);
/** @brief Freeze MMC counter updates (MMCCR.MCF). */
void     eth_mmc_counter_freeze_enable(void);
/** @brief Unfreeze MMC counter updates (MMCCR.MCF). */
void     eth_mmc_counter_freeze_disable(void);
/** @brief Enable MMC counter reset-on-read (MMCCR.ROR). */
void     eth_mmc_reset_on_read_enable(void);
/** @brief Disable MMC counter reset-on-read (MMCCR.ROR). */
void     eth_mmc_reset_on_read_disable(void);
/** @brief Enable MMC counter rollover (clears MMCCR.CSR). */
void     eth_mmc_counter_rollover_enable(void);
/** @brief Disable MMC counter rollover (sets MMCCR.CSR). */
void     eth_mmc_counter_rollover_disable(void);
/** @brief Reset all MMC counters to zero (MMCCR.CR). */
void     eth_mmc_counters_reset(void);
/** @brief Enable selected MMC interrupt (clears mask bit in MMCRIMR/MMCTIMR). */
void     eth_mmc_it_enable(eth_mmc_it_mask_t it);
/** @brief Disable selected MMC interrupt (sets mask bit in MMCRIMR/MMCTIMR). */
void     eth_mmc_it_disable(eth_mmc_it_mask_t it);
/** @brief Check whether a selected MMC interrupt is enabled and pending. */
bool     eth_mmc_it_flag_get(eth_mmc_it_mask_t it);
/** @brief Read an MMC counter/status register selected by eth_mmc_reg_t. */
uint32_t eth_mmc_reg_get(eth_mmc_reg_t reg);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_ETH_H */
