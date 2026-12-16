/**
 * @file    mh242x_spi.h
 * @brief   SPI and I2S driver interface for MH242x series MCUs.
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

#ifndef MH242X_SPI_H
#define MH242X_SPI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Valid SPI/I2S peripheral instances */
#define SPI_INSTANCE_VALID(x)                                                               \
    (((x) == SPI1) || ((x) == SPI2) || ((x) == SPI3) || ((x) == SPI4) || ((x) == SPI5) ||   \
     ((x) == SPI6))

typedef enum {
    SPI_DIR_2LINES_FULLDUPLEX = 0x0000U,
    SPI_DIR_2LINES_RXONLY     = 0x0400U,
    SPI_DIR_1LINE_RX          = 0x8000U,
    SPI_DIR_1LINE_TX          = 0xC000U
} spi_dir_t;

typedef enum {
    SPI_MODE_SLAVE  = 0x0000U,
    SPI_MODE_MASTER = 0x0104U
} spi_mode_t;

typedef enum {
    SPI_DATA_8BIT  = 0x0000U,
    SPI_DATA_16BIT = 0x0800U
} spi_data_size_t;

typedef enum {
    SPI_CPOL_LOW  = 0x0000U,
    SPI_CPOL_HIGH = 0x0002U
} spi_cpol_t;

typedef enum {
    SPI_CPHA_1EDGE = 0x0000U,
    SPI_CPHA_2EDGE = 0x0001U
} spi_cpha_t;

typedef enum {
    SPI_NSS_HARD = 0x0000U,
    SPI_NSS_SOFT = 0x0200U
} spi_nss_t;

typedef enum {
    SPI_PRESCALER_2   = 0x0000U,
    SPI_PRESCALER_4   = 0x0008U,
    SPI_PRESCALER_8   = 0x0010U,
    SPI_PRESCALER_16  = 0x0018U,
    SPI_PRESCALER_32  = 0x0020U,
    SPI_PRESCALER_64  = 0x0028U,
    SPI_PRESCALER_128 = 0x0030U,
    SPI_PRESCALER_256 = 0x0038U
} spi_prescaler_t;

typedef enum {
    SPI_FIRSTBIT_MSB = 0x0000U,
    SPI_FIRSTBIT_LSB = 0x0080U
} spi_firstbit_t;

typedef struct {
    spi_dir_t       direction;
    spi_mode_t      mode;
    spi_data_size_t data_size;
    spi_cpol_t      cpol;
    spi_cpha_t      cpha;
    spi_nss_t       nss;
    spi_prescaler_t prescaler;
    spi_firstbit_t  first_bit;
    uint16_t        crc_poly;
} spi_cfg_t;

/* I2S configuration types */
typedef enum {
    I2S_MODE_SLAVE_TX  = 0x0000U,
    I2S_MODE_SLAVE_RX  = 0x0100U,
    I2S_MODE_MASTER_TX = 0x0200U,
    I2S_MODE_MASTER_RX = 0x0300U
} i2s_mode_t;

typedef enum {
    I2S_STD_PHILIPS = 0x0000U,
    I2S_STD_MSB     = 0x0010U,
    I2S_STD_LSB     = 0x0020U,
    I2S_STD_PCM     = 0x0030U
} i2s_standard_t;

typedef enum {
    I2S_DATA_16BIT          = 0x0000U,
    I2S_DATA_16BIT_EXTENDED = 0x0001U,
    I2S_DATA_24BIT          = 0x0003U,
    I2S_DATA_32BIT          = 0x0005U
} i2s_data_fmt_t;

typedef enum {
    I2S_CPOL_LOW  = 0x0000U,
    I2S_CPOL_HIGH = 0x0008U
} i2s_cpol_t;

typedef struct {
    i2s_mode_t     mode;
    i2s_standard_t standard;
    i2s_data_fmt_t data_format;
    bool           mclk_output;
    uint32_t       audio_freq;
    i2s_cpol_t     cpol;
    uint32_t       ext_clock_hz; /*!< External I2S_CKIN frequency in Hz (0 = use PLLI2S or I2S_EXTERNAL_CLOCK_VAL) */
} i2s_cfg_t;

/* Status flags */
#define SPI_FLAG_RXNE    (0x0001U)
#define SPI_FLAG_TXE     (0x0002U)
#define SPI_FLAG_CHSIDE  (0x0004U)
#define SPI_FLAG_UDR     (0x0008U)
#define SPI_FLAG_OVR     (0x0040U)
#define SPI_FLAG_BSY     (0x0080U)
typedef uint16_t spi_flag_mask_t;

/* DMA requests */
#define SPI_DMA_RX       (0x0001U)
#define SPI_DMA_TX       (0x0002U)
typedef uint16_t spi_dma_mask_t;

/* Interrupts */
#define SPI_IT_ERR       (0x0020U)
#define SPI_IT_RXNE      (0x0040U)
#define SPI_IT_TXE       (0x0080U)
typedef uint16_t spi_it_mask_t;

/**
 * @brief  Reset SPI peripheral to its default state.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 */
void     spi_deinit(spi_reg_t *spi);
/**
 * @brief  Fill SPI configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     spi_cfg_default(spi_cfg_t *cfg);
/**
 * @brief  Initialize SPI peripheral according to cfg.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 * @param  cfg  Pointer to the module configuration structure.
 */
void     spi_init(spi_reg_t *spi, const spi_cfg_t *cfg);
/**
 * @brief  Enable SPI peripheral.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 */
void     spi_enable(spi_reg_t *spi);
/**
 * @brief  Disable SPI peripheral.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 */
void     spi_disable(spi_reg_t *spi);
/**
 * @brief  SPI data send operation.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 * @param  data  Data value to write or transmit.
 */
void     spi_data_send(spi_reg_t *spi, uint16_t data);
/**
 * @brief  SPI data recv operation.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 * @retval Operation result (uint16_t).
 */
uint16_t spi_data_recv(const spi_reg_t *spi);
/**
 * @brief  Enable SPI dma.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 * @param  dma_req  Parameter dma_req.
 */
void     spi_dma_enable(spi_reg_t *spi, spi_dma_mask_t dma_req);
/**
 * @brief  Disable SPI dma.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 * @param  dma_req  Parameter dma_req.
 */
void     spi_dma_disable(spi_reg_t *spi, spi_dma_mask_t dma_req);
/**
 * @brief  Enable SPI interrupt sources.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void     spi_it_enable(spi_reg_t *spi, spi_it_mask_t it);
/**
 * @brief  Disable SPI interrupt sources.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void     spi_it_disable(spi_reg_t *spi, spi_it_mask_t it);
/**
 * @brief  Check whether the specified SPI status flag is set.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool     spi_flag_get(const spi_reg_t *spi, spi_flag_mask_t flag);

/**
 * @brief  Fill I2S configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     i2s_cfg_default(i2s_cfg_t *cfg);
/**
 * @brief  Initialize I2S peripheral according to cfg.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 * @param  cfg  Pointer to the module configuration structure.
 */
void     i2s_init(spi_reg_t *spi, const i2s_cfg_t *cfg);
/**
 * @brief  I2S full duplex init operation.
 * @param  i2s_ext  Parameter i2s_ext.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     i2s_full_duplex_init(spi_reg_t *i2s_ext, const i2s_cfg_t *cfg);
/**
 * @brief  Enable I2S peripheral.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 */
void     i2s_enable(spi_reg_t *spi);
/**
 * @brief  Disable I2S peripheral.
 * @param  spi  SPI/I2S instance (SPI1 .. SPI6).
 */
void     i2s_disable(spi_reg_t *spi);

#define SPI_FLAG_CRCERR MH_BIT(4U)
#define SPI_FLAG_MODF   MH_BIT(5U)
#define SPI_FLAG_FRE    MH_BIT(8U)

/** @brief Set internal NSS when software NSS management is enabled. */
void spi_nss_internal_set(spi_reg_t *spi, bool high);
/** @brief Enable the hardware NSS output when the peripheral is disabled. */
mh_status_t spi_ss_output_enable(spi_reg_t *spi);
/** @brief Disable the hardware NSS output when the peripheral is disabled. */
mh_status_t spi_ss_output_disable(spi_reg_t *spi);
/** @brief Select transmit or receive on an idle SPI in bidirectional mode. */
mh_status_t spi_bidirectional_tx_set(spi_reg_t *spi, bool transmit);
/** @brief Return whether an enabled buffer or error interrupt has an active source. */
bool spi_it_flag_get(const spi_reg_t *spi, spi_it_mask_t it);
/** @brief Clear receive overrun by reading data followed by status. Received data is discarded. */
void spi_overrun_clear(const spi_reg_t *spi);
/** @brief Clear CRC error and acknowledge a mode fault using their hardware sequences. */
void spi_error_flags_clear(spi_reg_t *spi, spi_flag_mask_t flags);

/** @brief Dynamically switch SPI frame data size (8-bit or 16-bit). */
void spi_data_size_set(spi_reg_t *spi, spi_data_size_t data_size);

/** @brief Enable TI synchronous serial protocol mode (CR2.FRF = 1). */
void spi_ti_mode_enable(spi_reg_t *spi);

/** @brief Disable TI synchronous serial protocol mode (Motorola mode, CR2.FRF = 0). */
void spi_ti_mode_disable(spi_reg_t *spi);

/** @brief Enable hardware CRC calculation (CR1.CRCEN = 1). */
void spi_crc_enable(spi_reg_t *spi);

/** @brief Disable hardware CRC calculation (CR1.CRCEN = 0). */
void spi_crc_disable(spi_reg_t *spi);

/** @brief Request transmission of the computed CRC value next (CR1.CRCNEXT = 1). */
void spi_crc_transmit(spi_reg_t *spi);

/** @brief Read the hardware TX (is_tx=true) or RX (is_tx=false) CRC register. */
uint16_t spi_crc_get(const spi_reg_t *spi, bool is_tx);

/** @brief Read the configured CRC polynomial register (CRCPR). */
uint16_t spi_crc_polynomial_get(const spi_reg_t *spi);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_SPI_H */
