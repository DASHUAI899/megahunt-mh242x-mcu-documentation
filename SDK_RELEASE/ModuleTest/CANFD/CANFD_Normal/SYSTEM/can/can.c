/**
 * @file    can.c
 * @brief   CAN / CAN FD board helper implementation.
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

#include <stdio.h>
#include <string.h>
#include "can.h"
#include "bsp_delay.h"
#include "bsp_log.h"

void bsp_can_init(uint8_t sjw, uint8_t bs1, uint8_t bs2, uint16_t prescaler, uint8_t mode)
{
    gpio_cfg_t       gpio_cfg;
    can_cfg_t        can_cfg;
    can_filter_cfg_t flt_cfg;

    rcc_ahb1_clock_enable(RCC_AHB1_GPIOB);
    rcc_apb1_clock_enable(RCC_APB1_CAN1);

    gpio_af_set(GPIOB, GPIO_PIN_8 | GPIO_PIN_9, GPIO_AF9_CAN1);
    gpio_cfg_default(&gpio_cfg);
    gpio_cfg.pins  = GPIO_PIN_8 | GPIO_PIN_9;
    gpio_cfg.mode  = GPIO_MODE_AF;
    gpio_cfg.otype = GPIO_OTYPE_PP;
    gpio_cfg.speed = GPIO_SPEED_FAST;
    gpio_cfg.pull  = GPIO_PULL_UP;
    gpio_init(GPIOB, &gpio_cfg);

    can_cfg_default(&can_cfg);
    can_cfg.mode      = mode;
    can_cfg.sjw       = sjw;
    can_cfg.bs1       = bs1;
    can_cfg.bs2       = bs2;
    can_cfg.prescaler = prescaler;
    can_init(CAN1, &can_cfg);

    can_filter_cfg_default(&flt_cfg);
    flt_cfg.bank   = 0;
    flt_cfg.mode   = CAN_FILTER_MODE_MASK;
    flt_cfg.scale  = CAN_FILTER_SCALE_32B;
    flt_cfg.fifo   = CAN_FIFO_0;
    flt_cfg.enable = true;
    can_filter_init(&flt_cfg);

#if CAN_RX0_INT_ENABLE
    can_it_enable(CAN1, CAN_IT_FMP0);
    nvic_irq_enable(CAN1_RX0_IRQn, 1, 0);
#endif
}

void bsp_canfd_init(can_reg_t *can, bool fd_enable)
{
    can_fd_cfg_t fd_cfg;

    can_fd_cfg_default(&fd_cfg);
    fd_cfg.fd_enable      = fd_enable;
    fd_cfg.data_sjw       = CAN_SJW_1TQ;
    fd_cfg.data_bs1       = CAN_BS1_11TQ;
    fd_cfg.data_bs2       = CAN_BS2_3TQ;
    fd_cfg.data_prescaler = 4;
    can_fd_init(can, &fd_cfg);
}

uint8_t bsp_can_send(can_reg_t *can, uint32_t std_id, uint32_t ext_id, uint8_t ide, uint8_t rtr,
                     uint8_t len, const uint8_t *data, uint8_t fd_flag, uint8_t fd_brs, uint8_t fd_esi)
{
    can_tx_msg_t tx;
    uint8_t      mbox;
    uint32_t     wait = 0;

    memset(&tx, 0, sizeof(tx));
    tx.std_id  = std_id;
    tx.ext_id  = ext_id;
    tx.ide     = ide;
    tx.rtr     = rtr;
    tx.dlc     = len;
    tx.fd_flag = fd_flag;
    tx.fd_brs  = fd_brs;
    tx.fd_esi  = fd_esi;
    if ((data != NULL) && (len > 0)) {
        memcpy(tx.data, data, (len > 64) ? 64 : len);
    }

    mbox = can_transmit(can, &tx);
    if (mbox == CAN_TX_NO_MAILBOX) {
        return 1;
    }
    while ((can_transmit_status(can, mbox) == CAN_TX_PENDING) && (wait < 0xFFFF)) {
        wait++;
    }
    return (can_transmit_status(can, mbox) == CAN_TX_OK) ? 0 : 1;
}

#if CAN_RX0_INT_ENABLE
void CAN1_RX0_IRQHandler(void)
{
    if (can_it_flag_get(CAN1, CAN_IT_FMP0)) {
        can_rx_msg_t rx;
        uint8_t      i;

        can_receive(CAN1, CAN_FIFO_0, &rx);
        bsp_log_info("RX ID=0x%X len=%u fd=%u brs=%u:",
                   (rx.ide == CAN_ID_STD) ? rx.std_id : rx.ext_id,
                   rx.dlc, rx.fd_flag, rx.fd_brs);
        for (i = 0; i < rx.dlc; i++) {
            bsp_log_info(" %02X", rx.data[i]);
        }
        bsp_log_info("\n");
    }
}
#endif
