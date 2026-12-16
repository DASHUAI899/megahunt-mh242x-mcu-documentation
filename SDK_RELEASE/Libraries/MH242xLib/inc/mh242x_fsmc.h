/**
 * @file    mh242x_fsmc.h
 * @brief   Flexible Static Memory Controller (FSMC) NOR/SRAM driver interface for MH242x series MCUs.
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

#ifndef MH242X_FSMC_H
#define MH242X_FSMC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

typedef enum {
    FSMC_BANK1_NORSRAM1 = 0U,
    FSMC_BANK1_NORSRAM2 = 2U,
    FSMC_BANK1_NORSRAM3 = 4U,
    FSMC_BANK1_NORSRAM4 = 6U
} fsmc_norsram_bank_t;

typedef enum {
    FSMC_MEM_TYPE_SRAM  = 0x00000000UL,
    FSMC_MEM_TYPE_PSRAM = 0x00000004UL,
    FSMC_MEM_TYPE_NOR   = 0x00000008UL
} fsmc_mem_type_t;

typedef enum {
    FSMC_DATA_WIDTH_8B  = 0x00000000UL,
    FSMC_DATA_WIDTH_16B = 0x00000010UL
} fsmc_data_width_t;

typedef enum {
    FSMC_ACCESS_MODE_A = 0x00000000UL,
    FSMC_ACCESS_MODE_B = 0x10000000UL,
    FSMC_ACCESS_MODE_C = 0x20000000UL,
    FSMC_ACCESS_MODE_D = 0x30000000UL
} fsmc_access_mode_t;

typedef struct {
    uint32_t           addr_setup_time;
    uint32_t           addr_hold_time;
    uint32_t           data_setup_time;
    uint32_t           bus_turnaround;
    uint32_t           clk_div;
    uint32_t           data_latency;
    fsmc_access_mode_t access_mode;
} fsmc_timing_cfg_t;

typedef struct {
    fsmc_norsram_bank_t      bank;
    bool                     data_addr_mux;
    fsmc_mem_type_t          mem_type;
    fsmc_data_width_t        mem_width;
    bool                     burst_enable;
    bool                     write_enable;
    bool                     extended_mode;
    bool                     write_burst;
    const fsmc_timing_cfg_t *read_timing;
    const fsmc_timing_cfg_t *write_timing;
} fsmc_norsram_cfg_t;

/**
 * @brief  Fill FSMC configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void fsmc_norsram_cfg_default(fsmc_norsram_cfg_t *cfg);
/**
 * @brief  FSMC norsram init operation.
 * @param  cfg  Pointer to the module configuration structure.
 */
void fsmc_norsram_init(const fsmc_norsram_cfg_t *cfg);
/**
 * @brief  Enable FSMC norsram.
 * @param  bank  Filter bank index (0..27).
 */
void fsmc_norsram_enable(fsmc_norsram_bank_t bank);
/**
 * @brief  Disable FSMC norsram.
 * @param  bank  Filter bank index (0..27).
 */
void fsmc_norsram_disable(fsmc_norsram_bank_t bank);

/** @brief Disable and restore only the specified NOR/PSRAM bank to its reset register values. */
mh_status_t fsmc_norsram_deinit(fsmc_norsram_bank_t bank);

/** @brief FSMC NAND / PC Card bank selection (Bank2/3 NAND, Bank4 PC Card). */
typedef enum {
    FSMC_BANK2_NAND   = 0x00000010UL,
    FSMC_BANK3_NAND   = 0x00000100UL,
    FSMC_BANK4_PCCARD = 0x00001000UL
} fsmc_nand_pccard_bank_t;

/** @brief FSMC NAND ECC page size selection (PCR.ECCPS[19:17]). */
typedef enum {
    FSMC_ECC_PAGE_256B  = 0x00000000UL,
    FSMC_ECC_PAGE_512B  = 0x00020000UL,
    FSMC_ECC_PAGE_1024B = 0x00040000UL,
    FSMC_ECC_PAGE_2048B = 0x00060000UL,
    FSMC_ECC_PAGE_4096B = 0x00080000UL,
    FSMC_ECC_PAGE_8192B = 0x000A0000UL
} fsmc_ecc_page_size_t;

/** @brief FSMC NAND / PC Card memory space timing configuration. */
typedef struct {
    uint32_t setup_time;      /*!< Setup time (0..254 HCLK cycles) */
    uint32_t wait_setup_time; /*!< Wait time (1..254 HCLK cycles) */
    uint32_t hold_setup_time; /*!< Hold time (1..254 HCLK cycles) */
    uint32_t hiz_setup_time;  /*!< HiZ time (0..254 HCLK cycles) */
} fsmc_nand_pccard_timing_t;

/** @brief FSMC NAND Flash bank configuration. */
typedef struct {
    fsmc_nand_pccard_bank_t          bank;          /*!< FSMC_BANK2_NAND or FSMC_BANK3_NAND */
    bool                             wait_feature;  /*!< Enable NWAIT wait feature (PCR.PWAITEN) */
    fsmc_data_width_t                mem_width;     /*!< 8-bit or 16-bit data bus width */
    bool                             ecc_enable;    /*!< Enable hardware ECC computation */
    fsmc_ecc_page_size_t             ecc_page_size; /*!< ECC page size */
    uint32_t                         tclr_time;     /*!< CLE to RE delay (0..15 HCLK cycles) */
    uint32_t                         tar_time;      /*!< ALE to RE delay (0..15 HCLK cycles) */
    const fsmc_nand_pccard_timing_t *common_timing; /*!< Common memory space timing */
    const fsmc_nand_pccard_timing_t *attrib_timing; /*!< Attribute memory space timing */
} fsmc_nand_cfg_t;

/** @brief FSMC PC Card (Bank4) configuration. */
typedef struct {
    bool                             wait_feature;  /*!< Enable NWAIT wait feature (PCR4.PWAITEN) */
    uint32_t                         tclr_time;     /*!< CLE to RE delay (0..15 HCLK cycles) */
    uint32_t                         tar_time;      /*!< ALE to RE delay (0..15 HCLK cycles) */
    const fsmc_nand_pccard_timing_t *common_timing; /*!< Common memory space timing */
    const fsmc_nand_pccard_timing_t *attrib_timing; /*!< Attribute memory space timing */
    const fsmc_nand_pccard_timing_t *io_timing;     /*!< I/O space timing */
} fsmc_pccard_cfg_t;

/* FSMC NAND / PC Card interrupt bitmasks (SR.IREN / ILEN / IFEN) */
#define FSMC_IT_RISING_EDGE   MH_BIT(3U)
#define FSMC_IT_LEVEL         MH_BIT(4U)
#define FSMC_IT_FALLING_EDGE  MH_BIT(5U)
typedef uint32_t fsmc_it_mask_t;

/* FSMC NAND / PC Card status flag bitmasks (SR.IRS / ILS / IFS / FEMPT) */
#define FSMC_FLAG_RISING_EDGE  MH_BIT(0U)
#define FSMC_FLAG_LEVEL        MH_BIT(1U)
#define FSMC_FLAG_FALLING_EDGE MH_BIT(2U)
#define FSMC_FLAG_FEMPT        MH_BIT(6U)
typedef uint32_t fsmc_flag_mask_t;

/* NAND Flash bank operations */
/** @brief Reset the specified FSMC NAND bank (Bank2 or Bank3) to default values. */
void     fsmc_nand_deinit(fsmc_nand_pccard_bank_t bank);
/** @brief Fill an fsmc_nand_cfg_t structure with default values. */
void     fsmc_nand_cfg_default(fsmc_nand_cfg_t *cfg);
/** @brief Initialize the specified FSMC NAND bank. */
void     fsmc_nand_init(const fsmc_nand_cfg_t *cfg);
/** @brief Enable the specified FSMC NAND bank (PCR.PBKEN). */
void     fsmc_nand_enable(fsmc_nand_pccard_bank_t bank);
/** @brief Disable the specified FSMC NAND bank (PCR.PBKEN). */
void     fsmc_nand_disable(fsmc_nand_pccard_bank_t bank);
/** @brief Enable hardware ECC computation for the specified NAND bank (PCR.ECCEN). */
void     fsmc_nand_ecc_enable(fsmc_nand_pccard_bank_t bank);
/** @brief Disable hardware ECC computation for the specified NAND bank (PCR.ECCEN). */
void     fsmc_nand_ecc_disable(fsmc_nand_pccard_bank_t bank);
/** @brief Read the computed ECC value from ECCR2/ECCR3. */
uint32_t fsmc_nand_ecc_get(fsmc_nand_pccard_bank_t bank);

/* PC Card (Bank4) operations */
/** @brief Reset the FSMC PC Card bank (Bank4) to default values. */
void fsmc_pccard_deinit(void);
/** @brief Fill an fsmc_pccard_cfg_t structure with default values. */
void fsmc_pccard_cfg_default(fsmc_pccard_cfg_t *cfg);
/** @brief Initialize the FSMC PC Card bank (Bank4). */
void fsmc_pccard_init(const fsmc_pccard_cfg_t *cfg);
/** @brief Enable the FSMC PC Card bank (PCR4.PBKEN). */
void fsmc_pccard_enable(void);
/** @brief Disable the FSMC PC Card bank (PCR4.PBKEN). */
void fsmc_pccard_disable(void);

/* FSMC NAND / PC Card interrupts and status flags */
/** @brief Enable selected FSMC interrupt sources on Bank2, Bank3, or Bank4. */
void fsmc_it_enable(fsmc_nand_pccard_bank_t bank, fsmc_it_mask_t it);
/** @brief Disable selected FSMC interrupt sources on Bank2, Bank3, or Bank4. */
void fsmc_it_disable(fsmc_nand_pccard_bank_t bank, fsmc_it_mask_t it);
/** @brief Check whether any selected FSMC status flag is set. */
bool fsmc_flag_get(fsmc_nand_pccard_bank_t bank, fsmc_flag_mask_t flag);
/** @brief Clear selected FSMC status flags (rising/level/falling edge). */
void fsmc_flag_clear(fsmc_nand_pccard_bank_t bank, fsmc_flag_mask_t flag);
/** @brief Check whether a selected FSMC interrupt is enabled and pending. */
bool fsmc_it_flag_get(fsmc_nand_pccard_bank_t bank, fsmc_it_mask_t it);
/** @brief Clear selected FSMC interrupt pending flags. */
void fsmc_it_flag_clear(fsmc_nand_pccard_bank_t bank, fsmc_it_mask_t it);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_FSMC_H */
