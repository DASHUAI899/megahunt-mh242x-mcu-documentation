/**
 * @file    mh242x_can.c
 * @brief   CAN and CAN FD controller driver implementation for MH242x series MCUs.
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

#include "mh242x_can.h"
#include "mh242x_rcc.h"

#define CAN_BTR_MODE_POS        (30U)
#define CAN_BTR_MODE_MASK       (0x3UL << CAN_BTR_MODE_POS)
#define CAN_BTR_SJW_POS         (24U)
#define CAN_BTR_SJW_MASK        (0x3UL << CAN_BTR_SJW_POS)
#define CAN_BTR_TS2_POS         (20U)
#define CAN_BTR_TS2_MASK        (0x7UL << CAN_BTR_TS2_POS)
#define CAN_BTR_TS1_POS         (16U)
#define CAN_BTR_TS1_MASK        (0xFUL << CAN_BTR_TS1_POS)
#define CAN_BTR_BRP_POS         (0U)
#define CAN_BTR_BRP_MASK        (0x3FFUL << CAN_BTR_BRP_POS)

#define CAN_FDTDC_TDCF_POS      (0U)
#define CAN_FDTDC_TDCF_MASK     (0x7FUL << CAN_FDTDC_TDCF_POS)
#define CAN_FDTDC_TDCO_POS      (8U)
#define CAN_FDTDC_TDCO_MASK     (0x7FUL << CAN_FDTDC_TDCO_POS)

#define CAN_IR_STID_POS         (21U)
#define CAN_IR_STID_MASK        (0x7FFUL << CAN_IR_STID_POS)
#define CAN_IR_EXID_POS         (3U)
#define CAN_IR_EXID_MASK        (0x1FFFFFFFUL << CAN_IR_EXID_POS)

#define CAN_DTR_DLC_POS         (0U)
#define CAN_DTR_DLC_MASK        (0xFUL << CAN_DTR_DLC_POS)
#define CAN_DTR_ESI_POS         (4U)
#define CAN_DTR_ESI_MASK        (1UL << CAN_DTR_ESI_POS)
#define CAN_DTR_BRS_POS         (5U)
#define CAN_DTR_BRS_MASK        (1UL << CAN_DTR_BRS_POS)
#define CAN_DTR_FDF_POS         (7U)
#define CAN_DTR_FDF_MASK        (1UL << CAN_DTR_FDF_POS)
#define CAN_DTR_FMI_POS         (8U)
#define CAN_DTR_FMI_MASK        (0xFFUL << CAN_DTR_FMI_POS)
#define CAN_FILTER_HI_POS       (16U)
#define CAN_FILTER_BANK_MAX     (28U)

#define CAN_MCR_INRQ_MASK   MH_BIT(0U)
#define CAN_MCR_SLEEP_MASK  MH_BIT(1U)
#define CAN_MCR_TXFP_MASK   MH_BIT(2U)
#define CAN_MCR_RFLM_MASK   MH_BIT(3U)
#define CAN_MCR_NART_MASK   MH_BIT(4U)
#define CAN_MCR_AWUM_MASK   MH_BIT(5U)
#define CAN_MCR_ABOM_MASK   MH_BIT(6U)
#define CAN_MCR_TTCM_MASK   MH_BIT(7U)

#define CAN_MSR_INAK_MASK   MH_BIT(0U)
#define CAN_MSR_SLAK_MASK   MH_BIT(1U)
#define CAN_MSR_TXM_MASK    MH_BIT(8U)
#define CAN_MSR_RXM_MASK    MH_BIT(9U)

#define CAN_TSR_RQCP0_MASK  MH_BIT(0U)
#define CAN_TSR_TXOK0_MASK  MH_BIT(1U)
#define CAN_TSR_RQCP1_MASK  MH_BIT(8U)
#define CAN_TSR_TXOK1_MASK  MH_BIT(9U)
#define CAN_TSR_RQCP2_MASK  MH_BIT(16U)
#define CAN_TSR_TXOK2_MASK  MH_BIT(17U)
#define CAN_TSR_TME0_MASK   MH_BIT(26U)
#define CAN_TSR_TME1_MASK   MH_BIT(27U)
#define CAN_TSR_TME2_MASK   MH_BIT(28U)

#define CAN_RFXR_FMP_MASK   (0x03UL)
#define CAN_RFXR_FULL_MASK  MH_BIT(3U)
#define CAN_RFXR_FOVR_MASK  MH_BIT(4U)
#define CAN_MSR_ERRI_MASK   MH_BIT(2U)
#define CAN_MSR_WKUI_MASK   MH_BIT(3U)
#define CAN_MSR_SLAKI_MASK  MH_BIT(4U)
#define CAN_RFXR_RFOM_MASK  MH_BIT(5U)

#define CAN_FDCTL_FDEN_MASK  MH_BIT(0U)
#define CAN_FDCTL_PRED_MASK  MH_BIT(2U)
#define CAN_FDCTL_TDCEN_MASK MH_BIT(4U)

#define CAN_TIR_TXRQ_MASK   MH_BIT(0U)
#define CAN_FMR_FINIT_MASK  MH_BIT(0U)

#define CAN_INAK_LIMIT      (0x00010000UL)

static const uint8_t s_fd_dlc_len[7] = { 12U, 16U, 20U, 24U, 32U, 48U, 64U };

static bool can_enter_init_mode(can_reg_t *can)
{
    uint32_t wait = 0UL;

    MH_REG_CLR(can->mcr, CAN_MCR_SLEEP_MASK);
    MH_REG_SET(can->mcr, CAN_MCR_INRQ_MASK);

    while (((can->msr & CAN_MSR_INAK_MASK) == 0UL) && (wait < CAN_INAK_LIMIT)) {
        wait++;
    }
    return (can->msr & CAN_MSR_INAK_MASK) != 0UL;
}

static bool can_leave_init_mode(can_reg_t *can)
{
    uint32_t wait = 0UL;

    MH_REG_CLR(can->mcr, CAN_MCR_INRQ_MASK);

    while (((can->msr & CAN_MSR_INAK_MASK) != 0UL) && (wait < CAN_INAK_LIMIT)) {
        wait++;
    }
    return (can->msr & CAN_MSR_INAK_MASK) == 0UL;
}

void can_deinit(can_reg_t *can)
{
    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if (can == CAN1) {
        rcc_apb1_reset_enable(RCC_APB1_CAN1);
        rcc_apb1_reset_disable(RCC_APB1_CAN1);
    } else if (can == CAN2) {
        rcc_apb1_reset_enable(RCC_APB1_CAN2);
        rcc_apb1_reset_disable(RCC_APB1_CAN2);
    }
}

void can_cfg_default(can_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    cfg->prescaler = 12U;
    cfg->mode      = CAN_MODE_NORMAL;
    cfg->sjw       = CAN_SJW_1TQ;
    cfg->bs1       = CAN_BS1_15TQ;
    cfg->bs2       = CAN_BS2_4TQ;
    cfg->ttcm      = false;
    cfg->abom      = false;
    cfg->awum      = false;
    cfg->nart      = false;
    cfg->rflm      = false;
    cfg->txfp      = false;
}

mh_status_t can_init(can_reg_t *can, const can_cfg_t *cfg)
{
    uint32_t mcr_bits = 0UL;

    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if ((can == NULL) || (cfg == NULL) || (cfg->prescaler == 0U)) {
        return MH_ERR_PARAM;
    }

    if (!can_enter_init_mode(can)) {
        return MH_ERR_TIMEOUT;
    }

    if (cfg->ttcm) {
        mcr_bits |= CAN_MCR_TTCM_MASK;
    }
    if (cfg->abom) {
        mcr_bits |= CAN_MCR_ABOM_MASK;
    }
    if (cfg->awum) {
        mcr_bits |= CAN_MCR_AWUM_MASK;
    }
    if (cfg->nart) {
        mcr_bits |= CAN_MCR_NART_MASK;
    }
    if (cfg->rflm) {
        mcr_bits |= CAN_MCR_RFLM_MASK;
    }
    if (cfg->txfp) {
        mcr_bits |= CAN_MCR_TXFP_MASK;
    }

    MH_REG_MOD(can->mcr,
               CAN_MCR_TTCM_MASK | CAN_MCR_ABOM_MASK | CAN_MCR_AWUM_MASK | CAN_MCR_NART_MASK |
                   CAN_MCR_RFLM_MASK | CAN_MCR_TXFP_MASK,
               mcr_bits);

    can->btr = MH_FIELD_PREP(CAN_BTR_MODE_MASK, CAN_BTR_MODE_POS, cfg->mode) |
               MH_FIELD_PREP(CAN_BTR_SJW_MASK, CAN_BTR_SJW_POS, cfg->sjw) |
               MH_FIELD_PREP(CAN_BTR_TS2_MASK, CAN_BTR_TS2_POS, cfg->bs2) |
               MH_FIELD_PREP(CAN_BTR_TS1_MASK, CAN_BTR_TS1_POS, cfg->bs1) |
               MH_FIELD_PREP(CAN_BTR_BRP_MASK, CAN_BTR_BRP_POS, cfg->prescaler - 1U);

    return can_leave_init_mode(can) ? MH_OK : MH_ERR_TIMEOUT;
}

void can_fd_cfg_default(can_fd_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    cfg->fd_enable      = true;
    cfg->pred_enable    = false;
    cfg->tdc_enable     = false;
    cfg->iso_mode       = CAN_FD_ISO;
    cfg->esi_mode       = CAN_FD_ESI_BY_NODE;
    cfg->tdc_mode       = CAN_FD_TDC_OFFSET;
    cfg->tdc_filter     = 0U;
    cfg->tdc_offset     = 0U;
    cfg->data_sjw       = CAN_SJW_1TQ;
    cfg->data_bs1       = CAN_BS1_11TQ;
    cfg->data_bs2       = CAN_BS2_3TQ;
    cfg->data_prescaler = 4U;
}

mh_status_t can_fd_init(can_reg_t *can, const can_fd_cfg_t *cfg)
{
    uint32_t fdctl;

    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if ((can == NULL) || (cfg == NULL) || (cfg->data_prescaler == 0U)) {
        return MH_ERR_PARAM;
    }

    if (!can_enter_init_mode(can)) {
        return MH_ERR_TIMEOUT;
    }

    can->dbtr = MH_FIELD_PREP(CAN_BTR_SJW_MASK, CAN_BTR_SJW_POS, cfg->data_sjw) |
                MH_FIELD_PREP(CAN_BTR_TS2_MASK, CAN_BTR_TS2_POS, cfg->data_bs2) |
                MH_FIELD_PREP(CAN_BTR_TS1_MASK, CAN_BTR_TS1_POS, cfg->data_bs1) |
                MH_FIELD_PREP(CAN_BTR_BRP_MASK, CAN_BTR_BRP_POS, cfg->data_prescaler - 1U);

    fdctl = cfg->iso_mode | cfg->esi_mode;
    if (!cfg->pred_enable) {
        fdctl |= CAN_FDCTL_PRED_MASK;
    }
    if (cfg->tdc_enable) {
        fdctl |= CAN_FDCTL_TDCEN_MASK | cfg->tdc_mode;
        can->fdtdc = MH_FIELD_PREP(CAN_FDTDC_TDCF_MASK, CAN_FDTDC_TDCF_POS, cfg->tdc_filter) |
                     MH_FIELD_PREP(CAN_FDTDC_TDCO_MASK, CAN_FDTDC_TDCO_POS, cfg->tdc_offset);
    }
    if (cfg->fd_enable) {
        fdctl |= CAN_FDCTL_FDEN_MASK;
    }
    can->fdctl = fdctl;

    return can_leave_init_mode(can) ? MH_OK : MH_ERR_TIMEOUT;
}

void can_filter_cfg_default(can_filter_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    cfg->bank      = 0U;
    cfg->mode      = CAN_FILTER_MODE_MASK;
    cfg->scale     = CAN_FILTER_SCALE_32B;
    cfg->fifo      = CAN_FIFO_0;
    cfg->id_high   = 0U;
    cfg->id_low    = 0U;
    cfg->mask_high = 0U;
    cfg->mask_low  = 0U;
    cfg->enable    = true;
}

void can_filter_init(const can_filter_cfg_t *cfg)
{
    uint32_t bit;

    MH_ASSERT(cfg != NULL);
    MH_ASSERT(cfg->bank < CAN_FILTER_BANK_MAX);
    if ((cfg == NULL) || (cfg->bank >= CAN_FILTER_BANK_MAX)) {
        return;
    }

    bit = MH_BIT(cfg->bank);

    MH_REG_SET(CAN1->fmr, CAN_FMR_FINIT_MASK);
    MH_REG_CLR(CAN1->fa1r, bit);

    if (cfg->scale == CAN_FILTER_SCALE_16B) {
        MH_REG_CLR(CAN1->fs1r, bit);
        CAN1->filter[cfg->bank].fr1 = ((uint32_t)cfg->mask_low << CAN_FILTER_HI_POS) | cfg->id_low;
        CAN1->filter[cfg->bank].fr2 = ((uint32_t)cfg->mask_high << CAN_FILTER_HI_POS) | cfg->id_high;
    } else {
        MH_REG_SET(CAN1->fs1r, bit);
        CAN1->filter[cfg->bank].fr1 = ((uint32_t)cfg->id_high << CAN_FILTER_HI_POS) | cfg->id_low;
        CAN1->filter[cfg->bank].fr2 = ((uint32_t)cfg->mask_high << CAN_FILTER_HI_POS) | cfg->mask_low;
    }

    if (cfg->mode == CAN_FILTER_MODE_MASK) {
        MH_REG_CLR(CAN1->fm1r, bit);
    } else {
        MH_REG_SET(CAN1->fm1r, bit);
    }

    if (cfg->fifo == CAN_FIFO_0) {
        MH_REG_CLR(CAN1->ffa1r, bit);
    } else {
        MH_REG_SET(CAN1->ffa1r, bit);
    }

    if (cfg->enable) {
        MH_REG_SET(CAN1->fa1r, bit);
    }

    MH_REG_CLR(CAN1->fmr, CAN_FMR_FINIT_MASK);
}

static uint8_t can_encode_fd_dlc(uint8_t len)
{
    uint8_t i;

    if (len <= 8U) {
        return len;
    }
    for (i = 0U; i < 7U; i++) {
        if (len == s_fd_dlc_len[i]) {
            return (uint8_t)(9U + i);
        }
    }
    return 8U;
}

/* Dummy STD ID (DLC=0) sent before real frame when TXM==0 && RXM==0 (requires MCR.TXFP=1).
 * Both CAN_TX_DUMMY_ID and (CAN_TX_DUMMY_ID & 0x3FF) MUST be confirmed unused on the bus. */
#ifndef CAN_TX_DUMMY_ID
#define CAN_TX_DUMMY_ID     (0x7FFUL)
#endif

uint8_t can_transmit(can_reg_t *can, const can_tx_msg_t *msg)
{
    uint8_t mbox;

    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if ((can == NULL) || (msg == NULL)) {
        return CAN_TX_NO_MAILBOX;
    }

    if ((can->tsr & CAN_TSR_TME0_MASK) != 0UL) {
        mbox = 0U;
    } else if ((can->tsr & CAN_TSR_TME1_MASK) != 0UL) {
        mbox = 1U;
    } else if ((can->tsr & CAN_TSR_TME2_MASK) != 0UL) {
        mbox = 2U;
    } else {
        return CAN_TX_NO_MAILBOX;
    }

    can->tx_mb[mbox].tir &= CAN_TIR_TXRQ_MASK;
    if (msg->ide == CAN_ID_STD) {
        can->tx_mb[mbox].tir |= MH_FIELD_PREP(CAN_IR_STID_MASK, CAN_IR_STID_POS, msg->std_id) | msg->rtr;
    } else {
        can->tx_mb[mbox].tir |= MH_FIELD_PREP(CAN_IR_EXID_MASK, CAN_IR_EXID_POS, msg->ext_id) | msg->ide | msg->rtr;
    }

    if ((msg->fd_flag != 0U) && ((can->fdctl & CAN_FDCTL_FDEN_MASK) != 0UL)) {
        uint32_t tdtr  = can_encode_fd_dlc(msg->dlc);
        uint32_t words = (msg->dlc == 0U) ? 1UL : (((uint32_t)msg->dlc + 3UL) / 4UL);
        uint32_t i;

        tdtr |= MH_FIELD_PREP(CAN_DTR_ESI_MASK, CAN_DTR_ESI_POS, msg->fd_esi) |
                MH_FIELD_PREP(CAN_DTR_BRS_MASK, CAN_DTR_BRS_POS, msg->fd_brs) |
                MH_FIELD_PREP(CAN_DTR_FDF_MASK, CAN_DTR_FDF_POS, msg->fd_flag);
        can->tx_mb[mbox].tdtr = tdtr;

        for (i = 0UL; i < words; i++) {
            uint32_t w = ((uint32_t)msg->data[i * 4U]) |
                         ((uint32_t)msg->data[i * 4U + 1U] << 8U) |
                         ((uint32_t)msg->data[i * 4U + 2U] << 16U) |
                         ((uint32_t)msg->data[i * 4U + 3U] << 24U);
            can->tx_mb[mbox].tdlr = w;
        }
    } else {
        can->tx_mb[mbox].tdtr = MH_FIELD_PREP(CAN_DTR_DLC_MASK, CAN_DTR_DLC_POS, msg->dlc);
        can->tx_mb[mbox].tdlr = ((uint32_t)msg->data[0]) | ((uint32_t)msg->data[1] << 8U) |
                                ((uint32_t)msg->data[2] << 16U) | ((uint32_t)msg->data[3] << 24U);
        can->tx_mb[mbox].tdhr = ((uint32_t)msg->data[4]) | ((uint32_t)msg->data[5] << 8U) |
                                ((uint32_t)msg->data[6] << 16U) | ((uint32_t)msg->data[7] << 24U);
    }

    /* Check TXM/RXM right before setting TXRQ (skip in loopback modes).
     * - TXM==1 or RXM==1: submit real frame directly.
     * - TXM==0 && RXM==0: prepend shortest dummy frame (DLC=0) into another empty mailbox
     *   back-to-back before real frame (requires MCR.TXFP=1). */
    if ((can->btr & CAN_BTR_MODE_MASK) == 0UL) {
        uint32_t primask = __get_PRIMASK();
        __disable_irq();

        if ((can->msr & (CAN_MSR_TXM_MASK | CAN_MSR_RXM_MASK)) != 0UL) {
            can->tx_mb[mbox].tir |= CAN_TIR_TXRQ_MASK;
        } else {
            uint8_t dummy_mb = CAN_TX_NO_MAILBOX;

            if ((mbox != 0U) && ((can->tsr & CAN_TSR_TME0_MASK) != 0UL)) {
                dummy_mb = 0U;
            } else if ((mbox != 1U) && ((can->tsr & CAN_TSR_TME1_MASK) != 0UL)) {
                dummy_mb = 1U;
            } else if ((mbox != 2U) && ((can->tsr & CAN_TSR_TME2_MASK) != 0UL)) {
                dummy_mb = 2U;
            }

            if (dummy_mb != CAN_TX_NO_MAILBOX) {
                can->tx_mb[dummy_mb].tir  = MH_FIELD_PREP(CAN_IR_STID_MASK, CAN_IR_STID_POS, CAN_TX_DUMMY_ID);
                can->tx_mb[dummy_mb].tdtr = 0UL;
                can->tx_mb[dummy_mb].tir |= CAN_TIR_TXRQ_MASK;
            }
            can->tx_mb[mbox].tir |= CAN_TIR_TXRQ_MASK;
        }

        if (primask == 0UL) {
            __enable_irq();
        }
    } else {
        can->tx_mb[mbox].tir |= CAN_TIR_TXRQ_MASK;
    }
    return mbox;
}

can_tx_status_t can_transmit_status(const can_reg_t *can, uint8_t mailbox)
{
    uint32_t tsr;
    uint32_t rqcp_mask;
    uint32_t txok_mask;
    uint32_t tme_mask;

    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if ((can == NULL) || (mailbox > 2U)) {
        return CAN_TX_FAILED;
    }

    tsr = can->tsr;
    if (mailbox == 0U) {
        rqcp_mask = CAN_TSR_RQCP0_MASK;
        txok_mask = CAN_TSR_TXOK0_MASK;
        tme_mask  = CAN_TSR_TME0_MASK;
    } else if (mailbox == 1U) {
        rqcp_mask = CAN_TSR_RQCP1_MASK;
        txok_mask = CAN_TSR_TXOK1_MASK;
        tme_mask  = CAN_TSR_TME1_MASK;
    } else {
        rqcp_mask = CAN_TSR_RQCP2_MASK;
        txok_mask = CAN_TSR_TXOK2_MASK;
        tme_mask  = CAN_TSR_TME2_MASK;
    }

    if ((tsr & (rqcp_mask | txok_mask | tme_mask)) == (rqcp_mask | txok_mask | tme_mask)) {
        return CAN_TX_OK;
    }
    if ((tsr & (rqcp_mask | tme_mask)) == (rqcp_mask | tme_mask)) {
        return CAN_TX_FAILED;
    }
    return CAN_TX_PENDING;
}

void can_receive(can_reg_t *can, can_fifo_t fifo, can_rx_msg_t *msg)
{
    uint32_t rir;
    uint32_t rdtr;
    uint32_t fidx = (uint32_t)fifo;

    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if ((can == NULL) || (msg == NULL) || (fidx > 1U)) {
        return;
    }

    rir  = can->rx_fifo[fidx].rir;
    rdtr = can->rx_fifo[fidx].rdtr;

    msg->ide = (uint8_t)(rir & CAN_ID_EXT);
    if (msg->ide == CAN_ID_STD) {
        msg->std_id = MH_FIELD_GET(CAN_IR_STID_MASK, CAN_IR_STID_POS, rir);
        msg->ext_id = 0UL;
    } else {
        msg->std_id = 0UL;
        msg->ext_id = MH_FIELD_GET(CAN_IR_EXID_MASK, CAN_IR_EXID_POS, rir);
    }

    msg->rtr     = (uint8_t)(rir & CAN_RTR_REMOTE);
    msg->fmi     = (uint8_t)MH_FIELD_GET(CAN_DTR_FMI_MASK, CAN_DTR_FMI_POS, rdtr);
    msg->fd_flag = (uint8_t)MH_FIELD_GET(CAN_DTR_FDF_MASK, CAN_DTR_FDF_POS, rdtr);

    if ((can->fdctl & CAN_FDCTL_FDEN_MASK) != 0UL) {
        uint8_t  dlc_code = (uint8_t)MH_FIELD_GET(CAN_DTR_DLC_MASK, CAN_DTR_DLC_POS, rdtr);
        uint32_t words;
        uint32_t i;

        msg->dlc    = (dlc_code <= 8U) ? dlc_code : s_fd_dlc_len[dlc_code - 9U];
        msg->fd_brs = (uint8_t)MH_FIELD_GET(CAN_DTR_BRS_MASK, CAN_DTR_BRS_POS, rdtr);
        msg->fd_esi = (uint8_t)MH_FIELD_GET(CAN_DTR_ESI_MASK, CAN_DTR_ESI_POS, rdtr);

        words = (msg->dlc == 0U) ? 1UL : (((uint32_t)msg->dlc + 3UL) / 4UL);
        for (i = 0UL; i < words; i++) {
            uint32_t w          = can->rx_fifo[fifo].rdlr;
            msg->data[i * 4U]   = (uint8_t)(w & 0xFFUL);
            msg->data[i * 4U + 1U] = (uint8_t)((w >> 8U) & 0xFFUL);
            msg->data[i * 4U + 2U] = (uint8_t)((w >> 16U) & 0xFFUL);
            msg->data[i * 4U + 3U] = (uint8_t)((w >> 24U) & 0xFFUL);
        }
    } else {
        uint32_t rdlr = can->rx_fifo[fifo].rdlr;
        uint32_t rdhr = can->rx_fifo[fifo].rdhr;

        msg->dlc     = (uint8_t)(rdtr & 0x0FUL);
        msg->fd_brs  = 0U;
        msg->fd_esi  = 0U;
        msg->data[0] = (uint8_t)(rdlr & 0xFFUL);
        msg->data[1] = (uint8_t)((rdlr >> 8U) & 0xFFUL);
        msg->data[2] = (uint8_t)((rdlr >> 16U) & 0xFFUL);
        msg->data[3] = (uint8_t)((rdlr >> 24U) & 0xFFUL);
        msg->data[4] = (uint8_t)(rdhr & 0xFFUL);
        msg->data[5] = (uint8_t)((rdhr >> 8U) & 0xFFUL);
        msg->data[6] = (uint8_t)((rdhr >> 16U) & 0xFFUL);
        msg->data[7] = (uint8_t)((rdhr >> 24U) & 0xFFUL);
    }

    if (fifo == CAN_FIFO_0) {
        can->rf0r = CAN_RFXR_RFOM_MASK;
    } else {
        can->rf1r = CAN_RFXR_RFOM_MASK;
    }
}

uint8_t can_rx_pending_get(const can_reg_t *can, can_fifo_t fifo)
{
    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if (can == NULL) {
        return 0U;
    }
    if (fifo == CAN_FIFO_0) {
        return (uint8_t)(can->rf0r & CAN_RFXR_FMP_MASK);
    }
    return (uint8_t)(can->rf1r & CAN_RFXR_FMP_MASK);
}

void can_it_enable(can_reg_t *can, can_it_mask_t it)
{
    MH_ASSERT(CAN_INSTANCE_VALID(can));
    MH_REG_SET(can->ier, it);
}

void can_it_disable(can_reg_t *can, can_it_mask_t it)
{
    MH_ASSERT(CAN_INSTANCE_VALID(can));
    MH_REG_CLR(can->ier, it);
}

#define CAN_TSR_ABRQ0_MASK   MH_BIT(7U)
#define CAN_TSR_MAILBOX_STEP (8U)
#define CAN_ESR_EWGF_MASK    MH_BIT(0U)
#define CAN_ESR_EPVF_MASK    MH_BIT(1U)
#define CAN_ESR_BOFF_MASK    MH_BIT(2U)
#define CAN_ESR_LEC_POS      (4U)
#define CAN_ESR_LEC_MASK     (0x07UL << CAN_ESR_LEC_POS)
#define CAN_ESR_TEC_POS      (16U)
#define CAN_ESR_REC_POS      (24U)

mh_status_t can_transmit_cancel(can_reg_t *can, uint8_t mailbox)
{
    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if ((can == NULL) || (mailbox > 2U)) {
        return MH_ERR_PARAM;
    }

    can->tsr = CAN_TSR_ABRQ0_MASK << (mailbox * CAN_TSR_MAILBOX_STEP);
    return MH_OK;
}

mh_status_t can_transmit_status_clear(can_reg_t *can, uint8_t mailbox)
{
    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if ((can == NULL) || (mailbox > 2U)) {
        return MH_ERR_PARAM;
    }

    can->tsr = CAN_TSR_RQCP0_MASK << (mailbox * CAN_TSR_MAILBOX_STEP);
    return MH_OK;
}

static mh_status_t can_sleep_config(can_reg_t *can, bool sleep)
{
    uint32_t target = sleep ? CAN_MSR_SLAK_MASK : 0UL;
    uint32_t count = 0UL;

    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if (can == NULL) {
        return MH_ERR_PARAM;
    }
    if (sleep && ((can->mcr & CAN_MCR_INRQ_MASK) != 0UL)) {
        return MH_ERR_BUSY;
    }

    MH_REG_MOD(can->mcr, CAN_MCR_SLEEP_MASK, sleep ? CAN_MCR_SLEEP_MASK : 0UL);
    while (((can->msr & CAN_MSR_SLAK_MASK) != target) && (count < CAN_INAK_LIMIT)) {
        count++;
    }
    return ((can->msr & CAN_MSR_SLAK_MASK) == target) ? MH_OK : MH_ERR_TIMEOUT;
}

mh_status_t can_init_mode_enter(can_reg_t *can)
{
    mh_status_t status = can_sleep_config(can, false);

    if (status != MH_OK) {
        return status;
    }
    return can_enter_init_mode(can) ? MH_OK : MH_ERR_TIMEOUT;
}

mh_status_t can_init_mode_exit(can_reg_t *can)
{
    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if (can == NULL) {
        return MH_ERR_PARAM;
    }
    if ((can->mcr & CAN_MCR_SLEEP_MASK) != 0UL) {
        return MH_ERR_BUSY;
    }

    return can_leave_init_mode(can) ? MH_OK : MH_ERR_TIMEOUT;
}

mh_status_t can_sleep_enter(can_reg_t *can)
{
    return can_sleep_config(can, true);
}

mh_status_t can_sleep_exit(can_reg_t *can)
{
    return can_sleep_config(can, false);
}

mh_status_t can_error_status_get(const can_reg_t *can, can_error_status_t *status)
{
    uint32_t esr;

    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if ((can == NULL) || (status == NULL)) {
        return MH_ERR_PARAM;
    }

    esr = can->esr;
    status->last_error_code = (uint8_t)MH_FIELD_GET(CAN_ESR_LEC_MASK, CAN_ESR_LEC_POS, esr);
    status->tx_error_count = (uint8_t)(esr >> CAN_ESR_TEC_POS);
    status->rx_error_count = (uint8_t)(esr >> CAN_ESR_REC_POS);
    status->error_warning = (esr & CAN_ESR_EWGF_MASK) != 0UL;
    status->error_passive = (esr & CAN_ESR_EPVF_MASK) != 0UL;
    status->bus_off = (esr & CAN_ESR_BOFF_MASK) != 0UL;
    return MH_OK;
}

#define CAN_IT_ERROR_CAUSES (CAN_IT_EWG | CAN_IT_EPV | CAN_IT_BOF | CAN_IT_LEC)
#define CAN_TSR_RQCP_ALL (CAN_TSR_RQCP0_MASK | CAN_TSR_RQCP1_MASK | CAN_TSR_RQCP2_MASK)

static uint32_t can_rx_fifo_interrupts(uint32_t status)
{
    return (((status & CAN_RFXR_FMP_MASK) != 0UL) ? CAN_IT_FMP0 : 0UL) |
           (((status & CAN_RFXR_FULL_MASK) != 0UL) ? CAN_IT_FF0 : 0UL) |
           (((status & CAN_RFXR_FOVR_MASK) != 0UL) ? CAN_IT_FOV0 : 0UL);
}

can_it_mask_t can_rx_fifo_flags_get(const can_reg_t *can, can_fifo_t fifo)
{
    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if (can == NULL) {
        return 0UL;
    }
    if (fifo == CAN_FIFO_0) {
        return can_rx_fifo_interrupts(can->rf0r) & (CAN_IT_FF0 | CAN_IT_FOV0);
    }
    if (fifo == CAN_FIFO_1) {
        return (can_rx_fifo_interrupts(can->rf1r) << 3U) & (CAN_IT_FF1 | CAN_IT_FOV1);
    }
    return 0UL;
}

static uint32_t can_msr_flags(uint32_t msr)
{
    return (((msr & CAN_MSR_ERRI_MASK) != 0UL) ? CAN_IT_ERR : 0UL) |
           (((msr & CAN_MSR_WKUI_MASK) != 0UL) ? CAN_IT_WKU : 0UL) |
           (((msr & CAN_MSR_SLAKI_MASK) != 0UL) ? CAN_IT_SLK : 0UL);
}

bool can_it_flag_get(const can_reg_t *can, can_it_mask_t it)
{
    uint32_t enabled;
    uint32_t pending;
    uint32_t status;
    uint32_t error;
    uint32_t last_error;

    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if (can == NULL) {
        return false;
    }

    enabled = can->ier;
    status = can->msr;
    pending = can_rx_fifo_interrupts(can->rf0r) | (can_rx_fifo_interrupts(can->rf1r) << 3U) |
              can_msr_flags(status);
    if ((can->tsr & CAN_TSR_RQCP_ALL) != 0UL) {
        pending |= CAN_IT_TME;
    }
    if (((status & CAN_MSR_ERRI_MASK) != 0UL) && ((enabled & CAN_IT_ERR) != 0UL)) {
        error = can->esr;
        pending |= (error & (CAN_ESR_EWGF_MASK | CAN_ESR_EPVF_MASK | CAN_ESR_BOFF_MASK)) << 8U;
        last_error = MH_FIELD_GET(CAN_ESR_LEC_MASK, CAN_ESR_LEC_POS, error);
        if ((last_error != 0UL) && (last_error != 7UL)) {
            pending |= CAN_IT_LEC;
        }
    }
    return (pending & it & enabled) != 0UL;
}

void can_it_flag_clear(can_reg_t *can, can_it_mask_t it)
{
    uint32_t master;
    uint32_t rx0;
    uint32_t rx1;

    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if (can == NULL) {
        return;
    }

    master = (((it & (CAN_IT_ERROR_CAUSES | CAN_IT_ERR)) != 0UL) ? CAN_MSR_ERRI_MASK : 0UL) |
             (((it & CAN_IT_WKU) != 0UL) ? CAN_MSR_WKUI_MASK : 0UL) |
             (((it & CAN_IT_SLK) != 0UL) ? CAN_MSR_SLAKI_MASK : 0UL);
    rx0 = (it & (CAN_IT_FF0 | CAN_IT_FOV0)) << 1U;
    rx1 = (it & (CAN_IT_FF1 | CAN_IT_FOV1)) >> 2U;
    if (master != 0UL) {
        can->msr = master;
    }
    if (rx0 != 0UL) {
        can->rf0r = rx0;
    }
    if (rx1 != 0UL) {
        can->rf1r = rx1;
    }
    if ((it & CAN_IT_TME) != 0UL) {
        can->tsr = CAN_TSR_RQCP_ALL;
    }
}

void can_slave_start_bank_set(uint8_t bank)
{
    if ((bank < 1U) || (bank >= CAN_FILTER_BANK_MAX)) {
        return;
    }
    MH_REG_SET(CAN1->fmr, CAN_FMR_FINIT_MASK);
    MH_REG_MOD(CAN1->fmr, (0x3FUL << 8U), MH_FIELD_PREP((0x3FUL << 8U), 8U, bank));
    MH_REG_CLR(CAN1->fmr, CAN_FMR_FINIT_MASK);
}

void can_dbg_freeze_set(can_reg_t *can, bool enable)
{
    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if (can == NULL) {
        return;
    }
    if (enable) {
        MH_REG_SET(can->mcr, MH_BIT(16U));
    } else {
        MH_REG_CLR(can->mcr, MH_BIT(16U));
    }
}

void can_ttcm_set(can_reg_t *can, bool enable)
{
    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if (can == NULL) {
        return;
    }
    if (enable) {
        MH_REG_SET(can->mcr, CAN_MCR_TTCM_MASK);
    } else {
        MH_REG_CLR(can->mcr, CAN_MCR_TTCM_MASK);
    }
}

void can_fifo_release(can_reg_t *can, can_fifo_t fifo)
{
    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if (can == NULL) {
        return;
    }
    if (fifo == CAN_FIFO_0) {
        MH_REG_SET(can->rf0r, CAN_RFXR_RFOM_MASK);
    } else {
        MH_REG_SET(can->rf1r, CAN_RFXR_RFOM_MASK);
    }
}

bool can_flag_get(const can_reg_t *can, can_flag_mask_t flag)
{
    uint32_t mask = flag & 0x000FFFFFUL;

    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if (can == NULL) {
        return false;
    }
    if ((flag & 0x00F00000UL) != 0UL) {
        return (can->esr & mask) != 0UL;
    }
    if ((flag & 0x01000000UL) != 0UL) {
        return (can->msr & mask) != 0UL;
    }
    if ((flag & 0x08000000UL) != 0UL) {
        return (can->tsr & mask) != 0UL;
    }
    if ((flag & 0x02000000UL) != 0UL) {
        return (can->rf0r & mask) != 0UL;
    }
    return (can->rf1r & mask) != 0UL;
}

void can_flag_clear(can_reg_t *can, can_flag_mask_t flag)
{
    uint32_t mask = flag & 0x000FFFFFUL;

    MH_ASSERT(CAN_INSTANCE_VALID(can));
    if (can == NULL) {
        return;
    }
    if (flag == CAN_FLAG_LEC) {
        can->esr = 0UL;
    } else if ((flag & 0x02000000UL) != 0UL) {
        can->rf0r = mask;
    } else if ((flag & 0x04000000UL) != 0UL) {
        can->rf1r = mask;
    } else if ((flag & 0x08000000UL) != 0UL) {
        can->tsr = mask;
    } else {
        can->msr = mask;
    }
}
