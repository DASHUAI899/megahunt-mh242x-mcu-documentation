/**
 * @file    mh242x_flash.c
 * @brief   Internal Flash memory driver implementation for MH242x series MCUs.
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

#include "mh242x_flash.h"

#define FLASH_KEY1              (0x45670123UL)
#define FLASH_KEY2              (0xCDEF89ABUL)

#define FLASH_CR_PG_MASK        MH_BIT(0U)
#define FLASH_CR_SER_MASK       MH_BIT(1U)
#define FLASH_CR_SNB_MASK       (0x1FUL << 3U)
#define FLASH_CR_PSIZE_MASK     (0x03UL << 8U)
#define FLASH_CR_PSIZE_BYTE     (0x00UL << 8U)
#define FLASH_CR_PSIZE_HALFWORD (0x01UL << 8U)
#define FLASH_CR_PSIZE_WORD     (0x02UL << 8U)
#define FLASH_CR_PSIZE_DWORD    (0x03UL << 8U)
#define FLASH_CR_STRT_MASK      MH_BIT(16U)
#define FLASH_CR_LOCK_MASK      MH_BIT(31U)

void flash_latency_set(uint32_t latency)
{
    MH_REG_MOD(FLASH->acr, FLASH_ACR_LATENCY_MASK, latency & FLASH_ACR_LATENCY_MASK);
}

void flash_unlock(void)
{
    if ((FLASH->cr & FLASH_CR_LOCK_MASK) != 0UL) {
        FLASH->keyr = FLASH_KEY1;
        FLASH->keyr = FLASH_KEY2;
    }
}

void flash_lock(void)
{
    MH_REG_SET(FLASH->cr, FLASH_CR_LOCK_MASK);
}

flash_status_t flash_status_get(void)
{
    uint32_t sr = FLASH->sr;

    if ((sr & FLASH_FLAG_BSY) != 0UL) {
        return FLASH_STATUS_BUSY;
    }
    if ((sr & FLASH_FLAG_WRPERR) != 0UL) {
        return FLASH_STATUS_ERR_WRP;
    }
    if ((sr & FLASH_FLAG_RDERR) != 0UL) {
        return FLASH_STATUS_ERR_RD;
    }
    if ((sr & (FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR)) != 0UL) {
        return FLASH_STATUS_ERR_PROG;
    }
    if ((sr & FLASH_FLAG_OPERR) != 0UL) {
        return FLASH_STATUS_ERR_OP;
    }
    return FLASH_STATUS_OK;
}

flash_status_t flash_wait_last_operation(void)
{
    flash_status_t status = flash_status_get();

    while (status == FLASH_STATUS_BUSY) {
        status = flash_status_get();
    }
    return status;
}

flash_status_t flash_sector_erase(flash_sector_t sector, flash_voltage_range_t range)
{
    flash_status_t status;
    uint32_t       psize;

    switch (range) {
    case FLASH_VOLTAGE_RANGE_1:
        psize = FLASH_CR_PSIZE_BYTE;
        break;
    case FLASH_VOLTAGE_RANGE_2:
        psize = FLASH_CR_PSIZE_HALFWORD;
        break;
    case FLASH_VOLTAGE_RANGE_3:
        psize = FLASH_CR_PSIZE_WORD;
        break;
    default:
        psize = FLASH_CR_PSIZE_DWORD;
        break;
    }

    status = flash_wait_last_operation();
    if (status == FLASH_STATUS_OK) {
        MH_REG_MOD(FLASH->cr, FLASH_CR_PSIZE_MASK | FLASH_CR_SNB_MASK,
                   psize | FLASH_CR_SER_MASK | ((uint32_t)sector & FLASH_CR_SNB_MASK));
        MH_REG_SET(FLASH->cr, FLASH_CR_STRT_MASK);

        status = flash_wait_last_operation();
        MH_REG_CLR(FLASH->cr, FLASH_CR_SER_MASK | FLASH_CR_SNB_MASK);
    }
    return status;
}

flash_status_t flash_program_byte(uint32_t addr, uint8_t data)
{
    flash_status_t status = flash_wait_last_operation();

    if (status == FLASH_STATUS_OK) {
        MH_REG_MOD(FLASH->cr, FLASH_CR_PSIZE_MASK, FLASH_CR_PSIZE_BYTE | FLASH_CR_PG_MASK);
        *(__IO uint8_t *)addr = data;
        status = flash_wait_last_operation();
        MH_REG_CLR(FLASH->cr, FLASH_CR_PG_MASK);
    }
    return status;
}

flash_status_t flash_program_halfword(uint32_t addr, uint16_t data)
{
    flash_status_t status = flash_wait_last_operation();

    if (status == FLASH_STATUS_OK) {
        MH_REG_MOD(FLASH->cr, FLASH_CR_PSIZE_MASK, FLASH_CR_PSIZE_HALFWORD | FLASH_CR_PG_MASK);
        *(__IO uint16_t *)addr = data;
        status = flash_wait_last_operation();
        MH_REG_CLR(FLASH->cr, FLASH_CR_PG_MASK);
    }
    return status;
}

flash_status_t flash_program_word(uint32_t addr, uint32_t data)
{
    flash_status_t status = flash_wait_last_operation();

    if (status == FLASH_STATUS_OK) {
        MH_REG_MOD(FLASH->cr, FLASH_CR_PSIZE_MASK, FLASH_CR_PSIZE_WORD | FLASH_CR_PG_MASK);
        *(__IO uint32_t *)addr = data;
        status = flash_wait_last_operation();
        MH_REG_CLR(FLASH->cr, FLASH_CR_PG_MASK);
    }
    return status;
}

void flash_flag_clear(uint32_t flags)
{
    FLASH->sr = flags;
}

#define FLASH_ACR_ICRST MH_BIT(11U)
#define FLASH_ACR_DCRST MH_BIT(12U)

bool flash_flag_get(flash_flag_mask_t flags)
{
    return (FLASH->sr & flags) != 0UL;
}

void flash_it_enable(flash_it_mask_t it)
{
    MH_REG_SET(FLASH->cr, it & (FLASH_IT_EOP | FLASH_IT_ERR));
}

void flash_it_disable(flash_it_mask_t it)
{
    MH_REG_CLR(FLASH->cr, it & (FLASH_IT_EOP | FLASH_IT_ERR));
}

void flash_prefetch_enable(void)
{
    MH_REG_SET(FLASH->acr, FLASH_ACR_PRFTEN);
}

void flash_prefetch_disable(void)
{
    MH_REG_CLR(FLASH->acr, FLASH_ACR_PRFTEN);
}

void flash_instruction_cache_enable(void)
{
    MH_REG_SET(FLASH->acr, FLASH_ACR_ICEN);
}

void flash_instruction_cache_disable(void)
{
    MH_REG_CLR(FLASH->acr, FLASH_ACR_ICEN);
    __DSB();
    __ISB();
}

mh_status_t flash_instruction_cache_reset(void)
{
    if ((FLASH->acr & FLASH_ACR_ICEN) != 0UL) {
        return MH_ERR_BUSY;
    }

    MH_REG_SET(FLASH->acr, FLASH_ACR_ICRST);
    MH_REG_CLR(FLASH->acr, FLASH_ACR_ICRST);
    return MH_OK;
}

void flash_data_cache_enable(void)
{
    MH_REG_SET(FLASH->acr, FLASH_ACR_DCEN);
}

void flash_data_cache_disable(void)
{
    MH_REG_CLR(FLASH->acr, FLASH_ACR_DCEN);
    __DSB();
}

mh_status_t flash_data_cache_reset(void)
{
    if ((FLASH->acr & FLASH_ACR_DCEN) != 0UL) {
        return MH_ERR_BUSY;
    }

    MH_REG_SET(FLASH->acr, FLASH_ACR_DCRST);
    MH_REG_CLR(FLASH->acr, FLASH_ACR_DCRST);
    return MH_OK;
}

flash_status_t flash_program_doubleword(uint32_t addr, uint64_t data)
{
    flash_status_t status;

    if ((addr & (sizeof(data) - 1U)) != 0UL) {
        return FLASH_STATUS_ERR_PROG;
    }

    status = flash_wait_last_operation();
    if (status == FLASH_STATUS_OK) {
        MH_REG_MOD(FLASH->cr, FLASH_CR_PSIZE_MASK, FLASH_CR_PSIZE_DWORD | FLASH_CR_PG_MASK);
        *(__IO uint64_t *)addr = data;
        status = flash_wait_last_operation();
        MH_REG_CLR(FLASH->cr, FLASH_CR_PG_MASK);
    }
    return status;
}

#define FLASH_OPT_KEY1         (0x08192A3BUL)
#define FLASH_OPT_KEY2         (0x4C5D6E7FUL)
#define FLASH_OPTCR_LOCK_MASK  MH_BIT(0U)
#define FLASH_OPTCR_START_MASK MH_BIT(1U)

flash_status_t flash_option_unlock(void)
{
    if ((FLASH->sr & FLASH_FLAG_BSY) != 0UL) {
        return FLASH_STATUS_BUSY;
    }
    if ((FLASH->optcr & FLASH_OPTCR_LOCK_MASK) != 0UL) {
        FLASH->optkeyr = FLASH_OPT_KEY1;
        FLASH->optkeyr = FLASH_OPT_KEY2;
    }
    return ((FLASH->optcr & FLASH_OPTCR_LOCK_MASK) == 0UL) ? FLASH_STATUS_OK : FLASH_STATUS_ERR_OP;
}

void flash_option_lock(void)
{
    MH_REG_SET(FLASH->optcr, FLASH_OPTCR_LOCK_MASK);
}

flash_status_t flash_option_launch(void)
{
    flash_status_t status = flash_wait_last_operation();

    if (status != FLASH_STATUS_OK) {
        return status;
    }
    if ((FLASH->optcr & FLASH_OPTCR_LOCK_MASK) != 0UL) {
        return FLASH_STATUS_ERR_OP;
    }

    MH_REG_SET(FLASH->optcr, FLASH_OPTCR_START_MASK);
    return flash_wait_last_operation();
}

#define FLASH_OPTCR_BOR_POS         (2U)
#define FLASH_OPTCR_BOR_MASK        (0x3UL << FLASH_OPTCR_BOR_POS)
#define FLASH_OPTCR_WDG_SW_MASK     MH_BIT(5U)
#define FLASH_OPTCR_NRST_STOP_MASK  MH_BIT(6U)
#define FLASH_OPTCR_NRST_STBY_MASK  MH_BIT(7U)

flash_status_t flash_user_option_get(flash_user_option_cfg_t *cfg)
{
    uint32_t value;

    if (cfg == NULL) {
        return FLASH_STATUS_ERR_OP;
    }

    value = FLASH->optcr;
    cfg->brownout_level = (flash_bor_level_t)MH_FIELD_GET(FLASH_OPTCR_BOR_MASK, FLASH_OPTCR_BOR_POS, value);
    cfg->software_watchdog = (value & FLASH_OPTCR_WDG_SW_MASK) != 0UL;
    cfg->reset_on_stop = (value & FLASH_OPTCR_NRST_STOP_MASK) == 0UL;
    cfg->reset_on_standby = (value & FLASH_OPTCR_NRST_STBY_MASK) == 0UL;
    return FLASH_STATUS_OK;
}

flash_status_t flash_user_option_config(const flash_user_option_cfg_t *cfg)
{
    uint32_t value;
    uint32_t mask = FLASH_OPTCR_BOR_MASK | FLASH_OPTCR_WDG_SW_MASK |
                    FLASH_OPTCR_NRST_STOP_MASK | FLASH_OPTCR_NRST_STBY_MASK;

    if ((cfg == NULL) || ((uint32_t)cfg->brownout_level > FLASH_BOR_DISABLED)) {
        return FLASH_STATUS_ERR_OP;
    }
    if ((FLASH->sr & FLASH_FLAG_BSY) != 0UL) {
        return FLASH_STATUS_BUSY;
    }
    if ((FLASH->optcr & FLASH_OPTCR_LOCK_MASK) != 0UL) {
        return FLASH_STATUS_ERR_OP;
    }

    value = MH_FIELD_PREP(FLASH_OPTCR_BOR_MASK, FLASH_OPTCR_BOR_POS, cfg->brownout_level) |
            (cfg->software_watchdog ? FLASH_OPTCR_WDG_SW_MASK : 0UL) |
            (cfg->reset_on_stop ? 0UL : FLASH_OPTCR_NRST_STOP_MASK) |
            (cfg->reset_on_standby ? 0UL : FLASH_OPTCR_NRST_STBY_MASK);
    MH_REG_MOD(FLASH->optcr, mask, value);
    return FLASH_STATUS_OK;
}

#define FLASH_CR_MER1_MASK         MH_BIT(2U)
#define FLASH_CR_MER2_MASK         MH_BIT(15U)
#define FLASH_OPTCR_BFB2_MASK      MH_BIT(4U)
#define FLASH_OPTCR_RDP_POS        (8U)
#define FLASH_OPTCR_RDP_MASK       (0xFFUL << FLASH_OPTCR_RDP_POS)
#define FLASH_OPTCR_SECTOR_POS     (16U)
#define FLASH_OPTCR_SPRMOD_MASK    MH_BIT(31U)
#define FLASH_RDP_CODE_LEVEL_0     (0xAAU)
#define FLASH_RDP_CODE_LEVEL_1     (0x55U)
#define FLASH_RDP_CODE_LEVEL_2     (0xCCU)

flash_status_t flash_mass_erase(flash_bank_t banks, flash_voltage_range_t range)
{
    const uint32_t erase_mask = FLASH_CR_MER1_MASK | FLASH_CR_MER2_MASK;
    flash_status_t status;
    uint32_t erase;

    if (((uint32_t)banks < FLASH_BANK_1) || ((uint32_t)banks > FLASH_BANK_BOTH) ||
        ((uint32_t)range > FLASH_VOLTAGE_RANGE_4)) {
        return FLASH_STATUS_ERR_OP;
    }
    status = flash_wait_last_operation();
    if (status != FLASH_STATUS_OK) {
        return status;
    }
    if ((FLASH->cr & FLASH_CR_LOCK_MASK) != 0UL) {
        return FLASH_STATUS_ERR_OP;
    }

    erase = ((((uint32_t)banks & FLASH_BANK_1) != 0UL) ? FLASH_CR_MER1_MASK : 0UL) |
            ((((uint32_t)banks & FLASH_BANK_2) != 0UL) ? FLASH_CR_MER2_MASK : 0UL);
    MH_REG_MOD(FLASH->cr, FLASH_CR_PG_MASK | FLASH_CR_SER_MASK | FLASH_CR_SNB_MASK |
               FLASH_CR_PSIZE_MASK | erase_mask, (uint32_t)range << 8U | erase);
    MH_REG_SET(FLASH->cr, FLASH_CR_STRT_MASK);
    status = flash_wait_last_operation();
    MH_REG_CLR(FLASH->cr, erase_mask);
    return status;
}

static flash_status_t flash_option_staging_status(void)
{
    if ((FLASH->sr & FLASH_FLAG_BSY) != 0UL) {
        return FLASH_STATUS_BUSY;
    }
    return ((FLASH->optcr & FLASH_OPTCR_LOCK_MASK) == 0UL) ? FLASH_STATUS_OK : FLASH_STATUS_ERR_OP;
}

flash_status_t flash_option_protection_mode_set(flash_protection_mode_t mode)
{
    flash_status_t status;

    if ((mode != FLASH_PROTECTION_WRP) && (mode != FLASH_PROTECTION_PCROP)) {
        return FLASH_STATUS_ERR_OP;
    }

    status = flash_option_staging_status();
    if (status == FLASH_STATUS_OK) {
        MH_REG_MOD(FLASH->optcr, FLASH_OPTCR_SPRMOD_MASK,
                   (mode == FLASH_PROTECTION_PCROP) ? FLASH_OPTCR_SPRMOD_MASK : 0UL);
    }
    return status;
}

flash_protection_mode_t flash_option_protection_mode_get(void)
{
    return ((FLASH->optcr & FLASH_OPTCR_SPRMOD_MASK) != 0UL) ? FLASH_PROTECTION_PCROP : FLASH_PROTECTION_WRP;
}

flash_status_t flash_option_sector_protection_set(flash_bank_t bank, flash_option_sector_mask_t sectors,
                                                 bool enable)
{
    flash_status_t status;
    uint32_t mask;
    bool set_bits;
    __IO uint32_t *reg;

    if (((bank != FLASH_BANK_1) && (bank != FLASH_BANK_2)) ||
        ((sectors & ~FLASH_OPTION_SECTORS_ALL) != 0U)) {
        return FLASH_STATUS_ERR_OP;
    }
    status = flash_option_staging_status();
    if (status != FLASH_STATUS_OK) {
        return status;
    }

    reg = (bank == FLASH_BANK_1) ? &FLASH->optcr : &FLASH->optcr1;
    mask = (uint32_t)sectors << FLASH_OPTCR_SECTOR_POS;
    set_bits = (flash_option_protection_mode_get() == FLASH_PROTECTION_PCROP) ? enable : !enable;
    MH_REG_MOD(*reg, mask, set_bits ? mask : 0UL);
    return FLASH_STATUS_OK;
}

flash_status_t flash_option_sector_protection_get(flash_bank_t bank, flash_option_sector_mask_t *sectors)
{
    uint32_t value;

    if (((bank != FLASH_BANK_1) && (bank != FLASH_BANK_2)) || (sectors == NULL)) {
        return FLASH_STATUS_ERR_OP;
    }

    value = ((bank == FLASH_BANK_1) ? FLASH->optcr : FLASH->optcr1) >> FLASH_OPTCR_SECTOR_POS;
    if (flash_option_protection_mode_get() == FLASH_PROTECTION_WRP) {
        value = ~value;
    }
    *sectors = (flash_option_sector_mask_t)(value & FLASH_OPTION_SECTORS_ALL);
    return FLASH_STATUS_OK;
}

flash_status_t flash_option_rdp_set(flash_rdp_level_t level)
{
    flash_status_t status;
    uint32_t code;

    if ((level != FLASH_RDP_LEVEL_0) && (level != FLASH_RDP_LEVEL_1)) {
        return FLASH_STATUS_ERR_OP;
    }
    status = flash_option_staging_status();
    if (status != FLASH_STATUS_OK) {
        return status;
    }

    code = (level == FLASH_RDP_LEVEL_0) ? FLASH_RDP_CODE_LEVEL_0 : FLASH_RDP_CODE_LEVEL_1;
    MH_REG_MOD(FLASH->optcr, FLASH_OPTCR_RDP_MASK,
               MH_FIELD_PREP(FLASH_OPTCR_RDP_MASK, FLASH_OPTCR_RDP_POS, code));
    return FLASH_STATUS_OK;
}

flash_rdp_level_t flash_option_rdp_get(void)
{
    switch (MH_FIELD_GET(FLASH_OPTCR_RDP_MASK, FLASH_OPTCR_RDP_POS, FLASH->optcr)) {
    case FLASH_RDP_CODE_LEVEL_0:
        return FLASH_RDP_LEVEL_0;
    case FLASH_RDP_CODE_LEVEL_2:
        return FLASH_RDP_LEVEL_2;
    default:
        return FLASH_RDP_LEVEL_1;
    }
}

flash_status_t flash_option_dual_bank_boot_set(bool enable)
{
    flash_status_t status = flash_option_staging_status();

    if (status == FLASH_STATUS_OK) {
        MH_REG_MOD(FLASH->optcr, FLASH_OPTCR_BFB2_MASK, enable ? FLASH_OPTCR_BFB2_MASK : 0UL);
    }
    return status;
}

bool flash_option_dual_bank_boot_get(void)
{
    return (FLASH->optcr & FLASH_OPTCR_BFB2_MASK) != 0UL;
}

flash_status_t flash_bank1_erase(flash_voltage_range_t vrange)
{
    return flash_mass_erase(FLASH_BANK_1, vrange);
}

flash_status_t flash_bank2_erase(flash_voltage_range_t vrange)
{
    return flash_mass_erase(FLASH_BANK_2, vrange);
}

flash_status_t flash_option_bor_set(flash_bor_level_t level)
{
    flash_status_t status = flash_option_staging_status();

    if (status == FLASH_STATUS_OK) {
        MH_REG_MOD(FLASH->optcr, FLASH_OPTCR_BOR_MASK,
                   MH_FIELD_PREP(FLASH_OPTCR_BOR_MASK, FLASH_OPTCR_BOR_POS, level));
    }
    return status;
}

flash_bor_level_t flash_option_bor_get(void)
{
    return (flash_bor_level_t)MH_FIELD_GET(FLASH_OPTCR_BOR_MASK, FLASH_OPTCR_BOR_POS, FLASH->optcr);
}
