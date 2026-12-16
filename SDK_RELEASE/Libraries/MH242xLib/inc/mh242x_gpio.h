/**
 * @file    mh242x_gpio.h
 * @brief   General-Purpose I/O (GPIO) driver interface for MH242x series MCUs.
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

#ifndef MH242X_GPIO_H
#define MH242X_GPIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Valid GPIO port instances */
#define GPIO_INSTANCE_VALID(x)                                                                 \
    (((x) == GPIOA) || ((x) == GPIOB) || ((x) == GPIOC) || ((x) == GPIOD) || ((x) == GPIOE) || \
     ((x) == GPIOF) || ((x) == GPIOG) || ((x) == GPIOH) || ((x) == GPIOI) || ((x) == GPIOJ) || \
     ((x) == GPIOK))

/* GPIO pin bitmasks (combinable with '|') */
#define GPIO_PIN_0         (0x0001U)
#define GPIO_PIN_1         (0x0002U)
#define GPIO_PIN_2         (0x0004U)
#define GPIO_PIN_3         (0x0008U)
#define GPIO_PIN_4         (0x0010U)
#define GPIO_PIN_5         (0x0020U)
#define GPIO_PIN_6         (0x0040U)
#define GPIO_PIN_7         (0x0080U)
#define GPIO_PIN_8         (0x0100U)
#define GPIO_PIN_9         (0x0200U)
#define GPIO_PIN_10        (0x0400U)
#define GPIO_PIN_11        (0x0800U)
#define GPIO_PIN_12        (0x1000U)
#define GPIO_PIN_13        (0x2000U)
#define GPIO_PIN_14        (0x4000U)
#define GPIO_PIN_15        (0x8000U)
#define GPIO_PIN_ALL       (0xFFFFU)
typedef uint32_t gpio_pin_mask_t;

/**
 * @brief GPIO alternate function selection (standard AF0..AF15 and extended AF16..AF25).
 */
typedef enum {
    GPIO_AF_0        = 0x00U,
    GPIO_AF_1        = 0x01U,
    GPIO_AF_2        = 0x02U,
    GPIO_AF_3        = 0x03U,
    GPIO_AF_4        = 0x04U,
    GPIO_AF_5        = 0x05U,
    GPIO_AF_6        = 0x06U,
    GPIO_AF_7        = 0x07U,
    GPIO_AF_8        = 0x08U,
    GPIO_AF_9        = 0x09U,
    GPIO_AF_10       = 0x0AU,
    GPIO_AF_11       = 0x0BU,
    GPIO_AF_12       = 0x0CU,
    GPIO_AF_13       = 0x0DU,
    GPIO_AF_14       = 0x0EU,
    GPIO_AF_15       = 0x0FU,
    GPIO_AF_16       = 0x10U,
    GPIO_AF_17       = 0x11U,
    GPIO_AF_18       = 0x12U,
    GPIO_AF_19       = 0x13U,
    GPIO_AF_20       = 0x14U,
    GPIO_AF_21       = 0x15U,
    GPIO_AF_22       = 0x16U,
    GPIO_AF_23       = 0x17U,
    GPIO_AF_24       = 0x18U,
    GPIO_AF_25       = 0x19U,

    /* AF0 peripheral aliases */
    GPIO_AF0_RTC_50HZ  = GPIO_AF_0,
    GPIO_AF0_MCO       = GPIO_AF_0,
    GPIO_AF0_TAMPER    = GPIO_AF_0,
    GPIO_AF0_SWJ       = GPIO_AF_0,
    GPIO_AF0_TRACE     = GPIO_AF_0,

    /* AF1 peripheral aliases */
    GPIO_AF1_TIM1      = GPIO_AF_1,
    GPIO_AF1_TIM2      = GPIO_AF_1,

    /* AF2 peripheral aliases */
    GPIO_AF2_TIM3      = GPIO_AF_2,
    GPIO_AF2_TIM4      = GPIO_AF_2,
    GPIO_AF2_TIM5      = GPIO_AF_2,

    /* AF3 peripheral aliases */
    GPIO_AF3_TIM8      = GPIO_AF_3,
    GPIO_AF3_TIM9      = GPIO_AF_3,
    GPIO_AF3_TIM10     = GPIO_AF_3,
    GPIO_AF3_TIM11     = GPIO_AF_3,

    /* AF4 peripheral aliases */
    GPIO_AF4_I2C1      = GPIO_AF_4,
    GPIO_AF4_I2C2      = GPIO_AF_4,
    GPIO_AF4_I2C3      = GPIO_AF_4,

    /* AF5 peripheral aliases */
    GPIO_AF5_SPI1      = GPIO_AF_5,
    GPIO_AF5_SPI2      = GPIO_AF_5,
    GPIO_AF5_SPI3      = GPIO_AF_5,
    GPIO_AF5_SPI4      = GPIO_AF_5,
    GPIO_AF5_SPI5      = GPIO_AF_5,
    GPIO_AF5_SPI6      = GPIO_AF_5,
    GPIO_AF5_QSPI      = GPIO_AF_5,

    /* AF6 peripheral aliases */
    GPIO_AF6_SPI1      = GPIO_AF_6,
    GPIO_AF6_SPI2      = GPIO_AF_6,
    GPIO_AF6_SPI3      = GPIO_AF_6,
    GPIO_AF6_SPI4      = GPIO_AF_6,
    GPIO_AF6_SPI5      = GPIO_AF_6,
    GPIO_AF6_SAI1      = GPIO_AF_6,
    GPIO_AF6_I2S2EXT   = GPIO_AF_6,
    GPIO_AF6_COMP1     = GPIO_AF_6,

    /* AF7 peripheral aliases */
    GPIO_AF7_USART1    = GPIO_AF_7,
    GPIO_AF7_USART2    = GPIO_AF_7,
    GPIO_AF7_USART3    = GPIO_AF_7,
    GPIO_AF7_SPI3      = GPIO_AF_7,
    GPIO_AF7_QSPI      = GPIO_AF_7,
    GPIO_AF7_I2S3EXT   = GPIO_AF_7,

    /* AF8 peripheral aliases */
    GPIO_AF8_UART4     = GPIO_AF_8,
    GPIO_AF8_UART5     = GPIO_AF_8,
    GPIO_AF8_USART6    = GPIO_AF_8,
    GPIO_AF8_UART7     = GPIO_AF_8,
    GPIO_AF8_UART8     = GPIO_AF_8,
    GPIO_AF8_OSPI      = GPIO_AF_8,

    /* AF9 peripheral aliases */
    GPIO_AF9_CAN1      = GPIO_AF_9,
    GPIO_AF9_CAN2      = GPIO_AF_9,
    GPIO_AF9_TIM12     = GPIO_AF_9,
    GPIO_AF9_TIM13     = GPIO_AF_9,
    GPIO_AF9_TIM14     = GPIO_AF_9,
    GPIO_AF9_I2C2      = GPIO_AF_9,
    GPIO_AF9_I2C3      = GPIO_AF_9,
    GPIO_AF9_LTDC      = GPIO_AF_9,
    GPIO_AF9_OSPI      = GPIO_AF_9,

    /* AF10 peripheral aliases */
    GPIO_AF10_OTG_FS   = GPIO_AF_10,
    GPIO_AF10_OTG_HS   = GPIO_AF_10,
    GPIO_AF10_OSPI     = GPIO_AF_10,
    GPIO_AF10_SDRAM    = GPIO_AF_10,

    /* AF11 peripheral aliases */
    GPIO_AF11_ETH      = GPIO_AF_11,
    GPIO_AF11_SDRAM    = GPIO_AF_11,

    /* AF12 peripheral aliases */
    GPIO_AF12_FSMC     = GPIO_AF_12,
    GPIO_AF12_OTG_HS_FS = GPIO_AF_12,
    GPIO_AF12_SDIO     = GPIO_AF_12,
    GPIO_AF12_SDRAM    = GPIO_AF_12,

    /* AF13..AF15 peripheral aliases */
    GPIO_AF13_DCMI     = GPIO_AF_13,
    GPIO_AF14_LTDC     = GPIO_AF_14,
    GPIO_AF15_EVENTOUT = GPIO_AF_15,

    /* Extended AF17..AF25 peripheral aliases (MH242x) */
    GPIO_AF17_SPI3     = GPIO_AF_17,
    GPIO_AF17_I2S3EXT  = GPIO_AF_17,
    GPIO_AF17_SDRAM    = GPIO_AF_17,
    GPIO_AF17_LTDC     = GPIO_AF_17,
    GPIO_AF17_DCMI     = GPIO_AF_17,
    GPIO_AF17_OSPI     = GPIO_AF_17,
    GPIO_AF17_I2C1     = GPIO_AF_17,
    GPIO_AF17_SDIO     = GPIO_AF_17,
    GPIO_AF18_OSPI     = GPIO_AF_18,
    GPIO_AF18_FSMC     = GPIO_AF_18,
    GPIO_AF18_OTG_HS   = GPIO_AF_18,
    GPIO_AF18_SPI2     = GPIO_AF_18,
    GPIO_AF19_ETH      = GPIO_AF_19,
    GPIO_AF19_USART1   = GPIO_AF_19,
    GPIO_AF19_OSPI     = GPIO_AF_19,
    GPIO_AF19_LTDC     = GPIO_AF_19,
    GPIO_AF19_I2C1     = GPIO_AF_19,
    GPIO_AF20_DCMI     = GPIO_AF_20,
    GPIO_AF20_SDRAM    = GPIO_AF_20,
    GPIO_AF20_I2C1     = GPIO_AF_20,
    GPIO_AF20_LTDC     = GPIO_AF_20,
    GPIO_AF20_OTG_HS   = GPIO_AF_20,
    GPIO_AF21_OTG_HS   = GPIO_AF_21,
    GPIO_AF21_SPI2     = GPIO_AF_21,
    GPIO_AF21_FSMC     = GPIO_AF_21,
    GPIO_AF21_SDIO     = GPIO_AF_21,
    GPIO_AF21_OSPI     = GPIO_AF_21,
    GPIO_AF22_ETH      = GPIO_AF_22,
    GPIO_AF22_SPI2     = GPIO_AF_22,
    GPIO_AF22_OSPI     = GPIO_AF_22,
    GPIO_AF22_OTG_HS   = GPIO_AF_22,
    GPIO_AF23_OSPI     = GPIO_AF_23,
    GPIO_AF23_SPI3     = GPIO_AF_23,
    GPIO_AF23_SDIO     = GPIO_AF_23,
    GPIO_AF23_ETH      = GPIO_AF_23,
    GPIO_AF24_SPI2     = GPIO_AF_24,
    GPIO_AF24_SPI3     = GPIO_AF_24,
    GPIO_AF24_SDIO     = GPIO_AF_24,
    GPIO_AF25_QSPI     = GPIO_AF_25
} gpio_af_t;

/**
 * @brief GPIO pin operating mode.
 */
typedef enum {
    GPIO_MODE_INPUT  = 0x00U, /*!< Digital input */
    GPIO_MODE_OUTPUT = 0x01U, /*!< General-purpose output */
    GPIO_MODE_AF     = 0x02U, /*!< Alternate function */
    GPIO_MODE_ANALOG = 0x03U  /*!< Analog mode */
} gpio_mode_t;

/**
 * @brief GPIO output driver type.
 */
typedef enum {
    GPIO_OTYPE_PP = 0x00U, /*!< Push-pull output */
    GPIO_OTYPE_OD = 0x01U  /*!< Open-drain output */
} gpio_otype_t;

/**
 * @brief GPIO output slew-rate speed.
 */
typedef enum {
    GPIO_SPEED_LOW    = 0x00U, /*!< Low speed */
    GPIO_SPEED_MEDIUM = 0x01U, /*!< Medium speed */
    GPIO_SPEED_FAST   = 0x02U, /*!< Fast speed */
    GPIO_SPEED_HIGH   = 0x03U  /*!< High speed */
} gpio_speed_t;

/**
 * @brief GPIO internal pull-up / pull-down resistor selection.
 */
typedef enum {
    GPIO_PULL_NONE = 0x00U, /*!< No pull resistor */
    GPIO_PULL_UP   = 0x01U, /*!< Internal pull-up */
    GPIO_PULL_DOWN = 0x02U  /*!< Internal pull-down */
} gpio_pull_t;

/**
 * @brief GPIO pin initialization configuration structure.
 */
typedef struct {
    gpio_pin_mask_t pins;  /*!< Pin bitmask (GPIO_PIN_0 .. GPIO_PIN_15) */
    gpio_mode_t     mode;  /*!< Pin operating mode */
    gpio_otype_t    otype; /*!< Output driver type */
    gpio_speed_t    speed; /*!< Output speed */
    gpio_pull_t     pull;  /*!< Internal pull resistor */
} gpio_cfg_t;

/**
 * @brief  Reset the specified GPIO port registers to their default values.
 * @param  gpio  Pointer to the GPIO register block (see GPIO_INSTANCE_VALID).
 */
void gpio_deinit(gpio_reg_t *gpio);

/**
 * @brief  Populate a gpio_cfg_t structure with safe default values.
 * @param  cfg  Pointer to the configuration structure.
 */
void gpio_cfg_default(gpio_cfg_t *cfg);

/**
 * @brief  Configure one or more pins on the specified GPIO port.
 * @param  gpio  Pointer to the GPIO register block (see GPIO_INSTANCE_VALID).
 * @param  cfg   Pointer to the configuration structure.
 */
void gpio_init(gpio_reg_t *gpio, const gpio_cfg_t *cfg);

/**
 * @brief  Configure alternate function mapping for one or more pins.
 * @param  gpio  Pointer to the GPIO register block (see GPIO_INSTANCE_VALID).
 * @param  pins  Pin bitmask (gpio_pin_mask_t: GPIO_PIN_0 .. GPIO_PIN_15).
 * @param  af    Alternate function selection (gpio_af_t: GPIO_AF_0 .. GPIO_AF_25).
 */
void gpio_af_set(gpio_reg_t *gpio, gpio_pin_mask_t pins, gpio_af_t af);

/* Pin and port I/O operations */
void     gpio_pin_set(gpio_reg_t *gpio, gpio_pin_mask_t pins);
/**
 * @brief  GPIO pin reset operation.
 * @param  gpio  GPIO port instance (see GPIO_INSTANCE_VALID).
 * @param  pins  GPIO pin bitmask (GPIO_PIN_0 .. GPIO_PIN_15, combinable with OR).
 */
void     gpio_pin_reset(gpio_reg_t *gpio, gpio_pin_mask_t pins);
/**
 * @brief  GPIO pin toggle operation.
 * @param  gpio  GPIO port instance (see GPIO_INSTANCE_VALID).
 * @param  pins  GPIO pin bitmask (GPIO_PIN_0 .. GPIO_PIN_15, combinable with OR).
 */
void     gpio_pin_toggle(gpio_reg_t *gpio, gpio_pin_mask_t pins);
/**
 * @brief  GPIO pin write operation.
 * @param  gpio  GPIO port instance (see GPIO_INSTANCE_VALID).
 * @param  pins  GPIO pin bitmask (GPIO_PIN_0 .. GPIO_PIN_15, combinable with OR).
 * @param  level Output level (true = high, false = low).
 */
void     gpio_pin_write(gpio_reg_t *gpio, gpio_pin_mask_t pins, bool level);
/**
 * @brief  GPIO pin read operation.
 * @param  gpio  GPIO port instance (see GPIO_INSTANCE_VALID).
 * @param  pin   Single GPIO pin bitmask (GPIO_PIN_0 .. GPIO_PIN_15).
 * @retval true if high, false if low.
 */
bool     gpio_pin_read(const gpio_reg_t *gpio, gpio_pin_mask_t pin);
/**
 * @brief  GPIO port read operation.
 * @param  gpio  GPIO port instance (GPIOA .. GPIOK).
 * @retval Operation result (uint16_t).
 */
uint16_t gpio_port_read(const gpio_reg_t *gpio);
/**
 * @brief  GPIO port write operation.
 * @param  gpio  GPIO port instance (GPIOA .. GPIOK).
 * @param  value  Parameter value.
 */
void     gpio_port_write(gpio_reg_t *gpio, uint16_t value);

/** @brief Read whether an output latch bit is set. */
bool gpio_output_pin_read(const gpio_reg_t *gpio, gpio_pin_mask_t pin);
/** @brief Read the port output latch. */
uint16_t gpio_output_port_read(const gpio_reg_t *gpio);
/** @brief Lock the selected pin configurations until reset. */
bool gpio_pin_lock(gpio_reg_t *gpio, gpio_pin_mask_t pins);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_GPIO_H */
