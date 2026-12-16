/**
 * @file    mh242x_crc.h
 * @brief   CRC calculation unit driver interface for MH242x series MCUs.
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

#ifndef MH242X_CRC_H
#define MH242X_CRC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

#define CRC_CSR_POLY_1021      MH_BIT(0U)
#define CRC_CSR_TYPE_CRC32     MH_BIT(1U)
#define CRC_CSR_REV_IN         MH_BIT(2U)
#define CRC_CSR_BYTE_REV       MH_BIT(3U)
#define CRC_CSR_REV_OUT        MH_BIT(4U)
#define CRC_CSR_XOR_OUT        MH_BIT(5U)

/**
 * @brief Predefined CRC16 / CRC32 calculation modes.
 */
typedef enum {
    CRC_MODE_16_IBM = 0U,
    CRC_MODE_16_MAXIM,
    CRC_MODE_16_USB,
    CRC_MODE_16_MODBUS,
    CRC_MODE_16_CCITT,
    CRC_MODE_16_CCITT_FALSE,
    CRC_MODE_16_X25,
    CRC_MODE_16_XMODEM,
    CRC_MODE_32,
    CRC_MODE_32_MPEG2
} crc_mode_t;

/**
 * @brief  CRC reset operation.
 */
void     crc_reset(void);
/**
 * @brief  Set CRC init value.
 * @param  init_val  Parameter init_val.
 */
void     crc_init_value_set(uint32_t init_val);
/**
 * @brief  Set CRC xor value.
 * @param  xor_val  Parameter xor_val.
 */
void     crc_xor_value_set(uint32_t xor_val);
/**
 * @brief  CRC calc operation.
 * @param  data  Data value to write or transmit.
 * @retval Operation result (uint32_t).
 */
uint32_t crc_calc(uint32_t data);
/**
 * @brief  CRC get operation.
 * @retval Operation result (uint32_t).
 */
uint32_t crc_get(void);
/**
 * @brief  Set CRC idr.
 * @param  value  Parameter value.
 */
void     crc_idr_set(uint8_t value);
/**
 * @brief  Get CRC idr.
 * @retval Operation result (uint8_t).
 */
uint8_t  crc_idr_get(void);
/**
 * @brief  Calculate the CRC of a block using a preset.
 * @note   The preset preserves CSR.BYTE_REV and CSR.BYTE_NUM. Settings from
 *         a previous crc_init() still apply to every input word.
 * @param  mode  CRC preset.
 * @param  buf   Input words.
 * @param  len   Number of 32-bit words.
 * @retval Calculated CRC value.
 */
uint32_t crc_calc_block(crc_mode_t mode, const uint32_t *buf, uint32_t len);

/** @brief CRC-16 polynomial selection (CSR.POLY_SEL). */
typedef enum {
    CRC_POLY_8005 = 0x00000000UL,
    CRC_POLY_1021 = CRC_CSR_POLY_1021
} crc_poly_t;

/** @brief CRC width/type selection (CSR.TYPE_SEL). */
typedef enum {
    CRC_TYPE_16 = 0x00000000UL,
    CRC_TYPE_32 = CRC_CSR_TYPE_CRC32
} crc_type_t;

/** @brief Number of valid bytes per 32-bit write to CRC->DR (CSR.BYTE_NUM[7:6]). */
typedef enum {
    CRC_BYTE_1 = 0x00000000UL, /*!< Byte 0 only */
    CRC_BYTE_2 = 0x00000040UL, /*!< Bytes 0..1 */
    CRC_BYTE_3 = 0x00000080UL, /*!< Bytes 0..2 */
    CRC_BYTE_4 = 0x000000C0UL  /*!< Bytes 0..3 */
} crc_byte_num_t;

/** @brief Custom CRC peripheral configuration structure. */
typedef struct {
    crc_poly_t     poly;     /*!< CRC-16 polynomial (0x8005 or 0x1021) */
    crc_type_t     type;     /*!< CRC-16 or CRC-32 */
    bool           rev_in;   /*!< Bit-reverse input data */
    bool           byte_rev; /*!< Byte-reverse input data */
    bool           rev_out;  /*!< Bit-reverse output result */
    bool           xor_out;  /*!< Enable final XOR with CRC->XOR register */
    crc_byte_num_t byte_num; /*!< Number of valid input bytes per word */
} crc_cfg_t;

/** @brief Fill a crc_cfg_t structure with default values (CRC-32, 4 valid bytes). */
void crc_cfg_default(crc_cfg_t *cfg);
/** @brief Configure CRC control register (CSR) with arbitrary parameter combinations. */
void crc_init(const crc_cfg_t *cfg);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_CRC_H */
