/**
 * @file    ccm_test.c
 * @brief   CCM DMA read/write verification across DMA2 streams and channels.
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

#include "ccm_test.h"

#define TEST_SIZE ((0xFFFFU - 0x07U) / 2U)

static uint8_t sram_buf[TEST_SIZE] __attribute__((aligned(4)));
static uint8_t ccm_buf1[TEST_SIZE] __attribute__((section(".ARM.__at_0x10000000"), aligned(4)));

static void ccm_dma_copy(dma_stream_reg_t *stream, uint8_t ch, uint32_t src, uint32_t dst,
                         uint16_t count, ccm_width_t width)
{
    dma_cfg_t cfg;

    rcc_ahb1_clock_enable(RCC_AHB1_DMA2);
    dma_deinit(stream);

    dma_cfg_default(&cfg);
    cfg.channel      = ch;
    cfg.periph_addr  = src;
    cfg.mem0_addr    = dst;
    cfg.dir          = DMA_DIR_MEM_TO_MEM;
    cfg.buffer_size  = count;
    cfg.periph_inc   = true;
    cfg.mem_inc      = true;
    cfg.mode         = DMA_MODE_NORMAL;
    cfg.priority     = DMA_PRIO_HIGH;
    cfg.fifo_enable  = false;
    cfg.fifo_thresh  = DMA_FIFO_THRESH_FULL;
    cfg.mem_burst    = DMA_BURST_SINGLE;
    cfg.periph_burst = DMA_BURST_SINGLE;

    if (width == BYTE_WIDTH) {
        cfg.periph_size = DMA_DATA_SIZE_BYTE;
        cfg.mem_size    = DMA_DATA_SIZE_BYTE;
    } else if (width == HALFWORD_WIDTH) {
        cfg.periph_size = DMA_DATA_SIZE_HALF;
        cfg.mem_size    = DMA_DATA_SIZE_HALF;
    } else {
        cfg.periph_size = DMA_DATA_SIZE_WORD;
        cfg.mem_size    = DMA_DATA_SIZE_WORD;
    }

    dma_init(stream, &cfg);
    dma_enable(stream);
    while (!dma_flag_get(stream, DMA_FLAG_TC)) {
    }
    dma_flag_clear(stream, DMA_FLAG_ALL);
}

static void ccm_run_width_sweep(dma_stream_reg_t *const streams[8], uint8_t *src, uint8_t *dst,
                                ccm_width_t width, const char *label)
{
    uint32_t i;
    uint32_t j;
    uint16_t count;

    if (width == BYTE_WIDTH) {
        count = (uint16_t)TEST_SIZE;
    } else if (width == HALFWORD_WIDTH) {
        count = (uint16_t)(TEST_SIZE / 2U);
    } else {
        count = (uint16_t)(TEST_SIZE / 4U);
    }

    bsp_log_info("%s\n", label);
    for (i = 0U; i < 8U; i++) {
        for (j = 0U; j < 8U; j++) {
            memset(dst, 0, TEST_SIZE);
            ccm_dma_copy(streams[i], (uint8_t)j, (uint32_t)src, (uint32_t)dst, count, width);
            if (memcmp(src, dst, TEST_SIZE) != 0) {
                bsp_log_err(">>>DMA2_Stream%u, DMA_Channel_%u, Test Fail\n", i, j);
                while (1) {
                }
            }
            bsp_log_info(">>>DMA2_Stream%u, DMA_Channel_%u Test >>> Success\n", i, j);
        }
    }
}

void CCM_Test(void)
{
    dma_stream_reg_t *const streams[8] = {
        DMA2_Stream0, DMA2_Stream1, DMA2_Stream2, DMA2_Stream3,
        DMA2_Stream4, DMA2_Stream5, DMA2_Stream6, DMA2_Stream7
    };
    uint32_t i;

    bsp_log_info("SRAM1(PeripheralBaseAddr) -> CCM1(Memory0BaseAddr)\n");
    for (i = 0U; i < TEST_SIZE; i++) {
        sram_buf[i] = (uint8_t)(0x5AU + i);
    }
    ccm_run_width_sweep(streams, sram_buf, ccm_buf1, BYTE_WIDTH, "Byte Width");
    ccm_run_width_sweep(streams, sram_buf, ccm_buf1, HALFWORD_WIDTH, "HalfWord Width");
    ccm_run_width_sweep(streams, sram_buf, ccm_buf1, WORD_WIDTH, "Word Width");

    bsp_log_info("\nCCM1(PeripheralBaseAddr) -> SRAM1(Memory0BaseAddr)\n");
    for (i = 0U; i < TEST_SIZE; i++) {
        ccm_buf1[i] = (uint8_t)(0x5AU + i);
    }
    ccm_run_width_sweep(streams, ccm_buf1, sram_buf, BYTE_WIDTH, "Byte Width");
    ccm_run_width_sweep(streams, ccm_buf1, sram_buf, HALFWORD_WIDTH, "HalfWord Width");
    ccm_run_width_sweep(streams, ccm_buf1, sram_buf, WORD_WIDTH, "Word Width");

    bsp_log_info("CCM DMA WriteRead Test PASS\n");
}
