/**
 * @file    mh242x_can.h
 * @brief   CAN and CAN FD controller driver interface for MH242x series MCUs.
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

#ifndef MH242X_CAN_H
#define MH242X_CAN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Valid CAN peripheral instances */
#define CAN_INSTANCE_VALID(x)    (((x) == CAN1) || ((x) == CAN2))

/**
 * @brief CAN operating mode.
 */
typedef enum {
    CAN_MODE_NORMAL          = 0x00U,
    CAN_MODE_LOOPBACK        = 0x01U,
    CAN_MODE_SILENT          = 0x02U,
    CAN_MODE_SILENT_LOOPBACK = 0x03U
} can_mode_t;

/**
 * @brief CAN resynchronization jump width (1..4 tq).
 */
typedef enum {
    CAN_SJW_1TQ = 0x00U,
    CAN_SJW_2TQ = 0x01U,
    CAN_SJW_3TQ = 0x02U,
    CAN_SJW_4TQ = 0x03U
} can_sjw_t;

/**
 * @brief CAN time segment 1 (1..16 tq).
 */
typedef enum {
    CAN_BS1_1TQ  = 0x00U,
    CAN_BS1_2TQ  = 0x01U,
    CAN_BS1_3TQ  = 0x02U,
    CAN_BS1_4TQ  = 0x03U,
    CAN_BS1_5TQ  = 0x04U,
    CAN_BS1_6TQ  = 0x05U,
    CAN_BS1_7TQ  = 0x06U,
    CAN_BS1_8TQ  = 0x07U,
    CAN_BS1_9TQ  = 0x08U,
    CAN_BS1_10TQ = 0x09U,
    CAN_BS1_11TQ = 0x0AU,
    CAN_BS1_12TQ = 0x0BU,
    CAN_BS1_13TQ = 0x0CU,
    CAN_BS1_14TQ = 0x0DU,
    CAN_BS1_15TQ = 0x0EU,
    CAN_BS1_16TQ = 0x0FU
} can_bs1_t;

/**
 * @brief CAN time segment 2 (1..8 tq).
 */
typedef enum {
    CAN_BS2_1TQ = 0x00U,
    CAN_BS2_2TQ = 0x01U,
    CAN_BS2_3TQ = 0x02U,
    CAN_BS2_4TQ = 0x03U,
    CAN_BS2_5TQ = 0x04U,
    CAN_BS2_6TQ = 0x05U,
    CAN_BS2_7TQ = 0x06U,
    CAN_BS2_8TQ = 0x07U
} can_bs2_t;

/* Frame ID / RTR definitions */
#define CAN_ID_STD               (0x00U)
#define CAN_ID_EXT               (0x04U)
#define CAN_RTR_DATA             (0x00U)
#define CAN_RTR_REMOTE           (0x02U)

/**
 * @brief CAN receive FIFO selector.
 */
typedef enum {
    CAN_FIFO_0 = 0x00U,
    CAN_FIFO_1 = 0x01U
} can_fifo_t;

/**
 * @brief CAN filter operating mode.
 */
typedef enum {
    CAN_FILTER_MODE_MASK = 0x00U,
    CAN_FILTER_MODE_LIST = 0x01U
} can_filter_mode_t;

/**
 * @brief CAN filter scale width.
 */
typedef enum {
    CAN_FILTER_SCALE_16B = 0x00U,
    CAN_FILTER_SCALE_32B = 0x01U
} can_filter_scale_t;

/* CAN FD options (FDCTL register) */
#define CAN_FD_ISO               (0x00000000UL)
#define CAN_FD_NON_ISO           MH_BIT(3U)
#define CAN_FD_TDC_AUTO          (0x00000000UL)
#define CAN_FD_TDC_OFFSET        MH_BIT(5U)
#define CAN_FD_ESI_BY_NODE       (0x00000000UL)
#define CAN_FD_ESI_BY_REG        MH_BIT(6U)

/* Interrupt enable bitmasks (combinable with '|') */
#define CAN_IT_TME               MH_BIT(0U)
#define CAN_IT_FMP0              MH_BIT(1U)
#define CAN_IT_FF0               MH_BIT(2U)
#define CAN_IT_FOV0              MH_BIT(3U)
#define CAN_IT_FMP1              MH_BIT(4U)
#define CAN_IT_FF1               MH_BIT(5U)
#define CAN_IT_FOV1              MH_BIT(6U)
typedef uint32_t can_it_mask_t;

/* Transmit mailbox return value when all mailboxes are full */
#define CAN_TX_NO_MAILBOX        (0x04U)

typedef enum {
    CAN_TX_FAILED  = 0U,
    CAN_TX_OK      = 1U,
    CAN_TX_PENDING = 2U
} can_tx_status_t;

typedef struct {
    uint16_t   prescaler;
    can_mode_t mode;
    can_sjw_t  sjw;
    can_bs1_t  bs1;
    can_bs2_t  bs2;
    bool       ttcm;
    bool       abom;
    bool       awum;
    bool       nart;
    bool       rflm;
    bool       txfp;
} can_cfg_t;

typedef struct {
    bool       fd_enable;
    bool       pred_enable;
    bool       tdc_enable;
    uint32_t   iso_mode;
    uint32_t   esi_mode;
    uint32_t   tdc_mode;
    uint8_t    tdc_filter;
    uint8_t    tdc_offset;
    can_sjw_t  data_sjw;
    can_bs1_t  data_bs1;
    can_bs2_t  data_bs2;
    uint16_t   data_prescaler;
} can_fd_cfg_t;

typedef struct {
    uint8_t            bank;
    can_filter_mode_t  mode;
    can_filter_scale_t scale;
    can_fifo_t         fifo;
    uint16_t           id_high;
    uint16_t           id_low;
    uint16_t           mask_high;
    uint16_t           mask_low;
    bool               enable;
} can_filter_cfg_t;

typedef struct {
    uint32_t std_id;
    uint32_t ext_id;
    uint8_t  ide;
    uint8_t  rtr;
    uint8_t  dlc;
    uint8_t  fd_flag;
    uint8_t  fd_brs;
    uint8_t  fd_esi;
    uint8_t  data[64];
} can_tx_msg_t;

typedef struct {
    uint32_t std_id;
    uint32_t ext_id;
    uint8_t  ide;
    uint8_t  rtr;
    uint8_t  dlc;
    uint8_t  fmi;
    uint8_t  fd_flag;
    uint8_t  fd_brs;
    uint8_t  fd_esi;
    uint8_t  data[64];
} can_rx_msg_t;

/**
 * @brief  Reset CAN peripheral to its default state.
 * @param  can  CAN instance (CAN1 or CAN2).
 */
void            can_deinit(can_reg_t *can);
/**
 * @brief  Fill CAN configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void            can_cfg_default(can_cfg_t *cfg);
/**
 * @brief  Initialize CAN peripheral according to cfg.
 * @param  can  CAN instance (CAN1 or CAN2).
 * @param  cfg  Pointer to the module configuration structure.
 * @retval MH_OK on success, or negative mh_status_t error code.
 */
mh_status_t     can_init(can_reg_t *can, const can_cfg_t *cfg);
/**
 * @brief  Fill CAN configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void            can_fd_cfg_default(can_fd_cfg_t *cfg);
/**
 * @brief  CAN fd init operation.
 * @param  can  CAN instance (CAN1 or CAN2).
 * @param  cfg  Pointer to the module configuration structure.
 * @retval MH_OK on success, or negative mh_status_t error code.
 */
mh_status_t     can_fd_init(can_reg_t *can, const can_fd_cfg_t *cfg);
/**
 * @brief  Fill CAN configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void            can_filter_cfg_default(can_filter_cfg_t *cfg);
/**
 * @brief  CAN filter init operation.
 * @param  cfg  Pointer to the module configuration structure.
 */
void            can_filter_init(const can_filter_cfg_t *cfg);
/**
 * @brief  CAN transmit operation.
 * @param  can  CAN instance (CAN1 or CAN2).
 * @param  msg  Parameter msg.
 * @retval Operation result (uint8_t).
 */
uint8_t         can_transmit(can_reg_t *can, const can_tx_msg_t *msg);
/**
 * @brief  CAN transmit status operation.
 * @param  can  CAN instance (CAN1 or CAN2).
 * @param  mailbox  TX mailbox index (0..2).
 * @retval Operation result (can_tx_status_t).
 */
can_tx_status_t can_transmit_status(const can_reg_t *can, uint8_t mailbox);
/**
 * @brief  CAN receive operation.
 * @param  can  CAN instance (CAN1 or CAN2).
 * @param  fifo  RX FIFO index (CAN_FIFO_0 or CAN_FIFO_1).
 * @param  msg  Parameter msg.
 */
void            can_receive(can_reg_t *can, can_fifo_t fifo, can_rx_msg_t *msg);
/**
 * @brief  Get CAN rx pending.
 * @param  can  CAN instance (see CAN_INSTANCE_VALID).
 * @param  fifo  RX FIFO selector (can_fifo_t: CAN_FIFO_0 or CAN_FIFO_1).
 * @retval Operation result (uint8_t).
 */
uint8_t         can_rx_pending_get(const can_reg_t *can, can_fifo_t fifo);
/**
 * @brief  Enable CAN interrupt sources.
 * @param  can  CAN instance (see CAN_INSTANCE_VALID).
 * @param  it  Interrupt bitmask (can_it_mask_t: bitwise OR of CAN_IT_*).
 */
void            can_it_enable(can_reg_t *can, can_it_mask_t it);
/**
 * @brief  Disable CAN interrupt sources.
 * @param  can  CAN instance (see CAN_INSTANCE_VALID).
 * @param  it  Interrupt bitmask (can_it_mask_t: bitwise OR of CAN_IT_*).
 */
void            can_it_disable(can_reg_t *can, can_it_mask_t it);
/**
 * @brief  Check whether the specified CAN interrupt flag is active.
 * @param  can  CAN instance (see CAN_INSTANCE_VALID).
 * @param  it  Interrupt bitmask (can_it_mask_t: bitwise OR of CAN_IT_*).
 * @retval true if active/set, false otherwise.
 */
bool            can_it_flag_get(const can_reg_t *can, can_it_mask_t it);

typedef struct {
    uint8_t last_error_code;
    uint8_t tx_error_count;
    uint8_t rx_error_count;
    bool error_warning;
    bool error_passive;
    bool bus_off;
} can_error_status_t;

/** @brief Request cancellation of a transmit mailbox (0..2). */
mh_status_t can_transmit_cancel(can_reg_t *can, uint8_t mailbox);
/** @brief Clear the completion status of the specified transmit mailbox (0..2). */
mh_status_t can_transmit_status_clear(can_reg_t *can, uint8_t mailbox);
/** @brief Enter initialization mode after leaving sleep, if needed. */
mh_status_t can_init_mode_enter(can_reg_t *can);
/** @brief Exit initialization mode to normal operation. */
mh_status_t can_init_mode_exit(can_reg_t *can);
/** @brief Request sleep and wait for the hardware acknowledgement. */
mh_status_t can_sleep_enter(can_reg_t *can);
/** @brief Request wakeup and wait for the hardware acknowledgement to clear. */
mh_status_t can_sleep_exit(can_reg_t *can);
/** @brief Take one snapshot of the CAN error counters and state. */
mh_status_t can_error_status_get(const can_reg_t *can, can_error_status_t *status);

#define CAN_IT_EWG   MH_BIT(8U)
#define CAN_IT_EPV   MH_BIT(9U)
#define CAN_IT_BOF   MH_BIT(10U)
#define CAN_IT_LEC   MH_BIT(11U)
#define CAN_IT_ERR   MH_BIT(15U)
#define CAN_IT_WKU   MH_BIT(16U)
#define CAN_IT_SLK   MH_BIT(17U)

/** @brief Get raw FIFO full and overrun flags as CAN_IT_FF0/FOV0 or CAN_IT_FF1/FOV1. */
can_it_mask_t can_rx_fifo_flags_get(const can_reg_t *can, can_fifo_t fifo);
/** @brief Clear selected latched CAN flags without releasing RX FIFO messages.
 *  @param it  CAN_IT_* sources. Use can_transmit_status_clear() to clear one TX mailbox.
 */
void can_it_flag_clear(can_reg_t *can, can_it_mask_t it);

/** @brief Set the start filter bank index for slave CAN2 (1..27). */
void can_slave_start_bank_set(uint8_t bank);

/** @brief Enable or disable CAN freeze during debug halt (MCR.DBF). */
void can_dbg_freeze_set(can_reg_t *can, bool enable);

/** @brief Enable or disable Time Triggered Communication mode (MCR.TTCM). */
void can_ttcm_set(can_reg_t *can, bool enable);

/** @brief Release the output mailbox of the specified receive FIFO. */
void can_fifo_release(can_reg_t *can, can_fifo_t fifo);

/* CAN status flags (encoded with register selector in bits [30:28]) */
#define CAN_FLAG_RQCP0   (0x38000001UL)
#define CAN_FLAG_RQCP1   (0x38000100UL)
#define CAN_FLAG_RQCP2   (0x38010000UL)
#define CAN_FLAG_FMP0    (0x12000003UL)
#define CAN_FLAG_FF0     (0x32000008UL)
#define CAN_FLAG_FOV0    (0x32000010UL)
#define CAN_FLAG_FMP1    (0x14000003UL)
#define CAN_FLAG_FF1     (0x34000008UL)
#define CAN_FLAG_FOV1    (0x34000010UL)
#define CAN_FLAG_WKU     (0x31000008UL)
#define CAN_FLAG_SLAK    (0x31000012UL)
#define CAN_FLAG_EWG     (0x10F00001UL)
#define CAN_FLAG_EPV     (0x10F00002UL)
#define CAN_FLAG_BOF     (0x10F00004UL)
#define CAN_FLAG_LEC     (0x30F00070UL)
typedef uint32_t can_flag_mask_t;

/** @brief Check whether the specified CAN status flag is set. */
bool can_flag_get(const can_reg_t *can, can_flag_mask_t flag);

/** @brief Clear the specified clearable CAN status flag. */
void can_flag_clear(can_reg_t *can, can_flag_mask_t flag);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_CAN_H */
