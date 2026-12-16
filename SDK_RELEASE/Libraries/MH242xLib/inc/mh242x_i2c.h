/**
 * @file    mh242x_i2c.h
 * @brief   Inter-Integrated Circuit (I2C) driver interface for MH242x series MCUs.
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

#ifndef MH242X_I2C_H
#define MH242X_I2C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Valid I2C peripheral instances */
#define I2C_INSTANCE_VALID(x) (((x) == I2C1) || ((x) == I2C2) || ((x) == I2C3))

typedef enum {
    I2C_MODE_I2C        = 0x0000U,
    I2C_MODE_SMBUS_DEV  = 0x0002U,
    I2C_MODE_SMBUS_HOST = 0x000AU
} i2c_mode_t;

typedef enum {
    I2C_DUTY_2    = 0x0000U,
    I2C_DUTY_16_9 = 0x4000U
} i2c_duty_t;

typedef enum {
    I2C_ADDR_7BIT  = 0x4000U,
    I2C_ADDR_10BIT = 0xC000U
} i2c_addr_mode_t;

typedef enum {
    I2C_DIR_TX = 0U,
    I2C_DIR_RX = 1U
} i2c_dir_t;

typedef struct {
    uint32_t        clock_speed;
    i2c_mode_t      mode;
    i2c_duty_t      duty_cycle;
    uint16_t        own_addr1;
    bool            ack_enable;
    i2c_addr_mode_t addr_mode;
} i2c_cfg_t;

/* SR1 flags */
#define I2C_FLAG_SB      (0x10000001UL)
#define I2C_FLAG_ADDR    (0x10000002UL)
#define I2C_FLAG_BTF     (0x10000004UL)
#define I2C_FLAG_STOPF   (0x10000010UL)
#define I2C_FLAG_RXNE    (0x10000040UL)
#define I2C_FLAG_TXE     (0x10000080UL)
#define I2C_FLAG_BERR    (0x10000100UL)
#define I2C_FLAG_ARLO    (0x10000200UL)
#define I2C_FLAG_AF      (0x10000400UL)
typedef uint32_t i2c_flag_mask_t;
#define I2C_FLAG_OVR     (0x10000800UL)

/* SR2 flags */
#define I2C_FLAG_MSL     (0x00010000UL)
#define I2C_FLAG_BUSY    (0x00020000UL)
#define I2C_FLAG_TRA     (0x00040000UL)

/* Combined master events (SR2 << 16 | SR1) */
#define I2C_EVENT_MASTER_MODE_SELECT             (0x00030001UL) /* BUSY | MSL | SB */
#define I2C_EVENT_MASTER_TRANSMITTER_MODE        (0x00070082UL) /* BUSY | MSL | ADDR | TXE | TRA */
#define I2C_EVENT_MASTER_RECEIVER_MODE           (0x00030002UL) /* BUSY | MSL | ADDR */
#define I2C_EVENT_MASTER_BYTE_RECEIVED           (0x00030040UL) /* BUSY | MSL | RXNE */
#define I2C_EVENT_MASTER_BYTE_TRANSMITTING       (0x00070080UL) /* TRA | BUSY | MSL | TXE */
#define I2C_EVENT_MASTER_BYTE_TRANSMITTED        (0x00070084UL) /* TRA | BUSY | MSL | TXE | BTF */
typedef uint32_t i2c_event_mask_t;

/**
 * @brief  Reset I2C peripheral to its default state.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 */
void    i2c_deinit(i2c_reg_t *i2c);
/**
 * @brief  Fill I2C configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void    i2c_cfg_default(i2c_cfg_t *cfg);
/**
 * @brief  Initialize I2C peripheral according to cfg.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 * @param  cfg  Pointer to the module configuration structure.
 */
void    i2c_init(i2c_reg_t *i2c, const i2c_cfg_t *cfg);
/**
 * @brief  Enable I2C peripheral.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 */
void    i2c_enable(i2c_reg_t *i2c);
/**
 * @brief  Disable I2C peripheral.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 */
void    i2c_disable(i2c_reg_t *i2c);
/**
 * @brief  I2C start generate operation.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 */
void    i2c_start_generate(i2c_reg_t *i2c);
/**
 * @brief  I2C stop generate operation.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 */
void    i2c_stop_generate(i2c_reg_t *i2c);
/**
 * @brief  Enable I2C ack.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 */
void    i2c_ack_enable(i2c_reg_t *i2c);
/**
 * @brief  Disable I2C ack.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 */
void    i2c_ack_disable(i2c_reg_t *i2c);
/**
 * @brief  I2C send 7bit addr operation.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 * @param  addr  Target address.
 * @param  dir  Parameter dir.
 */
void    i2c_send_7bit_addr(i2c_reg_t *i2c, uint8_t addr, i2c_dir_t dir);
/**
 * @brief  I2C data send operation.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 * @param  data  Data value to write or transmit.
 */
void    i2c_data_send(i2c_reg_t *i2c, uint8_t data);
/**
 * @brief  I2C data recv operation.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 * @retval Operation result (uint8_t).
 */
uint8_t i2c_data_recv(const i2c_reg_t *i2c);
/**
 * @brief  Check whether the specified I2C status flag is set.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool    i2c_flag_get(const i2c_reg_t *i2c, i2c_flag_mask_t flag);
/**
 * @brief  Clear the specified I2C status flags.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 */
void    i2c_flag_clear(i2c_reg_t *i2c, i2c_flag_mask_t flag);
/**
 * @brief  I2C event check operation.
 * @param  i2c  I2C instance (I2C1 .. I2C3).
 * @param  event  Parameter event.
 * @retval true if active/set, false otherwise.
 */
bool    i2c_event_check(const i2c_reg_t *i2c, i2c_event_mask_t event);

#define I2C_IT_ERROR  MH_BIT(8U)
#define I2C_IT_EVENT  MH_BIT(9U)
#define I2C_IT_BUFFER MH_BIT(10U)
typedef uint16_t i2c_it_mask_t;

/** @brief Enable selected I2C interrupt sources. */
void i2c_it_enable(i2c_reg_t *i2c, i2c_it_mask_t it);
/** @brief Disable selected I2C interrupt sources. */
void i2c_it_disable(i2c_reg_t *i2c, i2c_it_mask_t it);
/** @brief Read a masked interrupt condition using an SR1 I2C_FLAG_* value. */
bool i2c_it_flag_get(const i2c_reg_t *i2c, i2c_flag_mask_t flag);
/** @brief Enable DMA requests. */
void i2c_dma_enable(i2c_reg_t *i2c);
/** @brief Disable DMA requests. */
void i2c_dma_disable(i2c_reg_t *i2c);
/** @brief Select whether the next DMA end-of-transfer marks the last receive transfer. */
void i2c_dma_last_transfer_set(i2c_reg_t *i2c, bool last);
/** @brief Reset the peripheral. Reinitialize it before starting another transfer. */
void i2c_software_reset(i2c_reg_t *i2c);
/** @brief Select NACK position before starting a two-byte master receive. */
void i2c_nack_next_set(i2c_reg_t *i2c, bool next);
/** @brief Read SR1 and SR2 in order. This sequence clears ADDR if it is set. */
i2c_event_mask_t i2c_event_get(const i2c_reg_t *i2c);
/** @brief Configure analog and digital filters while the peripheral is disabled. */
mh_status_t i2c_filter_config(i2c_reg_t *i2c, bool analog_enable, uint8_t digital_cycles);

/** @brief Set the unshifted secondary address for 7-bit slave mode with I2C disabled. */
mh_status_t i2c_own_address2_config(i2c_reg_t *i2c, uint8_t address, bool enable);
/** @brief Configure general call reception and clock stretching with I2C disabled. */
mh_status_t i2c_slave_options_config(i2c_reg_t *i2c, bool general_call, bool clock_stretch);
/** @brief Clear received STOP in slave mode using the SR1/CR1 access sequence. */
void i2c_stop_flag_clear(i2c_reg_t *i2c);

/** @brief SMBus Alert pin output level selection. */
typedef enum {
    I2C_SMBUS_ALERT_LOW  = 0U,
    I2C_SMBUS_ALERT_HIGH = 1U
} i2c_smbus_alert_t;

/** @brief PEC byte position selection for reception. */
typedef enum {
    I2C_PEC_POS_CURRENT = 0U,
    I2C_PEC_POS_NEXT    = 1U
} i2c_pec_pos_t;

/** @brief Select Fast-mode SCL duty cycle (CCR.DUTY). */
void i2c_fast_mode_duty_set(i2c_reg_t *i2c, i2c_duty_t duty);

/** @brief Drive the SMBus Alert pin low or release it high (CR1.ALERT). */
void i2c_smbus_alert_set(i2c_reg_t *i2c, i2c_smbus_alert_t alert);

/** @brief Enable SMBus Address Resolution Protocol (CR1.ENARP). */
void i2c_arp_enable(i2c_reg_t *i2c);

/** @brief Disable SMBus Address Resolution Protocol (CR1.ENARP). */
void i2c_arp_disable(i2c_reg_t *i2c);

/** @brief Enable hardware Packet Error Checking calculation (CR1.ENPEC). */
void i2c_pec_enable(i2c_reg_t *i2c);

/** @brief Disable hardware Packet Error Checking calculation (CR1.ENPEC). */
void i2c_pec_disable(i2c_reg_t *i2c);

/** @brief Enable PEC byte transmission after the current byte (CR1.PEC). */
void i2c_pec_transmit_enable(i2c_reg_t *i2c);

/** @brief Disable PEC byte transmission (CR1.PEC). */
void i2c_pec_transmit_disable(i2c_reg_t *i2c);

/** @brief Select whether the current or next received byte is treated as PEC (CR1.POS). */
void i2c_pec_position_set(i2c_reg_t *i2c, i2c_pec_pos_t pos);

/** @brief Return the calculated 8-bit PEC value from SR2[15:8]. */
uint8_t i2c_pec_get(const i2c_reg_t *i2c);

/** @brief I2C register offset selector for i2c_register_read(). */
typedef enum {
    I2C_REG_CR1   = 0x00U,
    I2C_REG_CR2   = 0x04U,
    I2C_REG_OAR1  = 0x08U,
    I2C_REG_OAR2  = 0x0CU,
    I2C_REG_DR    = 0x10U,
    I2C_REG_SR1   = 0x14U,
    I2C_REG_SR2   = 0x18U,
    I2C_REG_CCR   = 0x1CU,
    I2C_REG_TRISE = 0x20U,
    I2C_REG_FLTR  = 0x24U
} i2c_reg_id_t;

/** @brief Read a 16-bit I2C peripheral register selected by i2c_reg_id_t. */
uint16_t i2c_register_read(const i2c_reg_t *i2c, i2c_reg_id_t reg);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_I2C_H */
