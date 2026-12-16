/**
 * @file    main.c
 * @brief   Hardware CRC16 and CRC32 modes test example.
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

typedef struct {
    const char *name;
    crc_mode_t  mode;
    uint32_t    expected;
} crc_case_t;

static const crc_case_t crc_cases[] = {
    { "CRC_16_IBM",         CRC_MODE_16_IBM,         0xFA25UL },
    { "CRC_16_MAXIM",       CRC_MODE_16_MAXIM,       0x05DAUL },
    { "CRC_16_USB",         CRC_MODE_16_USB,         0x21DAUL },
    { "CRC_16_MODBUS",      CRC_MODE_16_MODBUS,      0xDE25UL },
    { "CRC_16_CCITT",       CRC_MODE_16_CCITT,       0x7399UL },
    { "CRC_16_CCITT_FALSE", CRC_MODE_16_CCITT_FALSE, 0x51AAUL },
    { "CRC_16_X25",         CRC_MODE_16_X25,         0x8F47UL },
    { "CRC_16_XMODEM",      CRC_MODE_16_XMODEM,      0xD56AUL },
    { "CRC_32",             CRC_MODE_32,             0xAF3A8209UL },
    { "CRC_32_MPEG2",       CRC_MODE_32_MPEG2,       0x8FDA23EBUL },
};

static const uint32_t test_word[1] = { 0x806DD1B5UL };

static void bsp_clock_init(void);
static void bsp_usart_init(uint32_t baudrate);

int main(void)
{
    rcc_clocks_t clocks;
    uint32_t     i;

    bsp_clock_init();
    delay_init();
    bsp_usart_init(115200);

    rcc_clocks_get(&clocks);
    bsp_log_info("\nSYSCLK: %3.1fMHz, HCLK: %3.1fMHz, PCLK1: %3.1fMHz, PCLK2: %3.1fMHz\n",
               (float)clocks.sysclk / 1000000.0f, (float)clocks.hclk / 1000000.0f,
               (float)clocks.pclk1 / 1000000.0f, (float)clocks.pclk2 / 1000000.0f);
    bsp_log_info("CRC Different Mode Test\n");

    rcc_ahb1_clock_enable(RCC_AHB1_CRC);

    for (i = 0; i < sizeof(crc_cases) / sizeof(crc_cases[0]); i++) {
        uint32_t res = crc_calc_block(crc_cases[i].mode, test_word, 1);
        if (res == crc_cases[i].expected) {
            bsp_log_info("%-20s PASS (0x%08X)\n", crc_cases[i].name, res);
        } else {
            bsp_log_err("%-20s FAIL (got 0x%08X, exp 0x%08X)\n",
                       crc_cases[i].name, res, crc_cases[i].expected);
        }
    }

    while (1) {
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
