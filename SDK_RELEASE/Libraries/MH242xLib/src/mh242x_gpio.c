/**
 * @file    mh242x_gpio.c
 * @brief   General-Purpose I/O (GPIO) driver implementation for MH242x series MCUs.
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

#include "mh242x_gpio.h"
#include "mh242x_rcc.h"

static uint32_t gpio_rcc_bit_get(const gpio_reg_t *gpio)
{
    if (gpio == GPIOA) {
        return RCC_AHB1_GPIOA;
    } else if (gpio == GPIOB) {
        return RCC_AHB1_GPIOB;
    } else if (gpio == GPIOC) {
        return RCC_AHB1_GPIOC;
    } else if (gpio == GPIOD) {
        return RCC_AHB1_GPIOD;
    } else if (gpio == GPIOE) {
        return RCC_AHB1_GPIOE;
    } else if (gpio == GPIOF) {
        return RCC_AHB1_GPIOF;
    } else if (gpio == GPIOG) {
        return RCC_AHB1_GPIOG;
    } else if (gpio == GPIOH) {
        return RCC_AHB1_GPIOH;
    } else if (gpio == GPIOI) {
        return RCC_AHB1_GPIOI;
    } else if (gpio == GPIOJ) {
        return RCC_AHB1_GPIOJ;
    } else if (gpio == GPIOK) {
        return RCC_AHB1_GPIOK;
    }
    return 0UL;
}

void gpio_deinit(gpio_reg_t *gpio)
{
    uint32_t bit = gpio_rcc_bit_get(gpio);

    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    if (bit != 0UL) {
        rcc_ahb1_reset_enable(bit);
        rcc_ahb1_reset_disable(bit);
    }
}

void gpio_cfg_default(gpio_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    cfg->pins  = GPIO_PIN_ALL;
    cfg->mode  = GPIO_MODE_INPUT;
    cfg->otype = GPIO_OTYPE_PP;
    cfg->speed = GPIO_SPEED_LOW;
    cfg->pull  = GPIO_PULL_NONE;
}

void gpio_init(gpio_reg_t *gpio, const gpio_cfg_t *cfg)
{
    uint32_t pin_idx;

    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    MH_ASSERT(cfg != NULL);
    if ((gpio == NULL) || (cfg == NULL)) {
        return;
    }

    for (pin_idx = 0U; pin_idx < 16U; pin_idx++) {
        uint32_t pin_mask = MH_BIT(pin_idx);
        uint32_t shift2   = pin_idx * 2U;

        if ((cfg->pins & pin_mask) == 0UL) {
            continue;
        }

        MH_REG_MOD(gpio->moder, (0x3UL << shift2), ((uint32_t)cfg->mode << shift2));

        if ((cfg->mode == GPIO_MODE_OUTPUT) || (cfg->mode == GPIO_MODE_AF)) {
            MH_REG_MOD(gpio->ospeedr, (0x3UL << shift2), ((uint32_t)cfg->speed << shift2));
            MH_REG_MOD(gpio->otyper, pin_mask, ((uint32_t)cfg->otype << pin_idx));
        }

        MH_REG_MOD(gpio->pupdr, (0x3UL << shift2), ((uint32_t)cfg->pull << shift2));
    }
}

void gpio_af_set(gpio_reg_t *gpio, gpio_pin_mask_t pins, gpio_af_t af)
{
    uint32_t pin_idx;
    uint8_t  af_val = (uint8_t)af;

    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    if (gpio == NULL) {
        return;
    }

    for (pin_idx = 0U; pin_idx < 16U; pin_idx++) {
        uint32_t reg_idx;
        uint32_t shift4;
        uint8_t  af0;
        uint8_t  af1;

        if ((pins & MH_BIT(pin_idx)) == 0UL) {
            continue;
        }

        /* Handle MH242x extended alternate function bank (bit 4 set -> AFR1) */
        if ((af_val & 0x10U) != 0U) {
            af1 = (uint8_t)(af_val & 0x0FU);
            if ((gpio == GPIOA) && ((pin_idx == 8U) || (pin_idx >= 13U))) {
                af0 = 0x02U;
            } else if ((gpio == GPIOB) && ((pin_idx == 3U) || (pin_idx == 4U))) {
                af0 = 0x0AU;
            } else if ((gpio == GPIOC) && (pin_idx == 9U)) {
                af0 = 0x06U;
            } else if ((gpio == GPIOE) && (pin_idx >= 2U) && (pin_idx <= 6U)) {
                af0 = 0x01U;
            } else {
                af0 = 0x00U;
            }
        } else {
            af0 = (uint8_t)(af_val & 0x0FU);
            af1 = 0x00U;
        }

        reg_idx = pin_idx >> 3U;
        shift4  = (pin_idx & 0x07U) * 4U;

        MH_REG_MOD(gpio->afr[reg_idx], (0xFUL << shift4), ((uint32_t)af0 << shift4));
        MH_REG_MOD(gpio->afr1[reg_idx], (0xFUL << shift4), ((uint32_t)af1 << shift4));
    }
}

void gpio_pin_set(gpio_reg_t *gpio, gpio_pin_mask_t pins)
{
    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    gpio->bsrr = (pins & GPIO_PIN_ALL);
}

void gpio_pin_reset(gpio_reg_t *gpio, gpio_pin_mask_t pins)
{
    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    gpio->bsrr = ((pins & GPIO_PIN_ALL) << 16U);
}

void gpio_pin_toggle(gpio_reg_t *gpio, gpio_pin_mask_t pins)
{
    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    gpio->odr ^= (pins & GPIO_PIN_ALL);
}

void gpio_pin_write(gpio_reg_t *gpio, gpio_pin_mask_t pins, bool level)
{
    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    if (level) {
        gpio_pin_set(gpio, pins);
    } else {
        gpio_pin_reset(gpio, pins);
    }
}

bool gpio_pin_read(const gpio_reg_t *gpio, gpio_pin_mask_t pin)
{
    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    return (gpio->idr & pin) != 0UL;
}

uint16_t gpio_port_read(const gpio_reg_t *gpio)
{
    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    return (uint16_t)(gpio->idr & GPIO_PIN_ALL);
}

void gpio_port_write(gpio_reg_t *gpio, uint16_t value)
{
    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    gpio->odr = value;
}

bool gpio_output_pin_read(const gpio_reg_t *gpio, gpio_pin_mask_t pin)
{
    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    return (gpio->odr & pin) != 0UL;
}

uint16_t gpio_output_port_read(const gpio_reg_t *gpio)
{
    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    return (uint16_t)(gpio->odr & GPIO_PIN_ALL);
}

bool gpio_pin_lock(gpio_reg_t *gpio, gpio_pin_mask_t pins)
{
    const uint32_t lock_key = MH_BIT(16U);
    const uint32_t pin_mask = pins & GPIO_PIN_ALL;
    const uint32_t lock_mask = lock_key | pin_mask;

    MH_ASSERT(GPIO_INSTANCE_VALID(gpio));
    if (pin_mask == 0UL) {
        return false;
    }
    if ((gpio->lckr & lock_key) == 0UL) {
        gpio->lckr = lock_mask;
        gpio->lckr = pin_mask;
        gpio->lckr = lock_mask;
        (void)gpio->lckr;
    }
    return (gpio->lckr & lock_mask) == lock_mask;
}
