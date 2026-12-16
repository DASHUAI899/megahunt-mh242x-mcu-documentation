/**
 * @file    mh242x_dma.c
 * @brief   DMA controller driver implementation for MH242x series MCUs.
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

#include "mh242x_dma.h"

/* Bit offsets of streams 0..3 inside LISR/LIFCR and streams 4..7 inside HISR/HIFCR */
static const uint8_t s_stream_flag_shift[4] = { 0U, 6U, 16U, 22U };

static bool dma_stream_resolve(const dma_stream_reg_t *stream, dma_reg_t **ctrl, uint8_t *index)
{
    uintptr_t addr = (uintptr_t)stream;

    if ((addr >= (uintptr_t)DMA1_STREAM0_BASE) && (addr <= (uintptr_t)DMA1_STREAM7_BASE)) {
        *ctrl  = DMA1;
        *index = (uint8_t)((addr - (uintptr_t)DMA1_STREAM0_BASE) / 0x18UL);
        return true;
    }

    if ((addr >= (uintptr_t)DMA2_STREAM0_BASE) && (addr <= (uintptr_t)DMA2_STREAM7_BASE)) {
        *ctrl  = DMA2;
        *index = (uint8_t)((addr - (uintptr_t)DMA2_STREAM0_BASE) / 0x18UL);
        return true;
    }

    return false;
}

void dma_deinit(dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    if (stream == NULL) {
        return;
    }

    dma_disable_wait(stream);

    stream->cr   = 0x00000000UL;
    stream->ndtr = 0x00000000UL;
    stream->par  = 0x00000000UL;
    stream->m0ar = 0x00000000UL;
    stream->m1ar = 0x00000000UL;
    stream->fcr  = 0x00000021UL;

    dma_flag_clear(stream, DMA_FLAG_ALL);
}

void dma_cfg_default(dma_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    cfg->channel      = 0U;
    cfg->periph_addr  = 0UL;
    cfg->mem0_addr    = 0UL;
    cfg->dir          = DMA_DIR_PERIPH_TO_MEM;
    cfg->buffer_size  = 0U;
    cfg->periph_inc   = false;
    cfg->mem_inc      = false;
    cfg->periph_size  = DMA_DATA_SIZE_BYTE;
    cfg->mem_size     = DMA_DATA_SIZE_BYTE;
    cfg->mode         = DMA_MODE_NORMAL;
    cfg->priority     = DMA_PRIO_LOW;
    cfg->fifo_enable  = false;
    cfg->fifo_thresh  = DMA_FIFO_THRESH_1_4;
    cfg->mem_burst    = DMA_BURST_SINGLE;
    cfg->periph_burst = DMA_BURST_SINGLE;
}

mh_status_t dma_init(dma_stream_reg_t *stream, const dma_cfg_t *cfg)
{
    uint32_t cr_val;
    uint32_t fcr_val;

    MH_ASSERT(DMA_STREAM_VALID(stream));
    if ((stream == NULL) || (cfg == NULL) || (cfg->channel > 7U)) {
        return MH_ERR_PARAM;
    }

    if (dma_is_enabled(stream)) {
        return MH_ERR_BUSY;
    }

    cr_val = (((uint32_t)cfg->channel << DMA_CR_CHSEL_POS) & DMA_CR_CHSEL_MASK) |
             (uint32_t)cfg->dir | (uint32_t)cfg->mode | (uint32_t)cfg->priority |
             (((uint32_t)cfg->periph_size << DMA_CR_PSIZE_POS) & DMA_CR_PSIZE_MASK) |
             (((uint32_t)cfg->mem_size << DMA_CR_MSIZE_POS) & DMA_CR_MSIZE_MASK) |
             (((uint32_t)cfg->periph_burst << DMA_CR_PBURST_POS) & DMA_CR_PBURST_MASK) |
             (((uint32_t)cfg->mem_burst << DMA_CR_MBURST_POS) & DMA_CR_MBURST_MASK);

    if (cfg->periph_inc) {
        cr_val |= DMA_CR_PINC_MASK;
    }
    if (cfg->mem_inc) {
        cr_val |= DMA_CR_MINC_MASK;
    }

    MH_REG_MOD(stream->cr,
               DMA_CR_CHSEL_MASK | DMA_CR_MBURST_MASK | DMA_CR_PBURST_MASK | DMA_CR_PL_MASK |
                   DMA_CR_MSIZE_MASK | DMA_CR_PSIZE_MASK | DMA_CR_MINC_MASK | DMA_CR_PINC_MASK |
                   DMA_CR_CIRC_MASK | DMA_CR_DIR_MASK,
               cr_val);

    fcr_val = ((uint32_t)cfg->fifo_thresh << DMA_FCR_FTH_POS) & DMA_FCR_FTH_MASK;
    if (cfg->fifo_enable) {
        fcr_val |= DMA_FCR_DMDIS_MASK;
    }
    MH_REG_MOD(stream->fcr, DMA_FCR_DMDIS_MASK | DMA_FCR_FTH_MASK, fcr_val);

    stream->ndtr = cfg->buffer_size;
    stream->par  = cfg->periph_addr;
    stream->m0ar = cfg->mem0_addr;

    return MH_OK;
}

void dma_enable(dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    MH_REG_SET(stream->cr, DMA_CR_EN_MASK);
}

void dma_disable(dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    MH_REG_CLR(stream->cr, DMA_CR_EN_MASK);
}

void dma_disable_wait(dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    if (stream == NULL) {
        return;
    }

    dma_disable(stream);
    while (dma_is_enabled(stream)) {
    }
}

bool dma_is_enabled(const dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    return (stream->cr & DMA_CR_EN_MASK) != 0UL;
}

#define DMA_CR_PFCTRL_MASK  MH_BIT(5U)
#define DMA_CR_PINCOS_MASK  MH_BIT(15U)
#define DMA_NDTR_COUNT_MASK (0xFFFFUL)

void dma_flow_ctrl_periph_enable(dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    if (stream != NULL) {
        MH_REG_SET(stream->cr, DMA_CR_PFCTRL_MASK);
    }
}

void dma_flow_ctrl_periph_disable(dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    if (stream != NULL) {
        MH_REG_CLR(stream->cr, DMA_CR_PFCTRL_MASK);
    }
}

void dma_periph_inc_offset_32bit_enable(dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    if (stream != NULL) {
        MH_REG_SET(stream->cr, DMA_CR_PINCOS_MASK);
    }
}

void dma_periph_inc_offset_32bit_disable(dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    if (stream != NULL) {
        MH_REG_CLR(stream->cr, DMA_CR_PINCOS_MASK);
    }
}

void dma_counter_set(dma_stream_reg_t *stream, uint16_t count)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    stream->ndtr = count;
}

uint16_t dma_counter_get(const dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    return (uint16_t)(stream->ndtr & DMA_NDTR_COUNT_MASK);
}

bool dma_flag_get(const dma_stream_reg_t *stream, uint32_t flag)
{
    dma_reg_t *ctrl;
    uint8_t    idx;
    uint32_t   shifted;

    MH_ASSERT(DMA_STREAM_VALID(stream));
    if (!dma_stream_resolve(stream, &ctrl, &idx)) {
        return false;
    }

    shifted = (flag & DMA_FLAG_ALL) << s_stream_flag_shift[idx & 0x03U];
    if (idx < 4U) {
        return (ctrl->lisr & shifted) != 0UL;
    }
    return (ctrl->hisr & shifted) != 0UL;
}

void dma_flag_clear(dma_stream_reg_t *stream, uint32_t flag)
{
    dma_reg_t *ctrl;
    uint8_t    idx;
    uint32_t   shifted;

    MH_ASSERT(DMA_STREAM_VALID(stream));
    if (!dma_stream_resolve(stream, &ctrl, &idx)) {
        return;
    }

    shifted = (flag & DMA_FLAG_ALL) << s_stream_flag_shift[idx & 0x03U];
    if (idx < 4U) {
        ctrl->lifcr = shifted;
    } else {
        ctrl->hifcr = shifted;
    }
}

void dma_it_enable(dma_stream_reg_t *stream, uint32_t it)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    MH_REG_SET(stream->cr, it & (DMA_IT_TC | DMA_IT_HT | DMA_IT_TE | DMA_IT_DME));
    if ((it & DMA_IT_FE) != 0UL) {
        MH_REG_SET(stream->fcr, DMA_IT_FE);
    }
}

void dma_it_disable(dma_stream_reg_t *stream, uint32_t it)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    MH_REG_CLR(stream->cr, it & (DMA_IT_TC | DMA_IT_HT | DMA_IT_TE | DMA_IT_DME));
    if ((it & DMA_IT_FE) != 0UL) {
        MH_REG_CLR(stream->fcr, DMA_IT_FE);
    }
}

#define DMA_CR_DBM_MASK    MH_BIT(18U)
#define DMA_CR_CT_MASK     MH_BIT(19U)
#define DMA_FCR_FS_POS     (3U)
#define DMA_FCR_FS_MASK    (0x7UL << DMA_FCR_FS_POS)

mh_status_t dma_double_buffer_config(dma_stream_reg_t *stream, uint32_t memory1_address,
                                    dma_memory_target_t first_target)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    if ((stream == NULL) || ((first_target != DMA_MEMORY_0) && (first_target != DMA_MEMORY_1))) {
        return MH_ERR_PARAM;
    }
    if (dma_is_enabled(stream)) {
        return MH_ERR_BUSY;
    }

    stream->m1ar = memory1_address;
    MH_REG_MOD(stream->cr, DMA_CR_CT_MASK, (first_target == DMA_MEMORY_1) ? DMA_CR_CT_MASK : 0UL);
    return MH_OK;
}

mh_status_t dma_double_buffer_enable(dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    if ((stream == NULL) || ((stream->cr & DMA_CR_DIR_MASK) == DMA_DIR_MEM_TO_MEM)) {
        return MH_ERR_PARAM;
    }
    if (dma_is_enabled(stream)) {
        return MH_ERR_BUSY;
    }

    MH_REG_SET(stream->cr, DMA_CR_DBM_MASK);
    return MH_OK;
}

mh_status_t dma_double_buffer_disable(dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    if (stream == NULL) {
        return MH_ERR_PARAM;
    }
    if (dma_is_enabled(stream)) {
        return MH_ERR_BUSY;
    }

    MH_REG_CLR(stream->cr, DMA_CR_DBM_MASK | DMA_CR_CT_MASK);
    return MH_OK;
}

mh_status_t dma_memory_address_set(dma_stream_reg_t *stream, dma_memory_target_t target,
                                   uint32_t address)
{
    uint32_t control;
    uint32_t target_bit;

    MH_ASSERT(DMA_STREAM_VALID(stream));
    if ((stream == NULL) || ((target != DMA_MEMORY_0) && (target != DMA_MEMORY_1))) {
        return MH_ERR_PARAM;
    }

    control = stream->cr;
    target_bit = (target == DMA_MEMORY_1) ? DMA_CR_CT_MASK : 0UL;
    if (((control & DMA_CR_EN_MASK) != 0UL) &&
        (((control & DMA_CR_DBM_MASK) == 0UL) || ((control & DMA_CR_CT_MASK) == target_bit))) {
        return MH_ERR_BUSY;
    }

    if (target == DMA_MEMORY_1) {
        stream->m1ar = address;
    } else {
        stream->m0ar = address;
    }
    return MH_OK;
}

dma_memory_target_t dma_memory_target_get(const dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    return ((stream->cr & DMA_CR_CT_MASK) != 0UL) ? DMA_MEMORY_1 : DMA_MEMORY_0;
}

uint8_t dma_fifo_status_get(const dma_stream_reg_t *stream)
{
    MH_ASSERT(DMA_STREAM_VALID(stream));
    return (uint8_t)MH_FIELD_GET(DMA_FCR_FS_MASK, DMA_FCR_FS_POS, stream->fcr);
}

bool dma_it_flag_get(const dma_stream_reg_t *stream, dma_it_mask_t it)
{
    const uint32_t cr_interrupts = DMA_IT_TC | DMA_IT_HT | DMA_IT_TE | DMA_IT_DME;
    uint32_t flags;

    MH_ASSERT(DMA_STREAM_VALID(stream));
    flags = ((uint32_t)it & stream->cr & cr_interrupts) << 1U;
    if ((it & stream->fcr & DMA_IT_FE) != 0UL) {
        flags |= DMA_FLAG_FE;
    }
    return dma_flag_get(stream, flags);
}
