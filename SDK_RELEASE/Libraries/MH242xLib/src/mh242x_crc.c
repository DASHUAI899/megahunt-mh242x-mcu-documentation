/**
 * @file    mh242x_crc.c
 * @brief   CRC calculation unit driver implementation for MH242x series MCUs.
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

#include "mh242x_crc.h"

#define CRC_CSR_MODE_MASK                                                                          \
    (CRC_CSR_POLY_1021 | CRC_CSR_TYPE_CRC32 | CRC_CSR_REV_IN | CRC_CSR_REV_OUT | CRC_CSR_XOR_OUT)

void crc_reset(void)
{
    CRC->cr = CRC_CR_RESET_MASK;
}

void crc_init_value_set(uint32_t init_val)
{
    CRC->ini = init_val;
    crc_reset();
}

void crc_xor_value_set(uint32_t xor_val)
{
    CRC->xor_val = xor_val;
    crc_reset();
}

uint32_t crc_calc(uint32_t data)
{
    CRC->dr = data;
    return CRC->dr;
}

uint32_t crc_get(void)
{
    return CRC->dr;
}

void crc_idr_set(uint8_t value)
{
    CRC->idr = value;
}

uint8_t crc_idr_get(void)
{
    return CRC->idr;
}

uint32_t crc_calc_block(crc_mode_t mode, const uint32_t *buf, uint32_t len)
{
    uint32_t init_val = 0x00000000UL;
    uint32_t csr_bits = 0x00000000UL;
    bool     is_crc32 = false;
    uint32_t i;

    if (buf == NULL) {
        return 0UL;
    }

    switch (mode) {
    case CRC_MODE_16_IBM:
        init_val = 0x0000UL;
        csr_bits = CRC_CSR_REV_IN | CRC_CSR_REV_OUT;
        break;
    case CRC_MODE_16_MAXIM:
        init_val = 0x0000UL;
        csr_bits = CRC_CSR_REV_IN | CRC_CSR_REV_OUT | CRC_CSR_XOR_OUT;
        break;
    case CRC_MODE_16_USB:
        init_val = 0xFFFFUL;
        csr_bits = CRC_CSR_REV_IN | CRC_CSR_REV_OUT | CRC_CSR_XOR_OUT;
        break;
    case CRC_MODE_16_MODBUS:
        init_val = 0xFFFFUL;
        csr_bits = CRC_CSR_REV_IN | CRC_CSR_REV_OUT;
        break;
    case CRC_MODE_16_CCITT:
        init_val = 0x0000UL;
        csr_bits = CRC_CSR_POLY_1021 | CRC_CSR_REV_IN | CRC_CSR_REV_OUT;
        break;
    case CRC_MODE_16_CCITT_FALSE:
        init_val = 0xFFFFUL;
        csr_bits = CRC_CSR_POLY_1021;
        break;
    case CRC_MODE_16_X25:
        init_val = 0xFFFFUL;
        csr_bits = CRC_CSR_POLY_1021 | CRC_CSR_REV_IN | CRC_CSR_REV_OUT | CRC_CSR_XOR_OUT;
        break;
    case CRC_MODE_16_XMODEM:
        init_val = 0x0000UL;
        csr_bits = CRC_CSR_POLY_1021;
        break;
    case CRC_MODE_32:
        init_val = 0xFFFFFFFFUL;
        csr_bits = CRC_CSR_TYPE_CRC32 | CRC_CSR_REV_IN | CRC_CSR_REV_OUT | CRC_CSR_XOR_OUT;
        is_crc32 = true;
        break;
    case CRC_MODE_32_MPEG2:
        init_val = 0xFFFFFFFFUL;
        csr_bits = CRC_CSR_TYPE_CRC32;
        is_crc32 = true;
        break;
    default:
        return 0UL;
    }

    CRC->ini = init_val;
    CRC->cr  = CRC_CR_RESET_MASK;
    MH_REG_MOD(CRC->csr, CRC_CSR_MODE_MASK, csr_bits);

    for (i = 0UL; i < len; i++) {
        CRC->dr = buf[i];
    }

    return is_crc32 ? CRC->dr : (CRC->dr & 0xFFFFUL);
}

void crc_cfg_default(crc_cfg_t *cfg)
{
    if (cfg != NULL) {
        cfg->poly     = CRC_POLY_8005;
        cfg->type     = CRC_TYPE_32;
        cfg->rev_in   = false;
        cfg->byte_rev = false;
        cfg->rev_out  = false;
        cfg->xor_out  = false;
        cfg->byte_num = CRC_BYTE_4;
    }
}

void crc_init(const crc_cfg_t *cfg)
{
    uint32_t csr;

    if (cfg == NULL) {
        return;
    }

    csr = ((uint32_t)cfg->poly & CRC_CSR_POLY_1021) |
          ((uint32_t)cfg->type & CRC_CSR_TYPE_CRC32) |
          (cfg->rev_in   ? CRC_CSR_REV_IN   : 0UL) |
          (cfg->byte_rev ? CRC_CSR_BYTE_REV : 0UL) |
          (cfg->rev_out  ? CRC_CSR_REV_OUT  : 0UL) |
          (cfg->xor_out  ? CRC_CSR_XOR_OUT  : 0UL) |
          ((uint32_t)cfg->byte_num & 0xC0UL);
    CRC->csr = csr;
}
