/**
 * @file    main.c
 * @brief   CANFD_LoopBack test example.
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
#include "can.h"
#include "bsp_delay.h"
#include "bsp_log.h"
#include "mh242x.h"

#define SEND_CANFD 2 /* 2: CANFD BRS, 1: CANFD, 0: Classic CAN */

static void    bsp_clock_init(void);
static void    bsp_usart_init(uint32_t baudrate);
static uint8_t bsp_uart_get_cmd(void);

int main(void)
{
    rcc_clocks_t clocks;
    uint8_t      buf[64];
    uint8_t      i;

    bsp_clock_init();
    delay_init();
    bsp_usart_init(115200);

    rcc_clocks_get(&clocks);
    bsp_log_info("\nSYSCLK: %3.1fMHz, HCLK: %3.1fMHz, PCLK1: %3.1fMHz, PCLK2: %3.1fMHz\n",
               (float)clocks.sysclk / 1000000.0f, (float)clocks.hclk / 1000000.0f,
               (float)clocks.pclk1 / 1000000.0f, (float)clocks.pclk2 / 1000000.0f);
    bsp_log_info("CANFD_LoopBack Test (send 's' via USART1 to transmit)\n");

    bsp_can_init(CAN_SJW_1TQ, CAN_BS1_15TQ, CAN_BS2_4TQ, 12, CAN_MODE_LOOPBACK);
    bsp_canfd_init(CAN1, true);

    while (1) {
        if (bsp_uart_get_cmd() == 's') {
            uint8_t res;
            for (i = 0; i < 64; i++) {
                buf[i] = (uint8_t)(0x5A + i);
            }
#if SEND_CANFD == 2
            res = bsp_can_send(CAN1, 0x12, 0, CAN_ID_STD, CAN_RTR_DATA, 64, buf, 1, 1, 0);
#elif SEND_CANFD == 1
            res = bsp_can_send(CAN1, 0x12, 0, CAN_ID_STD, CAN_RTR_DATA, 64, buf, 1, 0, 0);
#else
            res = bsp_can_send(CAN1, 0x12, 0, CAN_ID_STD, CAN_RTR_DATA, 8, buf, 0, 0, 0);
#endif
            bsp_log_err("CAN TX %s\n", (res == 0) ? "OK" : "FAIL");
        }
    }
}

static uint8_t bsp_uart_get_cmd(void)
{
    if (usart_flag_get(USART1, USART_FLAG_RXNE)) {
        return (uint8_t)usart_data_recv(USART1);
    }
    return 0;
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
