/**
 * @file    mh242x_pwr.h
 * @brief   Power Control (PWR) driver interface for MH242x series MCUs.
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

#ifndef MH242X_PWR_H
#define MH242X_PWR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

#define PWR_FLAG_WU      PWR_CSR_WUF_MASK
#define PWR_FLAG_SB      PWR_CSR_SBF_MASK
#define PWR_FLAG_PVDO    PWR_CSR_PVDO_MASK
#define PWR_FLAG_BRR     PWR_CSR_BRR_MASK
#define PWR_FLAG_VOSRDY  MH_BIT(14U)
#define PWR_FLAG_ODRDY   MH_BIT(16U)
#define PWR_FLAG_ODSWRDY MH_BIT(17U)
#define PWR_FLAG_UDRDY   (MH_BIT(18U) | MH_BIT(19U))
typedef uint32_t pwr_flag_mask_t;

/** @brief Programmable Voltage Detector (PVD) threshold level (CR.PLS[7:5]). */
typedef enum {
    PWR_PVD_LEVEL_0 = 0U,
    PWR_PVD_LEVEL_1 = 1U,
    PWR_PVD_LEVEL_2 = 2U,
    PWR_PVD_LEVEL_3 = 3U,
    PWR_PVD_LEVEL_4 = 4U,
    PWR_PVD_LEVEL_5 = 5U,
    PWR_PVD_LEVEL_6 = 6U,
    PWR_PVD_LEVEL_7 = 7U
} pwr_pvd_level_t;

/** @brief Main regulator output voltage scaling selection (CR.VOS[15:14]). */
typedef enum {
    PWR_VOS_SCALE3 = (1UL << 14U),
    PWR_VOS_SCALE2 = (2UL << 14U),
    PWR_VOS_SCALE1 = (3UL << 14U)
} pwr_vos_scale_t;

/**
 * @brief  Reset PWR peripheral to its default state.
 */
void pwr_deinit(void);
/**
 * @brief  Enable PWR backup access.
 */
void pwr_backup_access_enable(void);
/**
 * @brief  Disable PWR backup access.
 */
void pwr_backup_access_disable(void);
/**
 * @brief  Enable PWR backup regulator.
 */
void pwr_backup_regulator_enable(void);
/**
 * @brief  Disable PWR backup regulator.
 */
void pwr_backup_regulator_disable(void);
/**
 * @brief  Check whether the specified PWR status flag is set.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool pwr_flag_get(pwr_flag_mask_t flag);

typedef enum {
    PWR_STOP_MAIN_REGULATOR = 0U,
    PWR_STOP_LOW_POWER_REGULATOR = 1U
} pwr_stop_regulator_t;

/** @brief Enter Stop using WFI. Reconfigure system clocks after wake if required. */
void pwr_stop_enter(pwr_stop_regulator_t regulator);
/** @brief Enter Standby using WFI after wake sources are configured. */
void pwr_standby_enter(void);
/** @brief Enable the dedicated Standby wakeup pin. */
void pwr_wakeup_pin_enable(void);
/** @brief Disable the dedicated Standby wakeup pin. */
void pwr_wakeup_pin_disable(void);
/** @brief Clear the selected PWR_FLAG_WU and PWR_FLAG_SB latched flags. */
void pwr_flag_clear(pwr_flag_mask_t flags);

typedef enum {
    PWR_STOP_ENTRY_WFI = 0U,
    PWR_STOP_ENTRY_WFE
} pwr_stop_entry_t;

/** @brief Enter UnderDrive Stop using the selected regulator and wake mechanism. */
mh_status_t pwr_underdrive_stop_enter(pwr_stop_regulator_t regulator, pwr_stop_entry_t entry);

/** @brief Configure the Programmable Voltage Detector (PVD) threshold level (CR.PLS). */
void pwr_pvd_level_set(pwr_pvd_level_t level);
/** @brief Enable the Programmable Voltage Detector (CR.PVDE). */
void pwr_pvd_enable(void);
/** @brief Disable the Programmable Voltage Detector (CR.PVDE). */
void pwr_pvd_disable(void);
/** @brief Configure the main internal regulator voltage scaling level (CR.VOS). */
void pwr_main_regulator_scale_set(pwr_vos_scale_t scale);
/** @brief Enable Over-Drive mode (CR.ODEN). */
void pwr_overdrive_enable(void);
/** @brief Disable Over-Drive mode (CR.ODEN). */
void pwr_overdrive_disable(void);
/** @brief Enable Over-Drive switching (CR.ODSWEN). */
void pwr_overdrive_switch_enable(void);
/** @brief Disable Over-Drive switching (CR.ODSWEN). */
void pwr_overdrive_switch_disable(void);
/** @brief Enable Under-Drive mode in Stop (CR.UDEN). */
void pwr_underdrive_enable(void);
/** @brief Disable Under-Drive mode in Stop (CR.UDEN). */
void pwr_underdrive_disable(void);
/** @brief Enable Flash power-down in Stop mode (CR.FPDS). */
void pwr_flash_powerdown_enable(void);
/** @brief Disable Flash power-down in Stop mode (CR.FPDS). */
void pwr_flash_powerdown_disable(void);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_PWR_H */
