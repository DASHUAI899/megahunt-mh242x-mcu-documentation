/**
 * @file    main.c
 * @brief   ADC Single DMA Test (PC0 / CH10) example.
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

#include <stdio.h>
#include "bsp_delay.h"
#include "bsp_log.h"
#include "mh242x.h"

#define ADC_SAMPLE_CNT 50

static uint16_t adc_buf[ADC_SAMPLE_CNT];

static void bsp_clock_init(void);
static void bsp_usart_init(uint32_t baudrate);
static void bsp_adc_init(void);

int main(void)
{
    rcc_clocks_t clocks;
    uint32_t     i;

    bsp_clock_init();
    delay_init();
    bsp_usart_init(115200);
    bsp_adc_init();

    rcc_clocks_get(&clocks);
    bsp_log_info("\nSYSCLK: %3.1fMHz, HCLK: %3.1fMHz, PCLK1: %3.1fMHz, PCLK2: %3.1fMHz\n",
               (float)clocks.sysclk / 1000000.0f, (float)clocks.hclk / 1000000.0f,
               (float)clocks.pclk1 / 1000000.0f, (float)clocks.pclk2 / 1000000.0f);
    bsp_log_info("ADC Single DMA Test (PC0 / CH10)\n");

    for (i = 0; i < ADC_SAMPLE_CNT; i++) {
        adc_sw_start(ADC1);
        delay_ms(20);
        bsp_log_info("ADC[%02u]: 0x%03X\n", i, adc_buf[i]);
    }

    while (1) {
    }
}

static void bsp_adc_init(void)
{
    gpio_cfg_t       gpio_cfg;
    adc_common_cfg_t common_cfg;
    adc_cfg_t        adc_cfg;
    dma_cfg_t        dma_cfg;

    rcc_apb2_clock_enable(RCC_APB2_ADC1);
    rcc_ahb1_clock_enable(RCC_AHB1_DMA2);
    rcc_ahb1_clock_enable(RCC_AHB1_GPIOC);
    gpio_cfg_default(&gpio_cfg);
    gpio_cfg.pins = GPIO_PIN_0;
    gpio_cfg.mode = GPIO_MODE_ANALOG;
    gpio_cfg.pull = GPIO_PULL_NONE;
    gpio_init(GPIOC, &gpio_cfg);

    adc_common_cfg_default(&common_cfg);
    common_cfg.prescaler          = ADC_PRESCALER_DIV8;
    common_cfg.two_sampling_delay = ADC_TWO_SAMPLING_DELAY_20CYCLES;
    adc_common_init(&common_cfg);

    adc_cfg_default(&adc_cfg);
    adc_cfg.resolution      = ADC_RES_12B;
    adc_cfg.scan_mode       = false;
    adc_cfg.continuous_mode = false;
    adc_cfg.data_align      = ADC_ALIGN_RIGHT;
    adc_cfg.nbr_of_conv     = 1;
    adc_init(ADC1, &adc_cfg);

    dma_deinit(DMA2_Stream0);
    dma_cfg_default(&dma_cfg);
    dma_cfg.channel     = 0;
    dma_cfg.periph_addr = (uint32_t)&ADC1->dr;
    dma_cfg.mem0_addr   = (uint32_t)adc_buf;
    dma_cfg.dir         = DMA_DIR_PERIPH_TO_MEM;
    dma_cfg.buffer_size = ADC_SAMPLE_CNT;
    dma_cfg.mem_inc     = true;
    dma_cfg.periph_size = DMA_DATA_SIZE_HALF;
    dma_cfg.mem_size    = DMA_DATA_SIZE_HALF;
    dma_cfg.mode        = DMA_MODE_NORMAL;
    dma_init(DMA2_Stream0, &dma_cfg);
    dma_enable(DMA2_Stream0);

    adc_dma_last_transfer_enable(ADC1);
    adc_dma_enable(ADC1);
    adc_regular_channel_config(ADC1, ADC_CH_10, ADC_RANK_1, ADC_SAMPLETIME_480CYCLES);
    adc_enable(ADC1);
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

    rcc_lsi_enable();
    rcc_flag_wait(RCC_FLAG_LSIRDY, true);
    rcc_hsi_enable();
    rcc_flag_wait(RCC_FLAG_HSIRDY, true);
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
    usart_init(USART1, &usart_cfg);
    usart_enable(USART1);
}

int fputc(int c, FILE *f)
{
    (void)f;
    if (c == '\n') {
        while (!usart_flag_get(USART1, USART_FLAG_TC)) {
        }
        usart_data_send(USART1, '\r');
    }
    while (!usart_flag_get(USART1, USART_FLAG_TC)) {
    }
    usart_data_send(USART1, (uint8_t)c);
    return c;
}
