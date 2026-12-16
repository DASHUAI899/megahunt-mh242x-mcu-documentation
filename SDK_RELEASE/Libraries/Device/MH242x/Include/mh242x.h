/**
 * @file    mh242x.h
 * @brief   Top-level CMSIS device header and common definitions for MH242x series MCUs.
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

#ifndef MH242X_H
#define MH242X_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Cortex-M4 processor and core peripheral configuration */
#define __CM4_REV              0x0001U /*!< Core revision r0p1 */
#define __MPU_PRESENT          1U      /*!< MPU present */
#define __NVIC_PRIO_BITS       4U      /*!< 4 priority bits */
#define __Vendor_SysTickConfig 0U      /*!< Standard CMSIS SysTick configuration */
#define __FPU_PRESENT          1U      /*!< FPU present */

/* Default oscillator frequencies (Hz) */
#ifndef HSE_VALUE
#define HSE_VALUE              (25000000UL)
#endif

#ifndef HSI_VALUE
#define HSI_VALUE              (16000000UL)
#endif

#ifndef LSE_VALUE
#define LSE_VALUE              (32768UL)
#endif

#ifndef LSI_VALUE
#define LSI_VALUE              (32000UL)
#endif

/**
 * @brief MH242x interrupt numbers.
 */
typedef enum IRQn {
    /* Cortex-M4 processor exceptions */
    NonMaskableInt_IRQn   = -14, /*!< Non-maskable interrupt */
    MemoryManagement_IRQn = -12, /*!< Memory management fault */
    BusFault_IRQn         = -11, /*!< Bus fault */
    UsageFault_IRQn       = -10, /*!< Usage fault */
    SVCall_IRQn           = -5,  /*!< Supervisor call */
    DebugMonitor_IRQn     = -4,  /*!< Debug monitor */
    PendSV_IRQn           = -2,  /*!< Pendable service request */
    SysTick_IRQn          = -1,  /*!< System tick timer */

    /* MH242x peripheral interrupts */
    WWDG_IRQn               = 0,   /*!< Window watchdog */
    PVD_IRQn                = 1,   /*!< PVD via EXTI */
    TAMP_STAMP_IRQn         = 2,   /*!< Tamper and timestamp via EXTI */
    RTC_WKUP_IRQn           = 3,   /*!< RTC wakeup via EXTI */
    FLASH_IRQn              = 4,   /*!< Flash global interrupt */
    RCC_IRQn                = 5,   /*!< RCC global interrupt */
    EXTI0_IRQn              = 6,   /*!< EXTI line 0 */
    EXTI1_IRQn              = 7,   /*!< EXTI line 1 */
    EXTI2_IRQn              = 8,   /*!< EXTI line 2 */
    EXTI3_IRQn              = 9,   /*!< EXTI line 3 */
    EXTI4_IRQn              = 10,  /*!< EXTI line 4 */
    DMA1_Stream0_IRQn       = 11,  /*!< DMA1 stream 0 */
    DMA1_Stream1_IRQn       = 12,  /*!< DMA1 stream 1 */
    DMA1_Stream2_IRQn       = 13,  /*!< DMA1 stream 2 */
    DMA1_Stream3_IRQn       = 14,  /*!< DMA1 stream 3 */
    DMA1_Stream4_IRQn       = 15,  /*!< DMA1 stream 4 */
    DMA1_Stream5_IRQn       = 16,  /*!< DMA1 stream 5 */
    DMA1_Stream6_IRQn       = 17,  /*!< DMA1 stream 6 */
    ADC_IRQn                = 18,  /*!< ADC1/ADC2/ADC3 global */
    CAN1_TX_IRQn            = 19,  /*!< CAN1 TX */
    CAN1_RX0_IRQn           = 20,  /*!< CAN1 RX0 */
    CAN1_RX1_IRQn           = 21,  /*!< CAN1 RX1 */
    CAN1_SCE_IRQn           = 22,  /*!< CAN1 SCE */
    EXTI9_5_IRQn            = 23,  /*!< EXTI lines 9..5 */
    TIM1_BRK_TIM9_IRQn      = 24,  /*!< TIM1 break and TIM9 */
    TIM1_UP_TIM10_IRQn      = 25,  /*!< TIM1 update and TIM10 */
    TIM1_TRG_COM_TIM11_IRQn = 26,  /*!< TIM1 trigger/commutation and TIM11 */
    TIM1_CC_IRQn            = 27,  /*!< TIM1 capture compare */
    TIM2_IRQn               = 28,  /*!< TIM2 global */
    TIM3_IRQn               = 29,  /*!< TIM3 global */
    TIM4_IRQn               = 30,  /*!< TIM4 global */
    I2C1_EV_IRQn            = 31,  /*!< I2C1 event */
    I2C1_ER_IRQn            = 32,  /*!< I2C1 error */
    I2C2_EV_IRQn            = 33,  /*!< I2C2 event */
    I2C2_ER_IRQn            = 34,  /*!< I2C2 error */
    SPI1_IRQn               = 35,  /*!< SPI1 global */
    SPI2_IRQn               = 36,  /*!< SPI2 global */
    USART1_IRQn             = 37,  /*!< USART1 global */
    USART2_IRQn             = 38,  /*!< USART2 global */
    USART3_IRQn             = 39,  /*!< USART3 global */
    EXTI15_10_IRQn          = 40,  /*!< EXTI lines 15..10 */
    RTC_Alarm_IRQn          = 41,  /*!< RTC alarm via EXTI */
    OTG_FS_WKUP_IRQn        = 42,  /*!< USB OTG FS wakeup via EXTI */
    TIM8_BRK_TIM12_IRQn     = 43,  /*!< TIM8 break and TIM12 */
    TIM8_UP_TIM13_IRQn      = 44,  /*!< TIM8 update and TIM13 */
    TIM8_TRG_COM_TIM14_IRQn = 45,  /*!< TIM8 trigger/commutation and TIM14 */
    TIM8_CC_IRQn            = 46,  /*!< TIM8 capture compare */
    DMA1_Stream7_IRQn       = 47,  /*!< DMA1 stream 7 */
    FSMC_IRQn               = 48,  /*!< FSMC global */
    SDIO_IRQn               = 49,  /*!< SDIO global */
    TIM5_IRQn               = 50,  /*!< TIM5 global */
    SPI3_IRQn               = 51,  /*!< SPI3 global */
    UART4_IRQn              = 52,  /*!< UART4 global */
    UART5_IRQn              = 53,  /*!< UART5 global */
    TIM6_DAC_IRQn           = 54,  /*!< TIM6 and DAC underrun */
    TIM7_IRQn               = 55,  /*!< TIM7 global */
    DMA2_Stream0_IRQn       = 56,  /*!< DMA2 stream 0 */
    DMA2_Stream1_IRQn       = 57,  /*!< DMA2 stream 1 */
    DMA2_Stream2_IRQn       = 58,  /*!< DMA2 stream 2 */
    DMA2_Stream3_IRQn       = 59,  /*!< DMA2 stream 3 */
    DMA2_Stream4_IRQn       = 60,  /*!< DMA2 stream 4 */
    ETH_IRQn                = 61,  /*!< Ethernet global */
    ETH_WKUP_IRQn           = 62,  /*!< Ethernet wakeup via EXTI */
    CAN2_TX_IRQn            = 63,  /*!< CAN2 TX */
    CAN2_RX0_IRQn           = 64,  /*!< CAN2 RX0 */
    CAN2_RX1_IRQn           = 65,  /*!< CAN2 RX1 */
    CAN2_SCE_IRQn           = 66,  /*!< CAN2 SCE */
    OTG_FS_IRQn             = 67,  /*!< USB OTG FS global */
    DMA2_Stream5_IRQn       = 68,  /*!< DMA2 stream 5 */
    DMA2_Stream6_IRQn       = 69,  /*!< DMA2 stream 6 */
    DMA2_Stream7_IRQn       = 70,  /*!< DMA2 stream 7 */
    USART6_IRQn             = 71,  /*!< USART6 global */
    I2C3_EV_IRQn            = 72,  /*!< I2C3 event */
    I2C3_ER_IRQn            = 73,  /*!< I2C3 error */
    OTG_HS_EP1_OUT_IRQn     = 74,  /*!< USB OTG HS EP1 OUT */
    OTG_HS_EP1_IN_IRQn      = 75,  /*!< USB OTG HS EP1 IN */
    OTG_HS_WKUP_IRQn        = 76,  /*!< USB OTG HS wakeup via EXTI */
    OTG_HS_IRQn             = 77,  /*!< USB OTG HS global */
    DCMI_IRQn               = 78,  /*!< DCMI global */
    CRYP_IRQn               = 79,  /*!< Crypto global */
    HASH_RNG_IRQn           = 80,  /*!< Hash and RNG global */
    FPU_IRQn                = 81,  /*!< FPU global */
    UART7_IRQn              = 82,  /*!< UART7 global */
    UART8_IRQn              = 83,  /*!< UART8 global */
    SPI4_IRQn               = 84,  /*!< SPI4 global */
    LTDC_IRQn               = 88,  /*!< LTDC global */
    DMA2D_IRQn              = 90,  /*!< DMA2D global */
    OSPI_IRQn               = 91,  /*!< OSPI global */
    QUADSPI_IRQn            = 92,  /*!< QSPI global */
    TIM20_BRK_IRQn          = 93,  /*!< TIM20 break */
    TIM20_UP_IRQn           = 94,  /*!< TIM20 update */
    TIM20_TRG_COM_IRQn      = 95,  /*!< TIM20 trigger/commutation */
    TIM20_CC_IRQn           = 96,  /*!< TIM20 capture compare */
    COMP1_IRQn              = 97,  /*!< COMP1 global */
    COMP2_IRQn              = 98,  /*!< COMP2 global */
    COMP3_IRQn              = 99,  /*!< COMP3 global */
    COMP4_IRQn              = 100  /*!< COMP4 global */
} IRQn_Type;

#include "core_cm4.h"
#include "system_mh242x.h"

/**
 * @brief Common driver return status codes.
 */
typedef enum {
    MH_OK          = 0,  /*!< Operation succeeded */
    MH_ERR_PARAM   = -1, /*!< Invalid parameter */
    MH_ERR_TIMEOUT = -2, /*!< Hardware wait timeout */
    MH_ERR_BUSY    = -3, /*!< Peripheral busy */
    MH_ERR_HW      = -4  /*!< Hardware error */
} mh_status_t;

/* Bit and register access helpers */
#define MH_BIT(n)                     (1UL << (n))
#define MH_FIELD_PREP(mask, pos, val) ((((uint32_t)(val)) << (pos)) & (mask))
#define MH_FIELD_GET(mask, pos, reg)  ((((uint32_t)(reg)) & (mask)) >> (pos))
#define MH_REG_SET(reg, mask)         ((reg) |= (mask))
#define MH_REG_CLR(reg, mask)         ((reg) &= ~(mask))
#define MH_REG_MOD(reg, clr, set)     ((reg) = ((reg) & ~(clr)) | (set))
#define MH_REG_READ(reg)              ((reg))
#define MH_REG_WRITE(reg, val)        ((reg) = (val))

/* Optional runtime assertion */
#ifdef MH_USE_ASSERT
void mh_assert_failed(const char *file, uint32_t line);
#define MH_ASSERT(expr)            ((expr) ? (void)0 : mh_assert_failed(__FILE__, __LINE__))
#else
#define MH_ASSERT(expr)            ((void)0)
#endif

/* Memory base addresses */
#define FLASH_BASE                 (0x08000000UL)
#define CCMDATARAM_BASE            (0x10000000UL)
#define SRAM_BASE                  (0x20000000UL)
#define SRAM_BB_BASE               (0x22000000UL)
#define PERIPH_BASE                (0x40000000UL)
#define PERIPH_BB_BASE             (0x42000000UL)
#define BKPSRAM_BASE               (0x40024000UL)

/* Peripheral bus base addresses */
#define APB1_BASE                  (PERIPH_BASE)
#define APB2_BASE                  (PERIPH_BASE + 0x00010000UL)
#define AHB1_BASE                  (PERIPH_BASE + 0x00020000UL)
#define AHB2_BASE                  (PERIPH_BASE + 0x10000000UL)
#define AHB3_BASE                  (0xA0000000UL)

/* APB1 peripheral base addresses */
#define TIM2_BASE                  (APB1_BASE + 0x0000UL)
#define TIM3_BASE                  (APB1_BASE + 0x0400UL)
#define TIM4_BASE                  (APB1_BASE + 0x0800UL)
#define TIM5_BASE                  (APB1_BASE + 0x0C00UL)
#define TIM6_BASE                  (APB1_BASE + 0x1000UL)
#define TIM7_BASE                  (APB1_BASE + 0x1400UL)
#define TIM12_BASE                 (APB1_BASE + 0x1800UL)
#define TIM13_BASE                 (APB1_BASE + 0x1C00UL)
#define TIM14_BASE                 (APB1_BASE + 0x2000UL)
#define RTC_BASE                   (APB1_BASE + 0x2800UL)
#define WWDG_BASE                  (APB1_BASE + 0x2C00UL)
#define IWDG_BASE                  (APB1_BASE + 0x3000UL)
#define I2S2EXT_BASE               (APB1_BASE + 0x3400UL)
#define SPI2_BASE                  (APB1_BASE + 0x3800UL)
#define SPI3_BASE                  (APB1_BASE + 0x3C00UL)
#define I2S3EXT_BASE               (APB1_BASE + 0x4000UL)
#define USART2_BASE                (APB1_BASE + 0x4400UL)
#define USART3_BASE                (APB1_BASE + 0x4800UL)
#define UART4_BASE                 (APB1_BASE + 0x4C00UL)
#define UART5_BASE                 (APB1_BASE + 0x5000UL)
#define I2C1_BASE                  (APB1_BASE + 0x5400UL)
#define I2C2_BASE                  (APB1_BASE + 0x5800UL)
#define I2C3_BASE                  (APB1_BASE + 0x5C00UL)
#define CAN1_BASE                  (APB1_BASE + 0x6400UL)
#define CAN2_BASE                  (APB1_BASE + 0x6800UL)
#define PWR_BASE                   (APB1_BASE + 0x7000UL)
#define DAC_BASE                   (APB1_BASE + 0x7400UL)
#define UART7_BASE                 (APB1_BASE + 0x7800UL)
#define UART8_BASE                 (APB1_BASE + 0x7C00UL)

/* APB2 peripheral base addresses */
#define TIM1_BASE                  (APB2_BASE + 0x0000UL)
#define TIM8_BASE                  (APB2_BASE + 0x0400UL)
#define USART1_BASE                (APB2_BASE + 0x1000UL)
#define USART6_BASE                (APB2_BASE + 0x1400UL)
#define ADC1_BASE                  (APB2_BASE + 0x2000UL)
#define ADC2_BASE                  (APB2_BASE + 0x2100UL)
#define ADC3_BASE                  (APB2_BASE + 0x2200UL)
#define ADC_COMMON_BASE            (APB2_BASE + 0x2300UL)
#define SDIO_BASE                  (APB2_BASE + 0x2C00UL)
#define SPI1_BASE                  (APB2_BASE + 0x3000UL)
#define SPI4_BASE                  (APB2_BASE + 0x3400UL)
#define SYSCFG_BASE                (APB2_BASE + 0x3800UL)
#define COMP_BASE                  (SYSCFG_BASE + 0x0030UL)
#define OPAMP_BASE                 (SYSCFG_BASE + 0x0038UL)
#define EXTI_BASE                  (APB2_BASE + 0x3C00UL)
#define TIM9_BASE                  (APB2_BASE + 0x4000UL)
#define TIM10_BASE                 (APB2_BASE + 0x4400UL)
#define TIM11_BASE                 (APB2_BASE + 0x4800UL)
#define TIM20_BASE                 (APB2_BASE + 0x4C00UL)
#define SPI5_BASE                  (APB2_BASE + 0x5000UL)
#define SPI6_BASE                  (APB2_BASE + 0x5400UL)
#define MHSYSCFG_BASE              (0x40016C00UL)

/* AHB1 peripheral base addresses */
#define GPIOA_BASE                 (AHB1_BASE + 0x0000UL)
#define GPIOB_BASE                 (AHB1_BASE + 0x0400UL)
#define GPIOC_BASE                 (AHB1_BASE + 0x0800UL)
#define GPIOD_BASE                 (AHB1_BASE + 0x0C00UL)
#define GPIOE_BASE                 (AHB1_BASE + 0x1000UL)
#define GPIOF_BASE                 (AHB1_BASE + 0x1400UL)
#define GPIOG_BASE                 (AHB1_BASE + 0x1800UL)
#define GPIOH_BASE                 (AHB1_BASE + 0x1C00UL)
#define GPIOI_BASE                 (AHB1_BASE + 0x2000UL)
#define GPIOJ_BASE                 (AHB1_BASE + 0x2400UL)
#define GPIOK_BASE                 (AHB1_BASE + 0x2800UL)
#define CRC_BASE                   (AHB1_BASE + 0x3000UL)
#define RCC_BASE                   (AHB1_BASE + 0x3800UL)
#define FLASH_REG_BASE             (AHB1_BASE + 0x3C00UL)
#define DMA1_BASE                  (AHB1_BASE + 0x6000UL)
#define DMA1_STREAM0_BASE          (DMA1_BASE + 0x010UL)
#define DMA1_STREAM1_BASE          (DMA1_BASE + 0x028UL)
#define DMA1_STREAM2_BASE          (DMA1_BASE + 0x040UL)
#define DMA1_STREAM3_BASE          (DMA1_BASE + 0x058UL)
#define DMA1_STREAM4_BASE          (DMA1_BASE + 0x070UL)
#define DMA1_STREAM5_BASE          (DMA1_BASE + 0x088UL)
#define DMA1_STREAM6_BASE          (DMA1_BASE + 0x0A0UL)
#define DMA1_STREAM7_BASE          (DMA1_BASE + 0x0B8UL)
#define DMA2_BASE                  (AHB1_BASE + 0x6400UL)
#define DMA2_STREAM0_BASE          (DMA2_BASE + 0x010UL)
#define DMA2_STREAM1_BASE          (DMA2_BASE + 0x028UL)
#define DMA2_STREAM2_BASE          (DMA2_BASE + 0x040UL)
#define DMA2_STREAM3_BASE          (DMA2_BASE + 0x058UL)
#define DMA2_STREAM4_BASE          (DMA2_BASE + 0x070UL)
#define DMA2_STREAM5_BASE          (DMA2_BASE + 0x088UL)
#define DMA2_STREAM6_BASE          (DMA2_BASE + 0x0A0UL)
#define DMA2_STREAM7_BASE          (DMA2_BASE + 0x0B8UL)
#define ETH_BASE                   (AHB1_BASE + 0x8000UL)
#define DMA2D_BASE                 (AHB1_BASE + 0xB000UL)
#define LTDC_BASE                  (AHB1_BASE + 0x10000UL)
#define LTDC_LAYER1_BASE           (LTDC_BASE + 0x0084UL)
#define LTDC_LAYER2_BASE           (LTDC_BASE + 0x0104UL)

/* AHB2 peripheral base addresses */
#define DCMI_BASE                  (AHB2_BASE + 0x50000UL)
#define RNG_BASE                   (AHB2_BASE + 0x60800UL)

/* AHB3 peripheral base addresses */
#define FSMC_REG_BASE              (0xA0000000UL)
#define FSMC_BANK1_BASE            (FSMC_REG_BASE + 0x0000UL)
#define FSMC_BANK1E_BASE           (FSMC_REG_BASE + 0x0104UL)
#define FSMC_BANK2_BASE            (FSMC_REG_BASE + 0x0060UL)
#define FSMC_BANK3_BASE            (FSMC_REG_BASE + 0x0080UL)
#define FSMC_BANK4_BASE            (FSMC_REG_BASE + 0x00A0UL)
#define OSPI_REG_BASE              (0xA0001000UL)
#define SDRAM_BASE                 (0xA0002000UL)
#define QSPI_REG_BASE              (0xA0003000UL)

/* Debug MCU base address */
#define DBGMCU_BASE                (0xE0042000UL)

#include "mh242x_reg.h"

#if defined(MH242X_USE_STDPERIPH) || defined(USE_STDPERIPH_DRIVER)
#include "mh242x_conf.h"
#endif

#ifdef __cplusplus
}
#endif

#endif /* MH242X_H */
