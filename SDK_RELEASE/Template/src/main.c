/**
 * @file    main.c
 * @brief   MH242x multi-IDE template project (USART1 DMA + IDLE receive demo, PA9/PA10).
 *          Supports Keil MDK (AC5/AC6), IAR EWARM, and GNU ARM GCC (CMake/Make).
 *
 * Copyright (c) 2026 Megahunt Microelectronics Co., Ltd.
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>
#include <string.h>
#include "bsp_delay.h"
#include "bsp_log.h"
#include "mh242x.h"

#define TEST_USART           USART1
#define USART_RX_DMA_STREAM  DMA2_Stream2
#define USART_RX_DMA_CHANNEL 4
#define USART_RX_BUF_SIZE    256

static uint8_t           rx_dma_buf[USART_RX_BUF_SIZE];
static uint8_t           rx_frame_buf[USART_RX_BUF_SIZE];
static volatile uint16_t rx_frame_len;
static volatile bool     rx_frame_ready;
static volatile uint32_t rx_drop_cnt;

static void bsp_clock_init(void);
static void bsp_nvic_init(void);
static void bsp_usart_init(uint32_t baudrate);
static void bsp_usart_rx_dma_init(void);
static void bsp_usart_putc(uint8_t ch);

int main(void)
{
    rcc_clocks_t clocks;

    bsp_clock_init();
    delay_init();
    bsp_nvic_init();
    bsp_usart_init(115200);

    rcc_clocks_get(&clocks);
    bsp_log_info("\nSYSCLK: %3.1fMHz, HCLK: %3.1fMHz, PCLK1: %3.1fMHz, PCLK2: %3.1fMHz\n",
                 (float)clocks.sysclk / 1000000.0f,
                 (float)clocks.hclk / 1000000.0f,
                 (float)clocks.pclk1 / 1000000.0f,
                 (float)clocks.pclk2 / 1000000.0f);
    bsp_log_info("USART1 DMA + IDLE Test (PA9/PA10, max %d bytes)\n", USART_RX_BUF_SIZE);

    while (1) {
        if (rx_frame_ready) {
            uint16_t len = rx_frame_len;
            uint16_t i;

            bsp_log_info("RX(%u):", len);
            for (i = 0; i < len; i++) {
                bsp_log_info(" %02X", rx_frame_buf[i]);
            }
            bsp_log_info("\n");

            if (rx_drop_cnt > 0) {
                bsp_log_err("dropped: %u\n", (unsigned)rx_drop_cnt);
            }
            rx_frame_ready = false;
        }
    }
}

static void bsp_clock_init(void)
{
    rcc_pll_cfg_t pll_cfg;

    rcc_deinit();

    rcc_hse_enable();
    rcc_flag_wait(RCC_FLAG_HSERDY, true);

    rcc_pll_disable();
    rcc_flag_wait(RCC_FLAG_PLLRDY, false);

    FLASH->acr = FLASH_ACR_LATENCY_7WS;

    rcc_pll_cfg_default(&pll_cfg);
    pll_cfg.source = RCC_PLL_SRC_HSE;
    pll_cfg.m      = 25;
    pll_cfg.n      = 480;
    pll_cfg.p      = 2;
    pll_cfg.q      = 2;
    rcc_pll_config(&pll_cfg);

    rcc_pll_enable();
    rcc_flag_wait(RCC_FLAG_PLLRDY, true);

    rcc_hclk_prescaler_set(RCC_HCLK_DIV1);
    rcc_pclk1_prescaler_set(RCC_PCLK_DIV2);
    rcc_pclk2_prescaler_set(RCC_PCLK_DIV1);
    rcc_sysclk_source_set(RCC_SYSCLK_SRC_PLL);
    while (rcc_sysclk_source_get() != RCC_SYSCLK_SRC_PLL) {
    }
    SystemCoreClockUpdate();

    rcc_lsi_enable();
    rcc_flag_wait(RCC_FLAG_LSIRDY, true);
    rcc_hsi_enable();
    rcc_flag_wait(RCC_FLAG_HSIRDY, true);
}

static void bsp_nvic_init(void)
{
    nvic_irq_enable(USART1_IRQn, 0, 0);
}

static void bsp_usart_rx_dma_init(void)
{
    dma_cfg_t dma_cfg;

    rcc_ahb1_clock_enable(RCC_AHB1_DMA2);
    dma_deinit(USART_RX_DMA_STREAM);

    dma_cfg_default(&dma_cfg);
    dma_cfg.channel     = USART_RX_DMA_CHANNEL;
    dma_cfg.periph_addr = (uint32_t)&TEST_USART->dr;
    dma_cfg.mem0_addr   = (uint32_t)rx_dma_buf;
    dma_cfg.dir         = DMA_DIR_PERIPH_TO_MEM;
    dma_cfg.buffer_size = USART_RX_BUF_SIZE;
    dma_cfg.mem_inc     = true;
    dma_cfg.periph_size = DMA_DATA_SIZE_BYTE;
    dma_cfg.mem_size    = DMA_DATA_SIZE_BYTE;
    dma_cfg.mode        = DMA_MODE_NORMAL;
    dma_cfg.priority    = DMA_PRIO_HIGH;
    dma_init(USART_RX_DMA_STREAM, &dma_cfg);

    dma_enable(USART_RX_DMA_STREAM);
}

static void bsp_usart_init(uint32_t baudrate)
{
    gpio_cfg_t  gpio_cfg;
    usart_cfg_t usart_cfg;

    rcc_apb2_clock_enable(RCC_APB2_USART1);
    rcc_ahb1_clock_enable(RCC_AHB1_GPIOA);

    gpio_af_set(GPIOA, GPIO_PIN_9 | GPIO_PIN_10, GPIO_AF7_USART1);

    gpio_cfg_default(&gpio_cfg);
    gpio_cfg.pins  = GPIO_PIN_9 | GPIO_PIN_10;
    gpio_cfg.mode  = GPIO_MODE_AF;
    gpio_cfg.otype = GPIO_OTYPE_PP;
    gpio_cfg.speed = GPIO_SPEED_FAST;
    gpio_cfg.pull  = GPIO_PULL_UP;
    gpio_init(GPIOA, &gpio_cfg);

    usart_cfg_default(&usart_cfg);
    usart_cfg.baudrate = baudrate;
    usart_init(TEST_USART, &usart_cfg);

    usart_flag_clear_idle(TEST_USART);
    bsp_usart_rx_dma_init();

    usart_it_disable(TEST_USART, USART_IT_RXNE);
    usart_it_enable(TEST_USART, USART_IT_IDLE);
    usart_dma_enable(TEST_USART, USART_DMA_RX);
    usart_enable(TEST_USART);
}

void USART1_IRQHandler(void)
{
    if (usart_it_flag_get(TEST_USART, USART_IT_IDLE)) {
        uint16_t len;

        usart_flag_clear_idle(TEST_USART);
        dma_disable_wait(USART_RX_DMA_STREAM);

        len = USART_RX_BUF_SIZE - dma_counter_get(USART_RX_DMA_STREAM);
        if (len > 0) {
            if (!rx_frame_ready) {
                memcpy(rx_frame_buf, rx_dma_buf, len);
                rx_frame_len   = len;
                rx_frame_ready = true;
            } else {
                rx_drop_cnt++;
            }
        }

        dma_flag_clear(USART_RX_DMA_STREAM, DMA_FLAG_ALL);
        dma_counter_set(USART_RX_DMA_STREAM, USART_RX_BUF_SIZE);
        dma_enable(USART_RX_DMA_STREAM);
    }
}

static void bsp_usart_putc(uint8_t ch)
{
    if (ch == '\n') {
        while (!usart_flag_get(TEST_USART, USART_FLAG_TC)) {
        }
        usart_data_send(TEST_USART, '\r');
    }
    while (!usart_flag_get(TEST_USART, USART_FLAG_TC)) {
    }
    usart_data_send(TEST_USART, ch);
}

/* Cross-compiler printf retargeting (Keil AC5/AC6, IAR EWARM, GNU GCC newlib) */
#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
int _write(int fd, char *ptr, int len)
{
    int i;
    (void)fd;
    for (i = 0; i < len; i++) {
        bsp_usart_putc((uint8_t)ptr[i]);
    }
    return len;
}
#elif defined(__ICCARM__)
#include <LowLevelIOInterface.h>
size_t __write(int handle, const unsigned char *buffer, size_t size)
{
    size_t i;
    if (buffer == NULL) {
        return 0;
    }
    if ((handle != _LLIO_STDOUT) && (handle != _LLIO_STDERR)) {
        return _LLIO_ERROR;
    }
    for (i = 0; i < size; i++) {
        bsp_usart_putc(buffer[i]);
    }
    return size;
}
#else
/* Keil MDK (Arm Compiler 5 / Arm Compiler 6 with MicroLIB) */
int fputc(int c, FILE *f)
{
    (void)f;
    bsp_usart_putc((uint8_t)c);
    return c;
}
#endif
