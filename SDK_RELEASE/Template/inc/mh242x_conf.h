/**
 * @file    mh242x_conf.h
 * @brief   Peripheral driver selection for the Template project.
 *          All standard peripheral headers are included by default so users can
 *          directly copy example code from ModuleTest into Template/src/main.c.
 *
 * Copyright (c) 2026 Megahunt Microelectronics Co., Ltd.
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef MH242X_CONF_H
#define MH242X_CONF_H

#include "mh242x_adc.h"
#include "mh242x_can.h"
#include "mh242x_comp.h"
#include "mh242x_crc.h"
#include "mh242x_dac.h"
#include "mh242x_dbgmcu.h"
#include "mh242x_dcmi.h"
#include "mh242x_dma.h"
#include "mh242x_dma2d.h"
/* #include "mh242x_eth.h" */ /* Uncomment and add mh24xx_eth_conf.h when using Ethernet */
#include "mh242x_exti.h"
#include "mh242x_flash.h"
#include "mh242x_fsmc.h"
#include "mh242x_gpio.h"
#include "mh242x_i2c.h"
#include "mh242x_iwdg.h"
#include "mh242x_ltdc.h"
#include "mh242x_nvic.h"
#include "mh242x_opamp.h"
#include "mh242x_ospi.h"
#include "mh242x_pwr.h"
#include "mh242x_qspi.h"
#include "mh242x_rcc.h"
#include "mh242x_rng.h"
#include "mh242x_rtc.h"
#include "mh242x_sdio.h"
#include "mh242x_sdram.h"
#include "mh242x_spi.h"
#include "mh242x_syscfg.h"
#include "mh242x_tim.h"
#include "mh242x_usart.h"
#include "mh242x_wwdg.h"

/* Uncomment to enable runtime parameter assertions */
/* #define MH_USE_ASSERT */

#endif /* MH242X_CONF_H */
