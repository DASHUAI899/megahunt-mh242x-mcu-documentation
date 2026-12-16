/**
 * @file    mh242x_pwr.c
 * @brief   Power Control (PWR) driver implementation for MH242x series MCUs.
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

#include "mh242x_pwr.h"
#include "mh242x_rcc.h"

void pwr_deinit(void)
{
    rcc_apb1_reset_enable(RCC_APB1_PWR);
    rcc_apb1_reset_disable(RCC_APB1_PWR);
}

void pwr_backup_access_enable(void)
{
    MH_REG_SET(PWR->cr, PWR_CR_DBP_MASK);
}

void pwr_backup_access_disable(void)
{
    MH_REG_CLR(PWR->cr, PWR_CR_DBP_MASK);
}

void pwr_backup_regulator_enable(void)
{
    MH_REG_SET(PWR->csr, PWR_CSR_BRE_MASK);
}

void pwr_backup_regulator_disable(void)
{
    MH_REG_CLR(PWR->csr, PWR_CSR_BRE_MASK);
}

bool pwr_flag_get(uint32_t flag)
{
    return (PWR->csr & flag) != 0UL;
}

#define PWR_CR_LPDS_MASK MH_BIT(0U)
#define PWR_CR_PDDS_MASK MH_BIT(1U)
#define PWR_CR_CWUF_MASK MH_BIT(2U)
#define PWR_CR_CSBF_MASK MH_BIT(3U)

static void pwr_deep_sleep_wait(bool wait_for_event)
{
    const uint32_t deep_sleep = SCB->SCR & SCB_SCR_SLEEPDEEP_Msk;

    MH_REG_SET(SCB->SCR, SCB_SCR_SLEEPDEEP_Msk);
    __DSB();
    if (wait_for_event) {
        __WFE();
    } else {
        __WFI();
    }
    MH_REG_MOD(SCB->SCR, SCB_SCR_SLEEPDEEP_Msk, deep_sleep);
    __ISB();
}

void pwr_stop_enter(pwr_stop_regulator_t regulator)
{
    MH_REG_MOD(PWR->cr, PWR_CR_PDDS_MASK | PWR_CR_LPDS_MASK,
               (regulator == PWR_STOP_LOW_POWER_REGULATOR) ? PWR_CR_LPDS_MASK : 0UL);
    pwr_deep_sleep_wait(false);
}

void pwr_standby_enter(void)
{
    pwr_flag_clear(PWR_FLAG_WU);
    MH_REG_SET(PWR->cr, PWR_CR_PDDS_MASK);
    pwr_deep_sleep_wait(false);
    MH_REG_CLR(PWR->cr, PWR_CR_PDDS_MASK);
}

void pwr_wakeup_pin_enable(void)
{
    MH_REG_SET(PWR->csr, PWR_CSR_EWUP_MASK);
}

void pwr_wakeup_pin_disable(void)
{
    MH_REG_CLR(PWR->csr, PWR_CSR_EWUP_MASK);
}

void pwr_flag_clear(pwr_flag_mask_t flags)
{
    const uint32_t clear = (((flags & PWR_FLAG_WU) != 0UL) ? PWR_CR_CWUF_MASK : 0UL) |
                           (((flags & PWR_FLAG_SB) != 0UL) ? PWR_CR_CSBF_MASK : 0UL);

    MH_REG_SET(PWR->cr, clear);
}

#define PWR_CR_LPUDS_MASK MH_BIT(10U)
#define PWR_CR_MRUDS_MASK MH_BIT(11U)
#define PWR_CR_UDEN_MASK (MH_BIT(18U) | MH_BIT(19U))

mh_status_t pwr_underdrive_stop_enter(pwr_stop_regulator_t regulator, pwr_stop_entry_t entry)
{
    const uint32_t mode_mask = PWR_CR_PDDS_MASK | PWR_CR_LPDS_MASK |
                               PWR_CR_MRUDS_MASK | PWR_CR_LPUDS_MASK | PWR_CR_UDEN_MASK;
    uint32_t previous_mode;
    uint32_t mode;

    if (((regulator != PWR_STOP_MAIN_REGULATOR) && (regulator != PWR_STOP_LOW_POWER_REGULATOR)) ||
        ((entry != PWR_STOP_ENTRY_WFI) && (entry != PWR_STOP_ENTRY_WFE))) {
        return MH_ERR_PARAM;
    }

    previous_mode = PWR->cr & mode_mask;
    mode = (regulator == PWR_STOP_LOW_POWER_REGULATOR) ?
           (PWR_CR_LPDS_MASK | PWR_CR_LPUDS_MASK) : PWR_CR_MRUDS_MASK;
    MH_REG_MOD(PWR->cr, mode_mask, mode | PWR_CR_UDEN_MASK);
    pwr_deep_sleep_wait(entry == PWR_STOP_ENTRY_WFE);
    MH_REG_MOD(PWR->cr, mode_mask, previous_mode);
    return MH_OK;
}

#define PWR_CR_PVDE_MASK    MH_BIT(4U)
#define PWR_CR_PLS_POS      (5U)
#define PWR_CR_PLS_MASK     (0x7UL << PWR_CR_PLS_POS)
#define PWR_CR_FPDS_MASK    MH_BIT(9U)
#define PWR_CR_VOS_MASK     (0x3UL << 14U)
#define PWR_CR_ODEN_MASK    MH_BIT(16U)
#define PWR_CR_ODSWEN_MASK  MH_BIT(17U)

void pwr_pvd_level_set(pwr_pvd_level_t level)
{
    MH_REG_MOD(PWR->cr, PWR_CR_PLS_MASK,
               MH_FIELD_PREP(PWR_CR_PLS_MASK, PWR_CR_PLS_POS, (uint32_t)level));
}

void pwr_pvd_enable(void)
{
    MH_REG_SET(PWR->cr, PWR_CR_PVDE_MASK);
}

void pwr_pvd_disable(void)
{
    MH_REG_CLR(PWR->cr, PWR_CR_PVDE_MASK);
}

void pwr_main_regulator_scale_set(pwr_vos_scale_t scale)
{
    MH_REG_MOD(PWR->cr, PWR_CR_VOS_MASK, (uint32_t)scale & PWR_CR_VOS_MASK);
}

void pwr_overdrive_enable(void)
{
    MH_REG_SET(PWR->cr, PWR_CR_ODEN_MASK);
}

void pwr_overdrive_disable(void)
{
    MH_REG_CLR(PWR->cr, PWR_CR_ODEN_MASK);
}

void pwr_overdrive_switch_enable(void)
{
    MH_REG_SET(PWR->cr, PWR_CR_ODSWEN_MASK);
}

void pwr_overdrive_switch_disable(void)
{
    MH_REG_CLR(PWR->cr, PWR_CR_ODSWEN_MASK);
}

void pwr_underdrive_enable(void)
{
    MH_REG_SET(PWR->cr, PWR_CR_UDEN_MASK);
}

void pwr_underdrive_disable(void)
{
    MH_REG_CLR(PWR->cr, PWR_CR_UDEN_MASK);
}

void pwr_flash_powerdown_enable(void)
{
    MH_REG_SET(PWR->cr, PWR_CR_FPDS_MASK);
}

void pwr_flash_powerdown_disable(void)
{
    MH_REG_CLR(PWR->cr, PWR_CR_FPDS_MASK);
}
