/**
 * @file    mh242x_exti.c
 * @brief   External Interrupt/Event Controller (EXTI) driver implementation for MH242x series MCUs.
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

#include "mh242x_exti.h"

void exti_deinit(void)
{
    EXTI->imr  = 0x00000000UL;
    EXTI->emr  = 0x00000000UL;
    EXTI->rtsr = 0x00000000UL;
    EXTI->ftsr = 0x00000000UL;
    EXTI->pr   = (EXTI_LINE_26 << 1U) - 1UL;
}

void exti_cfg_default(exti_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    cfg->line    = 0UL;
    cfg->mode    = EXTI_MODE_INTERRUPT;
    cfg->trigger = EXTI_TRIG_FALLING;
    cfg->enable  = false;
}

void exti_init(const exti_cfg_t *cfg)
{
    MH_ASSERT(cfg != NULL);
    if (cfg == NULL) {
        return;
    }

    MH_REG_CLR(EXTI->imr, cfg->line);
    MH_REG_CLR(EXTI->emr, cfg->line);
    MH_REG_CLR(EXTI->rtsr, cfg->line);
    MH_REG_CLR(EXTI->ftsr, cfg->line);

    if (cfg->enable) {
        if (cfg->mode == EXTI_MODE_INTERRUPT) {
            MH_REG_SET(EXTI->imr, cfg->line);
        } else {
            MH_REG_SET(EXTI->emr, cfg->line);
        }

        if (cfg->trigger == EXTI_TRIG_RISING) {
            MH_REG_SET(EXTI->rtsr, cfg->line);
        } else if (cfg->trigger == EXTI_TRIG_FALLING) {
            MH_REG_SET(EXTI->ftsr, cfg->line);
        } else {
            MH_REG_SET(EXTI->rtsr, cfg->line);
            MH_REG_SET(EXTI->ftsr, cfg->line);
        }
    }
}

void exti_sw_trigger(uint32_t line)
{
    MH_REG_SET(EXTI->swier, line);
}

bool exti_flag_get(uint32_t line)
{
    return (EXTI->pr & line) != 0UL;
}

void exti_flag_clear(uint32_t line)
{
    EXTI->pr = line;
}

bool exti_it_flag_get(uint32_t line)
{
    return ((EXTI->pr & line) != 0UL) && ((EXTI->imr & line) != 0UL);
}

void exti_it_flag_clear(uint32_t line)
{
    EXTI->pr = line;
}
