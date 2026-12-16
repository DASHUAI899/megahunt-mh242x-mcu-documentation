/**
 * @file    main.c
 * @brief   DAC_OutTriangleWave example (DAC1=PA4, DAC2=PA5).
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

static void bsp_clock_init(void);
static void bsp_usart_init(uint32_t baudrate);
static void bsp_dac_init(void);

int main(void)
{
    rcc_clocks_t clocks;

    bsp_clock_init();
    delay_init();
    bsp_usart_init(115200);

    rcc_clocks_get(&clocks);
    bsp_log_info("\nSYSCLK: %3.1fMHz, HCLK: %3.1fMHz, PCLK1: %3.1fMHz, PCLK2: %3.1fMHz\n",
               (float)clocks.sysclk / 1000000.0f, (float)clocks.hclk / 1000000.0f,
               (float)clocks.pclk1 / 1000000.0f, (float)clocks.pclk2 / 1000000.0f);
    bsp_log_info("DAC_OutTriangleWave (DAC1: PA4, DAC2: PA5)\n");

    bsp_dac_init();

    while (1) {
        dac_sw_trigger_enable(DAC_CH_1);
        dac_sw_trigger_enable(DAC_CH_2);
    }
}

static void bsp_dac_init(void)
{
    gpio_cfg_t gpio_cfg;
    dac_cfg_t  dac_cfg;

    rcc_ahb1_clock_enable(RCC_AHB1_GPIOA);
    rcc_apb1_clock_enable(RCC_APB1_DAC);

    gpio_cfg_default(&gpio_cfg);
    gpio_cfg.pins = GPIO_PIN_4 | GPIO_PIN_5;
    gpio_cfg.mode = GPIO_MODE_ANALOG;
    gpio_cfg.pull = GPIO_PULL_NONE;
    gpio_init(GPIOA, &gpio_cfg);

    dac_cfg_default(&dac_cfg);
    dac_cfg.trigger              = DAC_TRIG_SOFTWARE;
    dac_cfg.wave                 = DAC_WAVE_TRIANGLE;
    dac_cfg.lfsr_amplitude       = DAC_AMP_4095;
    dac_cfg.output_buffer_enable = true;
    dac_init(DAC_CH_1, &dac_cfg);
    dac_init(DAC_CH_2, &dac_cfg);

    dac_enable(DAC_CH_1);
    dac_enable(DAC_CH_2);

    dac_data_set(DAC_CH_1, DAC_ALIGN_12B_L, 0x7FF0);
    dac_data_set(DAC_CH_2, DAC_ALIGN_12B_L, 0x7FF0);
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
