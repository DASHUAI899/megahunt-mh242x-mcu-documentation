/**
 * @file    main.c
 * @brief   COMP_IntIO comparator interrupt example.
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
static void bsp_comp_init(void);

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
    bsp_log_info("COMP_IntIO: COMP1 Inp=PA0, Inm=PA3, Out=PA6\n");

    bsp_comp_init();

    while (1) {
    }
}

static void bsp_comp_init(void)
{
    gpio_cfg_t gpio_cfg;
    comp_cfg_t comp_cfg;
    exti_cfg_t exti_cfg;

    rcc_ahb1_clock_enable(RCC_AHB1_GPIOA);
    rcc_apb2_clock_enable(RCC_APB2_SYSCFG);

    gpio_cfg_default(&gpio_cfg);
    gpio_cfg.pins = GPIO_PIN_0 | GPIO_PIN_3;
    gpio_cfg.mode = GPIO_MODE_ANALOG;
    gpio_cfg.pull = GPIO_PULL_NONE;
    gpio_init(GPIOA, &gpio_cfg);

    gpio_af_set(GPIOA, GPIO_PIN_6, GPIO_AF6_COMP1);
    gpio_cfg_default(&gpio_cfg);
    gpio_cfg.pins  = GPIO_PIN_6;
    gpio_cfg.mode  = GPIO_MODE_AF;
    gpio_cfg.otype = GPIO_OTYPE_PP;
    gpio_cfg.speed = GPIO_SPEED_FAST;
    gpio_init(GPIOA, &gpio_cfg);

    comp_cfg_default(&comp_cfg);
    comp_cfg.input_p    = COMP_INP_0;
    comp_cfg.input_n    = COMP_INN_12;
    comp_cfg.hysteresis = COMP_HYST_NONE;
    comp_cfg.mode       = COMP_MODE_LOW;
    comp_cfg.output     = COMP_OUT_NONE;
    comp_cfg.polarity   = COMP_POL_NORMAL;
    comp_init(COMP_1, &comp_cfg);

    exti_cfg_default(&exti_cfg);
    exti_cfg.line    = EXTI_LINE_23;
    exti_cfg.mode    = EXTI_MODE_INTERRUPT;
    exti_cfg.trigger = EXTI_TRIG_RISING;
    exti_cfg.enable  = true;
    exti_init(&exti_cfg);

    nvic_irq_enable(COMP1_IRQn, 0, 0);
    comp_enable(COMP_1);
}

void COMP1_IRQHandler(void)
{
    if (exti_flag_get(EXTI_LINE_23)) {
        bsp_log_info("COMP1 EXTI_LINE_23 triggered\n");
        exti_flag_clear(EXTI_LINE_23);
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
