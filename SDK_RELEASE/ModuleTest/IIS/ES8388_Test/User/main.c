/**
 * @file    main.c
 * @brief   ES8388 I2S audio codec example.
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
#include "USART_Init.h"
#include "es8388.h"

static void system_clock_init(rcc_pll_src_t pll_src, uint32_t m, uint32_t n, uint32_t p, uint32_t q)
{
    rcc_pll_cfg_t pll;

    rcc_deinit();
    if (pll_src == RCC_PLL_SRC_HSE) {
        rcc_hsi_disable();
        rcc_hse_enable();
        rcc_flag_wait(RCC_FLAG_HSERDY, true);
    } else {
        rcc_hsi_enable();
        rcc_flag_wait(RCC_FLAG_HSIRDY, true);
    }

    rcc_pll_disable();
    rcc_flag_wait(RCC_FLAG_PLLRDY, false);

    FLASH->acr = FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_LATENCY_5WS;

    pll.source = pll_src;
    pll.m      = m;
    pll.n      = n;
    pll.p      = p;
    pll.q      = q;
    rcc_pll_config(&pll);

    rcc_pll_enable();
    rcc_flag_wait(RCC_FLAG_PLLRDY, true);

    rcc_sysclk_source_set(RCC_SYSCLK_SRC_PLL);
    while (rcc_sysclk_source_get() != RCC_SYSCLK_SRC_PLL) {
    }

    rcc_hclk_prescaler_set(RCC_HCLK_DIV1);
    rcc_pclk1_prescaler_set(RCC_PCLK_DIV4);
    rcc_pclk2_prescaler_set(RCC_PCLK_DIV2);
}

int main(void)
{
    rcc_clocks_t clocks;

    system_clock_init(RCC_PLL_SRC_HSI, 16, 336, 2, 7);
    nvic_priority_group_set(NVIC_PRIO_GROUP_2);
    UART_Configuration(115200);

    rcc_clocks_get(&clocks);
    bsp_log_info("SYSCLK:%u\n", clocks.sysclk);
    bsp_log_info("HCLK:%u\n", clocks.hclk);
    bsp_log_info("APB1:%u\n", clocks.pclk1);
    bsp_log_info("APB2:%u\n", clocks.pclk2);

    ES8388_Test();

    while (1) {
    }
}
