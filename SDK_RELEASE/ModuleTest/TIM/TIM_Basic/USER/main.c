/**
 * @file    main.c
 * @brief   TIM2 1-second periodic update interrupt example.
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

static void rcc_clk_config(void);
static void uart_config(uint32_t baud);
static void uart_nvic_config(void);
static void tim_config(void);

int main(void)
{
    rcc_clocks_t clocks;

    rcc_clk_config();
    delay_init();
    uart_nvic_config();
    uart_config(115200);

    rcc_clocks_get(&clocks);
    bsp_log_info("\n");
    bsp_log_info("SYSCLK: %3.1fMhz, HCLK: %3.1fMhz, PCLK1: %3.1fMhz, PCLK2: %3.1fMhz\n",
                 (float)clocks.sysclk / 1000000.0f, (float)clocks.hclk / 1000000.0f,
                 (float)clocks.pclk1 / 1000000.0f, (float)clocks.pclk2 / 1000000.0f);
    bsp_log_info("TIM Basic - Timed for 1 second\n");

    tim_config();

    while (1) {
    }
}

void TIM2_IRQHandler(void)
{
    if (tim_it_flag_get(TIM2, TIM_IT_UPDATE)) {
        bsp_log_info("TIM2_IRQHandler\n");
        tim_it_flag_clear(TIM2, TIM_IT_UPDATE);
    }
}

static void tim_config(void)
{
    rcc_clocks_t   clocks;
    tim_base_cfg_t base;

    rcc_clocks_get(&clocks);
    rcc_apb1_clock_enable(RCC_APB1_TIM2);

    tim_base_cfg_default(&base);
    base.period       = 9999;
    base.prescaler    = (uint16_t)((clocks.pclk1 * 2UL) / 10000UL - 1UL);
    base.counter_mode = TIM_COUNTER_UP;
    base.clock_div    = TIM_CKD_DIV1;
    tim_base_init(TIM2, &base);

    tim_it_enable(TIM2, TIM_IT_UPDATE);
    tim_enable(TIM2);

    nvic_irq_enable(TIM2_IRQn, 0, 0);
}

static void rcc_clk_config(void)
{
    rcc_pll_cfg_t pll;

    rcc_deinit();
    rcc_hse_enable();
    rcc_flag_wait(RCC_FLAG_HSERDY, true);

    rcc_pll_disable();
    rcc_flag_wait(RCC_FLAG_PLLRDY, false);

    FLASH->acr = FLASH_ACR_LATENCY_7WS;

    pll.source = RCC_PLL_SRC_HSE;
    pll.m      = 25;
    pll.n      = 240 * 2;
    pll.p      = 2;
    pll.q      = 2;
    rcc_pll_config(&pll);

    rcc_pll_enable();
    rcc_flag_wait(RCC_FLAG_PLLRDY, true);

    rcc_sysclk_source_set(RCC_SYSCLK_SRC_PLL);
    rcc_hclk_prescaler_set(RCC_HCLK_DIV1);
    rcc_pclk1_prescaler_set(RCC_PCLK_DIV2);
    rcc_pclk2_prescaler_set(RCC_PCLK_DIV1);

    rcc_lsi_enable();
    rcc_flag_wait(RCC_FLAG_LSIRDY, true);
    rcc_hsi_enable();
    rcc_flag_wait(RCC_FLAG_HSIRDY, true);
}

static void uart_config(uint32_t baud)
{
    gpio_cfg_t  gpio;
    usart_cfg_t usart;

    rcc_apb2_clock_enable(RCC_APB2_USART1);
    rcc_ahb1_clock_enable(RCC_AHB1_GPIOA);

    gpio_af_set(GPIOA, GPIO_PIN_9 | GPIO_PIN_10, GPIO_AF7_USART1);

    gpio_cfg_default(&gpio);
    gpio.pins  = GPIO_PIN_9 | GPIO_PIN_10;
    gpio.mode  = GPIO_MODE_AF;
    gpio.otype = GPIO_OTYPE_PP;
    gpio.speed = GPIO_SPEED_FAST;
    gpio.pull  = GPIO_PULL_UP;
    gpio_init(GPIOA, &gpio);

    usart_cfg_default(&usart);
    usart.baudrate = baud;
    usart_init(USART1, &usart);
    usart_it_enable(USART1, USART_IT_RXNE);
    usart_enable(USART1);
}

static void uart_nvic_config(void)
{
    nvic_irq_enable(USART1_IRQn, 0, 0);
}

void USART1_IRQHandler(void)
{
    if (usart_it_flag_get(USART1, USART_IT_RXNE)) {
        uint16_t ch = usart_data_recv(USART1);
        bsp_log_info("accept char :%c\n", ch);
    }
}

static int ser_put_char(int ch)
{
    while (!usart_flag_get(USART1, USART_FLAG_TC)) {
    }
    usart_data_send(USART1, (uint8_t)ch);
    return ch;
}

int fputc(int c, FILE *f)
{
    (void)f;
    if (c == '\n') {
        ser_put_char('\r');
    }
    return ser_put_char(c);
}
