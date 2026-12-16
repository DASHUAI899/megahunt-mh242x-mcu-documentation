/**
 * @file    mh242x_flash.h
 * @brief   Internal Flash memory driver interface for MH242x series MCUs.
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

#ifndef MH242X_FLASH_H
#define MH242X_FLASH_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

typedef enum {
    FLASH_STATUS_OK = 0U,
    FLASH_STATUS_BUSY,
    FLASH_STATUS_ERR_WRP,
    FLASH_STATUS_ERR_RD,
    FLASH_STATUS_ERR_PROG,
    FLASH_STATUS_ERR_OP
} flash_status_t;

typedef enum {
    FLASH_VOLTAGE_RANGE_1 = 0U, /*!< 1.8V to 2.1V (x8 parallelism) */
    FLASH_VOLTAGE_RANGE_2 = 1U, /*!< 2.1V to 2.7V (x16 parallelism) */
    FLASH_VOLTAGE_RANGE_3 = 2U, /*!< 2.7V to 3.6V (x32 parallelism) */
    FLASH_VOLTAGE_RANGE_4 = 3U  /*!< 2.7V to 3.6V + external Vpp (x64 parallelism) */
} flash_voltage_range_t;

typedef enum {
    FLASH_SECTOR_0  = 0x00U,
    FLASH_SECTOR_1  = 0x08U,
    FLASH_SECTOR_2  = 0x10U,
    FLASH_SECTOR_3  = 0x18U,
    FLASH_SECTOR_4  = 0x20U,
    FLASH_SECTOR_5  = 0x28U,
    FLASH_SECTOR_6  = 0x30U,
    FLASH_SECTOR_7  = 0x38U,
    FLASH_SECTOR_8  = 0x40U,
    FLASH_SECTOR_9  = 0x48U,
    FLASH_SECTOR_10 = 0x50U,
    FLASH_SECTOR_11 = 0x58U,
    FLASH_SECTOR_12 = 0x80U,
    FLASH_SECTOR_13 = 0x88U,
    FLASH_SECTOR_14 = 0x90U,
    FLASH_SECTOR_15 = 0x98U,
    FLASH_SECTOR_16 = 0xA0U,
    FLASH_SECTOR_17 = 0xA8U,
    FLASH_SECTOR_18 = 0xB0U,
    FLASH_SECTOR_19 = 0xB8U,
    FLASH_SECTOR_20 = 0xC0U,
    FLASH_SECTOR_21 = 0xC8U,
    FLASH_SECTOR_22 = 0xD0U,
    FLASH_SECTOR_23 = 0xD8U
} flash_sector_t;

#define FLASH_FLAG_EOP     MH_BIT(0U)
#define FLASH_FLAG_OPERR   MH_BIT(1U)
#define FLASH_FLAG_WRPERR  MH_BIT(4U)
#define FLASH_FLAG_PGAERR  MH_BIT(5U)
#define FLASH_FLAG_PGPERR  MH_BIT(6U)
#define FLASH_FLAG_PGSERR  MH_BIT(7U)
#define FLASH_FLAG_RDERR   MH_BIT(8U)
#define FLASH_FLAG_BSY     MH_BIT(16U)
typedef uint32_t flash_flag_mask_t;

/**
 * @brief  Set FLASH latency.
 * @param  latency  Parameter latency.
 */
void           flash_latency_set(uint32_t latency);
/**
 * @brief  FLASH unlock operation.
 */
void           flash_unlock(void);
/**
 * @brief  FLASH lock operation.
 */
void           flash_lock(void);
/**
 * @brief  Get FLASH status.
 * @retval Operation result (flash_status_t).
 */
flash_status_t flash_status_get(void);
/**
 * @brief  FLASH wait last operation operation.
 * @retval Operation result (flash_status_t).
 */
flash_status_t flash_wait_last_operation(void);
/**
 * @brief  FLASH sector erase operation.
 * @param  sector  Parameter sector.
 * @param  range  Parameter range.
 * @retval Operation result (flash_status_t).
 */
flash_status_t flash_sector_erase(flash_sector_t sector, flash_voltage_range_t range);
/**
 * @brief  FLASH program byte operation.
 * @param  addr  Target address.
 * @param  data  Data value to write or transmit.
 * @retval Operation result (flash_status_t).
 */
flash_status_t flash_program_byte(uint32_t addr, uint8_t data);
/**
 * @brief  FLASH program halfword operation.
 * @param  addr  Target address.
 * @param  data  Data value to write or transmit.
 * @retval Operation result (flash_status_t).
 */
flash_status_t flash_program_halfword(uint32_t addr, uint16_t data);
/**
 * @brief  FLASH program word operation.
 * @param  addr  Target address.
 * @param  data  Data value to write or transmit.
 * @retval Operation result (flash_status_t).
 */
flash_status_t flash_program_word(uint32_t addr, uint32_t data);
/**
 * @brief  Clear the specified FLASH status flags.
 * @param  flags  Status flag bitmask (supports bitwise OR of module *_FLAG_* constants).
 */
void           flash_flag_clear(flash_flag_mask_t flags);

#define FLASH_IT_EOP MH_BIT(24U)
#define FLASH_IT_ERR MH_BIT(25U)
typedef uint32_t flash_it_mask_t;

/** @brief Check whether any selected raw FLASH status flag is set. */
bool flash_flag_get(flash_flag_mask_t flags);
/** @brief Enable selected FLASH controller interrupts. */
void flash_it_enable(flash_it_mask_t it);
/** @brief Disable selected FLASH controller interrupts. */
void flash_it_disable(flash_it_mask_t it);
/** @brief Enable Flash read prefetch. */
void flash_prefetch_enable(void);
/** @brief Disable Flash read prefetch. */
void flash_prefetch_disable(void);
/** @brief Enable the Flash instruction cache. */
void flash_instruction_cache_enable(void);
/** @brief Disable the Flash instruction cache. */
void flash_instruction_cache_disable(void);
/** @brief Reset the Flash instruction cache. Return MH_ERR_BUSY if still enabled. */
mh_status_t flash_instruction_cache_reset(void);
/** @brief Enable the Flash data cache. */
void flash_data_cache_enable(void);
/** @brief Disable the Flash data cache. */
void flash_data_cache_disable(void);
/** @brief Reset the Flash data cache. Return MH_ERR_BUSY if still enabled. */
mh_status_t flash_data_cache_reset(void);

/** @brief Program an aligned 64-bit Flash word with range-4 programming voltage applied. */
flash_status_t flash_program_doubleword(uint32_t addr, uint64_t data);

/** @brief Unlock option-byte programming using the documented key sequence. */
flash_status_t flash_option_unlock(void);
/** @brief Lock option-byte writes. */
void flash_option_lock(void);
/** @brief Program the staged option byte register values and wait for completion. */
flash_status_t flash_option_launch(void);

typedef enum {
    FLASH_BOR_LEVEL_3 = 0U,
    FLASH_BOR_LEVEL_2 = 1U,
    FLASH_BOR_LEVEL_1 = 2U,
    FLASH_BOR_DISABLED = 3U
} flash_bor_level_t;

typedef struct {
    flash_bor_level_t brownout_level;
    bool software_watchdog;
    bool reset_on_stop;
    bool reset_on_standby;
} flash_user_option_cfg_t;

/** @brief Read the common user and BOR fields from the option control register. */
flash_status_t flash_user_option_get(flash_user_option_cfg_t *cfg);
/** @brief Stage common user and BOR options. Use flash_option_launch() to program them. */
flash_status_t flash_user_option_config(const flash_user_option_cfg_t *cfg);

typedef enum {
    FLASH_BANK_1 = 1U,
    FLASH_BANK_2 = 2U,
    FLASH_BANK_BOTH = 3U
} flash_bank_t;

/** @brief Erase all sectors in the selected banks.
 *  @param banks  Use FLASH_BANK_1 for a single-bank device and FLASH_BANK_BOTH
 *                to erase both banks on a dual-bank device.
 *  @param range  Programming parallelism for the applied supply voltage.
 */
flash_status_t flash_mass_erase(flash_bank_t banks, flash_voltage_range_t range);

#define FLASH_OPTION_SECTORS_ALL (0x0FFFU)
typedef uint16_t flash_option_sector_mask_t;

typedef enum {
    FLASH_PROTECTION_WRP = 0U,
    FLASH_PROTECTION_PCROP
} flash_protection_mode_t;

typedef enum {
    FLASH_RDP_LEVEL_0 = 0U,
    FLASH_RDP_LEVEL_1,
    FLASH_RDP_LEVEL_2
} flash_rdp_level_t;

/** @brief Stage the global sector protection mode before staging sector masks. */
flash_status_t flash_option_protection_mode_set(flash_protection_mode_t mode);
/** @brief Read the global sector protection mode. */
flash_protection_mode_t flash_option_protection_mode_get(void);
/** @brief Stage protection for selected sectors in one bank.
 *  @param sectors  Bits 0..11 select sectors 0..11 in Bank 1 or 12..23 in Bank 2.
 *  @param enable   true to protect the selected sectors, false to unprotect them.
 *  @note Launch only after reviewing the resulting protection of both banks.
 */
flash_status_t flash_option_sector_protection_set(flash_bank_t bank, flash_option_sector_mask_t sectors,
                                                 bool enable);
/** @brief Read protected sectors in one bank, with 1 denoting a protected sector. */
flash_status_t flash_option_sector_protection_get(flash_bank_t bank, flash_option_sector_mask_t *sectors);
/** @brief Stage RDP level 0 or 1. Applying a downgrade to level 0 can erase user Flash. */
flash_status_t flash_option_rdp_set(flash_rdp_level_t level);
/** @brief Read the current option register RDP encoding as a protection level. */
flash_rdp_level_t flash_option_rdp_get(void);
/** @brief Stage dual-bank boot selection for a dual-bank device. */
flash_status_t flash_option_dual_bank_boot_set(bool enable);
/** @brief Read the dual-bank boot selection. */
bool flash_option_dual_bank_boot_get(void);

/** @brief Erase all sectors in Flash Bank 1. */
flash_status_t flash_bank1_erase(flash_voltage_range_t vrange);

/** @brief Erase all sectors in Flash Bank 2. */
flash_status_t flash_bank2_erase(flash_voltage_range_t vrange);

/** @brief Stage brown-out reset (BOR) threshold level in OPTCR. */
flash_status_t flash_option_bor_set(flash_bor_level_t level);

/** @brief Read current brown-out reset (BOR) threshold level from OPTCR. */
flash_bor_level_t flash_option_bor_get(void);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_FLASH_H */
