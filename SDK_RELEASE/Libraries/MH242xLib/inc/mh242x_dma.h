/**
 * @file    mh242x_dma.h
 * @brief   DMA controller driver interface for MH242x series MCUs.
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

#ifndef MH242X_DMA_H
#define MH242X_DMA_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Valid DMA stream instances */
#define DMA_STREAM_VALID(x)                                                                 \
    (((x) == DMA1_Stream0) || ((x) == DMA1_Stream1) || ((x) == DMA1_Stream2) ||             \
     ((x) == DMA1_Stream3) || ((x) == DMA1_Stream4) || ((x) == DMA1_Stream5) ||             \
     ((x) == DMA1_Stream6) || ((x) == DMA1_Stream7) || ((x) == DMA2_Stream0) ||             \
     ((x) == DMA2_Stream1) || ((x) == DMA2_Stream2) || ((x) == DMA2_Stream3) ||             \
     ((x) == DMA2_Stream4) || ((x) == DMA2_Stream5) || ((x) == DMA2_Stream6) ||             \
     ((x) == DMA2_Stream7))

/* Stream-agnostic DMA status flag bitmasks (mapped internally per stream) */
#define DMA_FLAG_FE            (0x01UL) /*!< FIFO error flag */
#define DMA_FLAG_DME           (0x04UL) /*!< Direct mode error flag */
#define DMA_FLAG_TE            (0x08UL) /*!< Transfer error flag */
#define DMA_FLAG_HT            (0x10UL) /*!< Half-transfer complete flag */
#define DMA_FLAG_TC            (0x20UL) /*!< Transfer complete flag */
#define DMA_FLAG_ALL           (DMA_FLAG_FE | DMA_FLAG_DME | DMA_FLAG_TE | DMA_FLAG_HT | DMA_FLAG_TC)
typedef uint32_t dma_flag_mask_t;

/* DMA stream interrupt enable bitmasks */
#define DMA_IT_TC              (DMA_CR_TCIE_MASK)
#define DMA_IT_HT              (DMA_CR_HTIE_MASK)
#define DMA_IT_TE              (DMA_CR_TEIE_MASK)
#define DMA_IT_DME             (DMA_CR_DMEIE_MASK)
#define DMA_IT_FE              (DMA_FCR_FEIE_MASK)
typedef uint32_t dma_it_mask_t;

/**
 * @brief DMA transfer direction.
 */
typedef enum {
    DMA_DIR_PERIPH_TO_MEM = (0x0UL << DMA_CR_DIR_POS), /*!< Peripheral to memory */
    DMA_DIR_MEM_TO_PERIPH = (0x1UL << DMA_CR_DIR_POS), /*!< Memory to peripheral */
    DMA_DIR_MEM_TO_MEM    = (0x2UL << DMA_CR_DIR_POS)  /*!< Memory to memory */
} dma_dir_t;

/**
 * @brief DMA transfer data width.
 */
typedef enum {
    DMA_DATA_SIZE_BYTE = 0x0U, /*!< 8-bit transfer */
    DMA_DATA_SIZE_HALF = 0x1U, /*!< 16-bit transfer */
    DMA_DATA_SIZE_WORD = 0x2U  /*!< 32-bit transfer */
} dma_data_size_t;

/**
 * @brief DMA operating mode.
 */
typedef enum {
    DMA_MODE_NORMAL   = 0x0UL,          /*!< Single transfer mode */
    DMA_MODE_CIRCULAR = DMA_CR_CIRC_MASK /*!< Circular buffer mode */
} dma_mode_t;

/**
 * @brief DMA stream arbitration priority.
 */
typedef enum {
    DMA_PRIO_LOW       = (0x0UL << DMA_CR_PL_POS),
    DMA_PRIO_MEDIUM    = (0x1UL << DMA_CR_PL_POS),
    DMA_PRIO_HIGH      = (0x2UL << DMA_CR_PL_POS),
    DMA_PRIO_VERY_HIGH = (0x3UL << DMA_CR_PL_POS)
} dma_priority_t;

/**
 * @brief DMA burst transfer size.
 */
typedef enum {
    DMA_BURST_SINGLE = 0x0U, /*!< Single transfer */
    DMA_BURST_INCR4  = 0x1U, /*!< Incremental burst of 4 beats */
    DMA_BURST_INCR8  = 0x2U, /*!< Incremental burst of 8 beats */
    DMA_BURST_INCR16 = 0x3U  /*!< Incremental burst of 16 beats */
} dma_burst_t;

/**
 * @brief DMA FIFO threshold level.
 */
typedef enum {
    DMA_FIFO_THRESH_1_4 = 0x0U, /*!< 1/4 full FIFO */
    DMA_FIFO_THRESH_1_2 = 0x1U, /*!< 1/2 full FIFO */
    DMA_FIFO_THRESH_3_4 = 0x2U, /*!< 3/4 full FIFO */
    DMA_FIFO_THRESH_FULL = 0x3U /*!< Full FIFO */
} dma_fifo_thresh_t;

/**
 * @brief DMA stream initialization configuration structure.
 */
typedef struct {
    uint8_t           channel;       /*!< Request channel index (0..7) */
    uint32_t          periph_addr;   /*!< Peripheral base address */
    uint32_t          mem0_addr;     /*!< Memory 0 base address */
    dma_dir_t         dir;           /*!< Transfer direction */
    uint16_t          buffer_size;   /*!< Number of data items to transfer */
    bool              periph_inc;    /*!< Increment peripheral address after each transfer */
    bool              mem_inc;       /*!< Increment memory address after each transfer */
    dma_data_size_t   periph_size;   /*!< Peripheral data width */
    dma_data_size_t   mem_size;      /*!< Memory data width */
    dma_mode_t        mode;          /*!< Normal or circular mode */
    dma_priority_t    priority;      /*!< Stream arbitration priority */
    bool              fifo_enable;   /*!< Enable FIFO mode (false = direct mode) */
    dma_fifo_thresh_t fifo_thresh;   /*!< FIFO threshold level */
    dma_burst_t       mem_burst;     /*!< Memory burst configuration */
    dma_burst_t       periph_burst;  /*!< Peripheral burst configuration */
} dma_cfg_t;

/* Lifecycle and initialization */
void        dma_deinit(dma_stream_reg_t *stream);
/**
 * @brief  Fill DMA configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void        dma_cfg_default(dma_cfg_t *cfg);
/**
 * @brief  Initialize DMA peripheral according to cfg.
 * @param  stream  DMA stream instance (DMA1_Stream0..7 or DMA2_Stream0..7).
 * @param  cfg  Pointer to the module configuration structure.
 * @retval MH_OK on success, or negative mh_status_t error code.
 */
mh_status_t dma_init(dma_stream_reg_t *stream, const dma_cfg_t *cfg);

/* Stream control */
void dma_enable(dma_stream_reg_t *stream);
/**
 * @brief  Disable DMA peripheral.
 * @param  stream  DMA stream instance (DMA1_Stream0..7 or DMA2_Stream0..7).
 */
void dma_disable(dma_stream_reg_t *stream);
/**
 * @brief  DMA disable wait operation.
 * @param  stream  DMA stream instance (DMA1_Stream0..7 or DMA2_Stream0..7).
 */
void dma_disable_wait(dma_stream_reg_t *stream);
/**
 * @brief  DMA is enabled operation.
 * @param  stream  DMA stream instance (DMA1_Stream0..7 or DMA2_Stream0..7).
 * @retval true if active/set, false otherwise.
 */
bool dma_is_enabled(const dma_stream_reg_t *stream);
/**
 * @brief  Enable DMA flow ctrl periph.
 * @param  stream  DMA stream instance (DMA1_Stream0..7 or DMA2_Stream0..7).
 */
void dma_flow_ctrl_periph_enable(dma_stream_reg_t *stream);
/**
 * @brief  Disable DMA flow ctrl periph.
 * @param  stream  DMA stream instance (DMA1_Stream0..7 or DMA2_Stream0..7).
 */
void dma_flow_ctrl_periph_disable(dma_stream_reg_t *stream);

/**
 * @brief  Enable fixed 32-bit peripheral address increment offset (SxCR.PINCOS = 1).
 * @param  stream  DMA stream instance (see DMA_STREAM_VALID).
 */
void dma_periph_inc_offset_32bit_enable(dma_stream_reg_t *stream);

/**
 * @brief  Use PSIZE-linked peripheral address increment offset (SxCR.PINCOS = 0).
 * @param  stream  DMA stream instance (see DMA_STREAM_VALID).
 */
void dma_periph_inc_offset_32bit_disable(dma_stream_reg_t *stream);

/* Transfer counter */
void     dma_counter_set(dma_stream_reg_t *stream, uint16_t count);
/**
 * @brief  Get DMA counter.
 * @param  stream  DMA stream instance (DMA1_Stream0..7 or DMA2_Stream0..7).
 * @retval Operation result (uint16_t).
 */
uint16_t dma_counter_get(const dma_stream_reg_t *stream);

/* Status flags and interrupts */
bool dma_flag_get(const dma_stream_reg_t *stream, dma_flag_mask_t flag);
/**
 * @brief  Clear the specified DMA status flags.
 * @param  stream  DMA stream instance (DMA1_Stream0..7 or DMA2_Stream0..7).
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 */
void dma_flag_clear(dma_stream_reg_t *stream, dma_flag_mask_t flag);
/**
 * @brief  Enable DMA interrupt sources.
 * @param  stream  DMA stream instance (DMA1_Stream0..7 or DMA2_Stream0..7).
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void dma_it_enable(dma_stream_reg_t *stream, dma_it_mask_t it);
/**
 * @brief  Disable DMA interrupt sources.
 * @param  stream  DMA stream instance (DMA1_Stream0..7 or DMA2_Stream0..7).
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void dma_it_disable(dma_stream_reg_t *stream, dma_it_mask_t it);

typedef enum {
    DMA_MEMORY_0 = 0U,
    DMA_MEMORY_1 = 1U
} dma_memory_target_t;

/** @brief Select the first target and second address while the stream is disabled. */
mh_status_t dma_double_buffer_config(dma_stream_reg_t *stream, uint32_t memory1_address,
                                    dma_memory_target_t first_target);
/** @brief Enable double buffering on a disabled stream in a peripheral transfer direction. */
mh_status_t dma_double_buffer_enable(dma_stream_reg_t *stream);
/** @brief Disable double buffering while the stream is disabled. */
mh_status_t dma_double_buffer_disable(dma_stream_reg_t *stream);
/** @brief Set a buffer address. During double-buffer transfers update only the inactive buffer. */
mh_status_t dma_memory_address_set(dma_stream_reg_t *stream, dma_memory_target_t target,
                                   uint32_t address);
/** @brief Read the current double-buffer target. */
dma_memory_target_t dma_memory_target_get(const dma_stream_reg_t *stream);
/** @brief Read the FIFO fill status encoding. */
uint8_t dma_fifo_status_get(const dma_stream_reg_t *stream);
/** @brief Check whether any selected DMA interrupt is enabled and active. */
bool dma_it_flag_get(const dma_stream_reg_t *stream, dma_it_mask_t it);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_DMA_H */
