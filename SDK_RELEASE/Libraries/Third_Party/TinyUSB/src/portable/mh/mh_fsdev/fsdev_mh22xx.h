#ifndef FSDEV_MH22XX_H
#define FSDEV_MH22XX_H

#include "mh22xx.h"

#define FSDEV_REG_BASE 0x40005C00u
#define FSDEV_PMA_BASE 0x40006000u
#define FSDEV_DP_PUUP_EN 0x00000001u
#define CFG_TUD_FSDEV_DOUBLE_BUFFERED_ISO_EP 0

static inline void fsdev_int_enable(uint8_t rhport)
{
    (void)rhport;
    __DSB();
    __ISB();
    NVIC_EnableIRQ(USB_HP_CAN1_TX_IRQn);
    NVIC_EnableIRQ(USB_LP_CAN1_RX0_IRQn);
}

static inline void fsdev_int_disable(uint8_t rhport)
{
    (void)rhport;
    NVIC_DisableIRQ(USB_HP_CAN1_TX_IRQn);
    NVIC_DisableIRQ(USB_LP_CAN1_RX0_IRQn);
}

static inline void fsdev_connect(uint8_t rhport)
{
    (void)rhport;
    FSDEV_REG->DP_PUUP |= FSDEV_DP_PUUP_EN;
}

static inline void fsdev_disconnect(uint8_t rhport)
{
    (void)rhport;
    FSDEV_REG->DP_PUUP &= ~FSDEV_DP_PUUP_EN;
}

#endif
