/**
 * @file    mh242x_i2c.c
 * @brief   Inter-Integrated Circuit (I2C) driver implementation for MH242x series MCUs.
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

#include "mh242x_i2c.h"
#include "mh242x_rcc.h"

#define I2C_CR1_PE_MASK     (0x0001U)
#define I2C_CR1_CFG_MASK    (0x040AU)
#define I2C_CR1_START_MASK  (0x0100U)
#define I2C_CR1_STOP_MASK   (0x0200U)
#define I2C_CR1_ACK_MASK    (0x0400U)
#define I2C_CR2_FREQ_MASK   (0x003FU)
#define I2C_CCR_VAL_MASK    (0x0FFFU)
#define I2C_CCR_FS_MASK     (0x8000U)
#define I2C_OAR1_ADDR_MASK  (0x03FFU)
#define I2C_SR1_ERROR_MASK  (0xDF00U)

void i2c_deinit(i2c_reg_t *i2c)
{
    uint32_t mask = 0UL;

    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c == I2C1) {
        mask = RCC_APB1_I2C1;
    } else if (i2c == I2C2) {
        mask = RCC_APB1_I2C2;
    } else if (i2c == I2C3) {
        mask = RCC_APB1_I2C3;
    } else {
        return;
    }
    rcc_apb1_reset_enable(mask);
    rcc_apb1_reset_disable(mask);
}

void i2c_cfg_default(i2c_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->clock_speed = 100000UL;
    cfg->mode        = I2C_MODE_I2C;
    cfg->duty_cycle  = I2C_DUTY_2;
    cfg->own_addr1   = 0U;
    cfg->ack_enable  = true;
    cfg->addr_mode   = I2C_ADDR_7BIT;
}

void i2c_init(i2c_reg_t *i2c, const i2c_cfg_t *cfg)
{
    rcc_clocks_t clocks;
    uint32_t     pclk1;
    uint16_t     freq_mhz;
    uint16_t     result;
    uint16_t     ccr;

    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    MH_ASSERT(cfg != NULL);
    if ((i2c == NULL) || (cfg == NULL) || (cfg->clock_speed == 0UL)) {
        return;
    }

    rcc_clocks_get(&clocks);
    pclk1    = clocks.pclk1;
    freq_mhz = (uint16_t)(pclk1 / 1000000UL);
    if (freq_mhz > 50U) {
        freq_mhz = 50U;
    } else if (freq_mhz < 2U) {
        freq_mhz = 2U;
    }

    i2c->cr2 = (uint16_t)((i2c->cr2 & ~I2C_CR2_FREQ_MASK) | freq_mhz);
    i2c->cr1 &= (uint16_t)(~I2C_CR1_PE_MASK);

    if (cfg->clock_speed <= 100000UL) {
        result = (uint16_t)(pclk1 / (cfg->clock_speed * 2UL));
        if (result < 4U) {
            result = 4U;
        }
        ccr        = result;
        i2c->trise = (uint16_t)(freq_mhz + 1U);
    } else {
        if (cfg->duty_cycle == I2C_DUTY_2) {
            result = (uint16_t)(pclk1 / (cfg->clock_speed * 3UL));
        } else {
            result = (uint16_t)(pclk1 / (cfg->clock_speed * 25UL));
            result |= (uint16_t)I2C_DUTY_16_9;
        }
        if ((result & I2C_CCR_VAL_MASK) == 0U) {
            result |= 1U;
        }
        ccr        = (uint16_t)(result | I2C_CCR_FS_MASK);
        i2c->trise = (uint16_t)(((freq_mhz * 300U) / 1000U) + 1U);
    }

    i2c->ccr = ccr;
    i2c->cr1 = (uint16_t)((i2c->cr1 & ~I2C_CR1_CFG_MASK) | (uint16_t)cfg->mode |
                          (cfg->ack_enable ? I2C_CR1_ACK_MASK : 0U) | I2C_CR1_PE_MASK);
    i2c->oar1 = (uint16_t)((uint16_t)cfg->addr_mode | (cfg->own_addr1 & I2C_OAR1_ADDR_MASK));
}

void i2c_enable(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        i2c->cr1 |= I2C_CR1_PE_MASK;
    }
}

void i2c_disable(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        i2c->cr1 &= (uint16_t)(~I2C_CR1_PE_MASK);
    }
}

void i2c_start_generate(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        i2c->cr1 |= I2C_CR1_START_MASK;
    }
}

void i2c_stop_generate(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        i2c->cr1 |= I2C_CR1_STOP_MASK;
    }
}

void i2c_ack_enable(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        i2c->cr1 |= I2C_CR1_ACK_MASK;
    }
}

void i2c_ack_disable(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        i2c->cr1 &= (uint16_t)(~I2C_CR1_ACK_MASK);
    }
}

void i2c_send_7bit_addr(i2c_reg_t *i2c, uint8_t addr, i2c_dir_t dir)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c == NULL) {
        return;
    }
    if (dir == I2C_DIR_RX) {
        addr |= 0x01U;
    } else {
        addr &= 0xFEU;
    }
    i2c->dr = addr;
}

void i2c_data_send(i2c_reg_t *i2c, uint8_t data)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        i2c->dr = data;
    }
}

uint8_t i2c_data_recv(const i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    return (i2c != NULL) ? (uint8_t)i2c->dr : 0U;
}

bool i2c_flag_get(const i2c_reg_t *i2c, uint32_t flag)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c == NULL) {
        return false;
    }
    if ((flag & 0x10000000UL) != 0UL) {
        return (i2c->sr1 & (uint16_t)(flag & 0xFFFFUL)) != 0U;
    }
    return (i2c->sr2 & (uint16_t)((flag >> 16U) & 0xFFFFUL)) != 0U;
}

void i2c_flag_clear(i2c_reg_t *i2c, uint32_t flag)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        i2c->sr1 = (uint16_t)(I2C_SR1_ERROR_MASK & ~flag);
    }
}

bool i2c_event_check(const i2c_reg_t *i2c, uint32_t event)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    return (i2c != NULL) && ((i2c_event_get(i2c) & event) == event);
}

#define I2C_CR1_SWRST_MASK   MH_BIT(15U)
#define I2C_CR1_POS_MASK     MH_BIT(11U)
#define I2C_CR2_DMAEN_MASK   MH_BIT(11U)
#define I2C_CR2_LAST_MASK    MH_BIT(12U)
#define I2C_IT_ALL           (I2C_IT_ERROR | I2C_IT_EVENT | I2C_IT_BUFFER)
#define I2C_SR1_FLAG_MARKER  (0x10000000UL)
#define I2C_SR1_BUFFER_MASK  (I2C_FLAG_RXNE | I2C_FLAG_TXE)
#define I2C_SR1_EVENT_MASK   (0x001FUL)
#define I2C_FLTR_DNF_MASK    (0x0FU)
#define I2C_FLTR_ANOFF_MASK  MH_BIT(4U)

void i2c_it_enable(i2c_reg_t *i2c, i2c_it_mask_t it)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_SET(i2c->cr2, it & I2C_IT_ALL);
    }
}

void i2c_it_disable(i2c_reg_t *i2c, i2c_it_mask_t it)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_CLR(i2c->cr2, it & I2C_IT_ALL);
    }
}

bool i2c_it_flag_get(const i2c_reg_t *i2c, i2c_flag_mask_t flag)
{
    uint16_t control;
    uint16_t enabled = 0U;

    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if ((i2c == NULL) || ((flag & I2C_SR1_FLAG_MARKER) == 0UL)) {
        return false;
    }

    control = i2c->cr2;
    if ((control & I2C_IT_ERROR) != 0U) {
        enabled |= I2C_SR1_ERROR_MASK;
    }
    if ((control & I2C_IT_EVENT) != 0U) {
        enabled |= I2C_SR1_EVENT_MASK;
        if ((control & I2C_IT_BUFFER) != 0U) {
            enabled |= (uint16_t)I2C_SR1_BUFFER_MASK;
        }
    }
    return (i2c->sr1 & flag & enabled) != 0UL;
}

void i2c_dma_enable(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_SET(i2c->cr2, I2C_CR2_DMAEN_MASK);
    }
}

void i2c_dma_disable(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_CLR(i2c->cr2, I2C_CR2_DMAEN_MASK);
    }
}

void i2c_dma_last_transfer_set(i2c_reg_t *i2c, bool last)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_MOD(i2c->cr2, I2C_CR2_LAST_MASK, last ? I2C_CR2_LAST_MASK : 0U);
    }
}

void i2c_software_reset(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_SET(i2c->cr1, I2C_CR1_SWRST_MASK);
        MH_REG_CLR(i2c->cr1, I2C_CR1_SWRST_MASK);
    }
}

void i2c_nack_next_set(i2c_reg_t *i2c, bool next)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_MOD(i2c->cr1, I2C_CR1_POS_MASK, next ? I2C_CR1_POS_MASK : 0U);
    }
}

i2c_event_mask_t i2c_event_get(const i2c_reg_t *i2c)
{
    uint32_t sr1;
    uint32_t sr2;

    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c == NULL) {
        return 0UL;
    }

    sr1 = i2c->sr1;
    sr2 = i2c->sr2;
    return (sr1 | (sr2 << 16U)) & 0x00FFFFFFUL;
}

mh_status_t i2c_filter_config(i2c_reg_t *i2c, bool analog_enable, uint8_t digital_cycles)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if ((i2c == NULL) || (digital_cycles > I2C_FLTR_DNF_MASK)) {
        return MH_ERR_PARAM;
    }
    if ((i2c->cr1 & I2C_CR1_PE_MASK) != 0U) {
        return MH_ERR_BUSY;
    }

    i2c->fltr = (uint16_t)(digital_cycles | (analog_enable ? 0U : I2C_FLTR_ANOFF_MASK));
    return MH_OK;
}

#define I2C_OAR2_ENDUAL_MASK MH_BIT(0U)
#define I2C_OAR2_ADD2_POS    (1U)
#define I2C_CR1_ENGC_MASK    MH_BIT(6U)
#define I2C_CR1_NOSTRETCH_MASK MH_BIT(7U)

mh_status_t i2c_own_address2_config(i2c_reg_t *i2c, uint8_t address, bool enable)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if ((i2c == NULL) || (address > 0x7FU)) {
        return MH_ERR_PARAM;
    }
    if ((i2c->cr1 & I2C_CR1_PE_MASK) != 0U) {
        return MH_ERR_BUSY;
    }

    i2c->oar2 = (uint16_t)(((uint32_t)address << I2C_OAR2_ADD2_POS) |
                           (enable ? I2C_OAR2_ENDUAL_MASK : 0U));
    return MH_OK;
}

mh_status_t i2c_slave_options_config(i2c_reg_t *i2c, bool general_call, bool clock_stretch)
{
    uint32_t options;

    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c == NULL) {
        return MH_ERR_PARAM;
    }
    if ((i2c->cr1 & I2C_CR1_PE_MASK) != 0U) {
        return MH_ERR_BUSY;
    }

    options = (general_call ? I2C_CR1_ENGC_MASK : 0U) |
              (clock_stretch ? 0U : I2C_CR1_NOSTRETCH_MASK);
    MH_REG_MOD(i2c->cr1, I2C_CR1_ENGC_MASK | I2C_CR1_NOSTRETCH_MASK, options);
    return MH_OK;
}

void i2c_stop_flag_clear(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        uint16_t control = i2c->cr1;
        (void)i2c->sr1;
        i2c->cr1 = control;
    }
}

#define I2C_CR1_ENARP_MASK   MH_BIT(4U)
#define I2C_CR1_ENPEC_MASK   MH_BIT(5U)
#define I2C_CR1_PEC_MASK     MH_BIT(12U)
#define I2C_CR1_ALERT_MASK   MH_BIT(13U)
#define I2C_CCR_DUTY_MASK    MH_BIT(14U)

void i2c_fast_mode_duty_set(i2c_reg_t *i2c, i2c_duty_t duty)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_MOD(i2c->ccr, I2C_CCR_DUTY_MASK, (duty == I2C_DUTY_16_9) ? I2C_CCR_DUTY_MASK : 0U);
    }
}

void i2c_smbus_alert_set(i2c_reg_t *i2c, i2c_smbus_alert_t alert)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_MOD(i2c->cr1, I2C_CR1_ALERT_MASK,
                   (alert == I2C_SMBUS_ALERT_LOW) ? I2C_CR1_ALERT_MASK : 0U);
    }
}

void i2c_arp_enable(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_SET(i2c->cr1, I2C_CR1_ENARP_MASK);
    }
}

void i2c_arp_disable(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_CLR(i2c->cr1, I2C_CR1_ENARP_MASK);
    }
}

void i2c_pec_enable(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_SET(i2c->cr1, I2C_CR1_ENPEC_MASK);
    }
}

void i2c_pec_disable(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_CLR(i2c->cr1, I2C_CR1_ENPEC_MASK);
    }
}

void i2c_pec_transmit_enable(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_SET(i2c->cr1, I2C_CR1_PEC_MASK);
    }
}

void i2c_pec_transmit_disable(i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_CLR(i2c->cr1, I2C_CR1_PEC_MASK);
    }
}

void i2c_pec_position_set(i2c_reg_t *i2c, i2c_pec_pos_t pos)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if (i2c != NULL) {
        MH_REG_MOD(i2c->cr1, I2C_CR1_POS_MASK, (pos == I2C_PEC_POS_NEXT) ? I2C_CR1_POS_MASK : 0U);
    }
}

uint8_t i2c_pec_get(const i2c_reg_t *i2c)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    return (i2c != NULL) ? (uint8_t)(i2c->sr2 >> 8U) : 0U;
}

uint16_t i2c_register_read(const i2c_reg_t *i2c, i2c_reg_id_t reg)
{
    MH_ASSERT(I2C_INSTANCE_VALID(i2c));
    if ((i2c == NULL) || ((uint32_t)reg > (uint32_t)I2C_REG_FLTR) || (((uint32_t)reg & 3UL) != 0UL)) {
        return 0U;
    }
    return *(const volatile uint16_t *)((uintptr_t)i2c + (uintptr_t)reg);
}
