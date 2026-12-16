/**
 * @file    main.c
 * @brief   RTC calendar and 1-second wakeup interrupt example.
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

static const uint8_t s_month_table[12] = {0, 3, 3, 6, 1, 4, 6, 2, 5, 0, 3, 5};
static const char   *s_weekday_names[7] = {
    "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"
};

static void    rcc_clk_config(void);
static void    uart_config(uint32_t baud);
static void    uart_nvic_config(void);
static void    rtc_app_init(void);
static void    time_display(void);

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
    bsp_log_info("RTC Calendar Test\n");

    rtc_app_init();
    time_display();

    while (1) {
        delay_ms(1000);
        time_display();
        delay_ms(1000);
    }
}

void RTC_WKUP_IRQHandler(void)
{
    if (rtc_flag_get(RTC_FLAG_WUTF)) {
        rtc_flag_clear(RTC_FLAG_WUTF);
    }
    exti_it_flag_clear(EXTI_LINE_22);
}

void RTC_Alarm_IRQHandler(void)
{
    if (rtc_flag_get(RTC_FLAG_ALRAF)) {
        rtc_flag_clear(RTC_FLAG_ALRAF);
    }
    exti_it_flag_clear(EXTI_LINE_17);
}

static uint8_t rtc_calc_weekday(uint8_t year, uint8_t month, uint8_t day)
{
    uint16_t val;
    uint8_t  y = (uint8_t)(year + 100U);

    val = (uint16_t)((y + (y / 4U)) % 7U) + day + s_month_table[month - 1U];
    if (((y % 4U) == 0U) && (month < 3U)) {
        val--;
    }
    return ((val % 7U) == 0U) ? 7U : (uint8_t)(val % 7U);
}

static void rtc_set_datetime(uint8_t year, uint8_t month, uint8_t date,
                             uint8_t hour, uint8_t min, uint8_t sec)
{
    rtc_date_t d;
    rtc_time_t t;

    d.year    = year;
    d.month   = month;
    d.date    = date;
    d.weekday = rtc_calc_weekday(year, month, date);

    t.hours   = hour;
    t.minutes = min;
    t.seconds = sec;
    t.am_pm   = (hour > 12U) ? RTC_PM : RTC_AM;

    rtc_date_set(RTC_FORMAT_BIN, &d);
    rtc_time_set(RTC_FORMAT_BIN, &t);
}

static void rtc_wakeup_config(rtc_wakeup_clk_t clk, uint16_t reload)
{
    exti_cfg_t exti;

    rtc_wakeup_disable();
    rtc_wakeup_clock_set(clk);
    rtc_wakeup_counter_set(reload);

    rtc_flag_clear(RTC_FLAG_WUTF);
    exti_it_flag_clear(EXTI_LINE_22);

    rtc_it_enable(RTC_IT_WUT);
    rtc_wakeup_enable();

    exti_cfg_default(&exti);
    exti.line    = EXTI_LINE_22;
    exti.mode    = EXTI_MODE_INTERRUPT;
    exti.trigger = EXTI_TRIG_RISING;
    exti.enable  = true;
    exti_init(&exti);

    nvic_irq_enable(RTC_WKUP_IRQn, 2, 2);
}

static void rtc_app_init(void)
{
    rtc_cfg_t cfg;

    rcc_apb1_clock_enable(RCC_APB1_PWR);
    pwr_backup_access_enable();

    if (rtc_backup_read(0) != 0x5555UL) {
        rcc_lse_enable();
        rcc_flag_wait(RCC_FLAG_LSERDY, true);

        rcc_rtc_clock_source_set(RCC_RTC_CLK_LSE);
        rcc_rtc_clock_enable();

        rtc_cfg_default(&cfg);
        cfg.async_prediv = 0x7F;
        cfg.sync_prediv  = 0xFF;
        cfg.hour_format  = RTC_HOUR_FORMAT_24;
        rtc_init(&cfg);

        rtc_set_datetime(17, 8, 30, 13, 2, 30);
        rtc_backup_write(0, 0x5555UL);
    }

    rtc_wakeup_config(RTC_WAKEUP_CLK_CK_SPRE_16BIT, 0);
}

static void time_display(void)
{
    rtc_date_t d;
    rtc_time_t t;
    uint8_t    wd;

    rtc_date_get(RTC_FORMAT_BIN, &d);
    rtc_time_get(RTC_FORMAT_BIN, &t);

    wd = (d.weekday >= 1U && d.weekday <= 7U) ? (uint8_t)(d.weekday - 1U) : 0U;
    bsp_log_info("Date:20%d-%d-%d\n", d.year, d.month, d.date);
    bsp_log_info("Time:  :%d:%d:%d \n", t.hours, t.minutes, t.seconds);
    bsp_log_info("Week: %s\n", s_weekday_names[wd]);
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
