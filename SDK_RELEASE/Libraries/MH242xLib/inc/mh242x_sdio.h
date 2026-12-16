/**
 * @file    mh242x_sdio.h
 * @brief   Secure Digital Input/Output (SDIO) driver interface for MH242x series MCUs.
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

#ifndef MH242X_SDIO_H
#define MH242X_SDIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Clock & bus configuration */
#define SDIO_CLK_EDGE_RISING      (0x00000000UL)
#define SDIO_CLK_EDGE_FALLING     MH_BIT(13U)
#define SDIO_CLK_BYPASS_DISABLE   (0x00000000UL)
#define SDIO_CLK_BYPASS_ENABLE    MH_BIT(10U)
#define SDIO_CLK_PWRSAV_DISABLE   (0x00000000UL)
#define SDIO_CLK_PWRSAV_ENABLE    MH_BIT(9U)
#define SDIO_BUS_WIDE_1B          (0x00000000UL)
#define SDIO_BUS_WIDE_4B          (0x00000800UL)
#define SDIO_BUS_WIDE_8B          (0x00001000UL)
#define SDIO_HWFC_DISABLE         (0x00000000UL)
#define SDIO_HWFC_ENABLE          MH_BIT(14U)

/* Command response & wait */
#define SDIO_RESP_NONE            (0x00000000UL)
#define SDIO_RESP_SHORT           (0x00000040UL)
#define SDIO_RESP_LONG            (0x000000C0UL)
#define SDIO_WAIT_NO              (0x00000000UL)
#define SDIO_WAIT_IT              (0x00000100UL)
#define SDIO_WAIT_PEND            (0x00000200UL)

/* Response registers */
typedef enum {
    SDIO_RESP_REG1 = 0U,
    SDIO_RESP_REG2 = 1U,
    SDIO_RESP_REG3 = 2U,
    SDIO_RESP_REG4 = 3U
} sdio_resp_reg_t;

/* Data block sizes */
#define SDIO_DATABLOCK_SIZE_1B    (0x0UL << 4U)
#define SDIO_DATABLOCK_SIZE_4B    (0x2UL << 4U)
#define SDIO_DATABLOCK_SIZE_8B    (0x3UL << 4U)
#define SDIO_DATABLOCK_SIZE_64B   (0x6UL << 4U)
#define SDIO_DATABLOCK_SIZE_512B  (0x9UL << 4U)

/* Data transfer direction & mode */
#define SDIO_DIR_TO_CARD          (0x00000000UL)
#define SDIO_DIR_TO_SDIO          MH_BIT(1U)
#define SDIO_MODE_BLOCK           (0x00000000UL)
#define SDIO_MODE_STREAM          MH_BIT(2U)

/* Status & interrupt flags */
#define SDIO_FLAG_CCRCFAIL        MH_BIT(0U)
#define SDIO_FLAG_DCRCFAIL        MH_BIT(1U)
#define SDIO_FLAG_CTIMEOUT        MH_BIT(2U)
#define SDIO_FLAG_DTIMEOUT        MH_BIT(3U)
#define SDIO_FLAG_TXUNDERR        MH_BIT(4U)
#define SDIO_FLAG_RXOVERR         MH_BIT(5U)
#define SDIO_FLAG_CMDREND         MH_BIT(6U)
#define SDIO_FLAG_CMDSENT         MH_BIT(7U)
#define SDIO_FLAG_DATAEND         MH_BIT(8U)
#define SDIO_FLAG_STBITERR        MH_BIT(9U)
#define SDIO_FLAG_DBCKEND         MH_BIT(10U)
#define SDIO_FLAG_CMDACT          MH_BIT(11U)
#define SDIO_FLAG_TXACT           MH_BIT(12U)
#define SDIO_FLAG_RXACT           MH_BIT(13U)
#define SDIO_FLAG_TXFIFOHE        MH_BIT(14U)
#define SDIO_FLAG_RXFIFOHF        MH_BIT(15U)
#define SDIO_FLAG_TXFIFOF         MH_BIT(16U)
#define SDIO_FLAG_RXFIFOF         MH_BIT(17U)
#define SDIO_FLAG_TXFIFOE         MH_BIT(18U)
#define SDIO_FLAG_RXFIFOE         MH_BIT(19U)
#define SDIO_FLAG_TXDAVL          MH_BIT(20U)
#define SDIO_FLAG_RXDAVL          MH_BIT(21U)
#define SDIO_FLAG_SDIOIT          MH_BIT(22U)
#define SDIO_FLAG_CEATAEND        MH_BIT(23U)

#define SDIO_STATIC_FLAGS         (0x000005FFUL)
typedef uint32_t sdio_flag_mask_t;

typedef struct {
    uint32_t clock_edge;
    uint32_t clock_bypass;
    uint32_t clock_power_save;
    uint32_t bus_wide;
    uint32_t hw_flow_ctrl;
    uint8_t  clock_div;
} sdio_cfg_t;

typedef struct {
    uint32_t arg;
    uint32_t cmd_index;
    uint32_t response;
    uint32_t wait;
    bool     cpsm_enable;
} sdio_cmd_cfg_t;

typedef struct {
    uint32_t timeout;
    uint32_t length;
    uint32_t block_size;
    uint32_t direction;
    uint32_t mode;
    bool     dpsm_enable;
} sdio_data_cfg_t;

/**
 * @brief  Reset SDIO peripheral to its default state.
 */
void     sdio_deinit(void);
/**
 * @brief  Fill SDIO configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     sdio_cfg_default(sdio_cfg_t *cfg);
/**
 * @brief  Initialize SDIO peripheral according to cfg.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     sdio_init(const sdio_cfg_t *cfg);
/**
 * @brief  Enable SDIO clock.
 */
void     sdio_clock_enable(void);
/**
 * @brief  Disable SDIO clock.
 */
void     sdio_clock_disable(void);
/**
 * @brief  SDIO power on operation.
 */
void     sdio_power_on(void);
/**
 * @brief  SDIO power off operation.
 */
void     sdio_power_off(void);
/**
 * @brief  Get SDIO power.
 * @retval Operation result (uint32_t).
 */
uint32_t sdio_power_get(void);
/**
 * @brief  SDIO cmd send operation.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     sdio_cmd_send(const sdio_cmd_cfg_t *cfg);
/**
 * @brief  Get SDIO cmd resp.
 * @retval Operation result (uint8_t).
 */
uint8_t  sdio_cmd_resp_get(void);
/**
 * @brief  Get SDIO resp.
 * @param  resp_reg  Parameter resp_reg.
 * @retval Operation result (uint32_t).
 */
uint32_t sdio_resp_get(sdio_resp_reg_t resp_reg);
/**
 * @brief  Configure SDIO data.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     sdio_data_config(const sdio_data_cfg_t *cfg);
/**
 * @brief  SDIO data read operation.
 * @retval Operation result (uint32_t).
 */
uint32_t sdio_data_read(void);
/**
 * @brief  SDIO data write operation.
 * @param  data  Data value to write or transmit.
 */
void     sdio_data_write(uint32_t data);
/**
 * @brief  Get SDIO fifo count.
 * @retval Operation result (uint32_t).
 */
uint32_t sdio_fifo_count_get(void);
/**
 * @brief  Enable SDIO dma.
 */
void     sdio_dma_enable(void);
/**
 * @brief  Disable SDIO dma.
 */
void     sdio_dma_disable(void);
/**
 * @brief  Enable SDIO interrupt sources.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void     sdio_it_enable(sdio_flag_mask_t it);
/**
 * @brief  Disable SDIO interrupt sources.
 * @param  it  Interrupt bitmask (sdio_flag_mask_t: bitwise OR of SDIO_FLAG_*).
 */
void     sdio_it_disable(sdio_flag_mask_t it);
/**
 * @brief  Check whether the specified SDIO status flag is set.
 * @param  flag  Status flag bitmask (sdio_flag_mask_t: SDIO_FLAG_*).
 * @retval true if active/set, false otherwise.
 */
bool     sdio_flag_get(sdio_flag_mask_t flag);
/**
 * @brief  Clear the specified SDIO status flags.
 * @param  flags  Status flag bitmask (sdio_flag_mask_t: bitwise OR of SDIO_FLAG_*).
 */
void     sdio_flag_clear(sdio_flag_mask_t flags);

/** @brief Return the number of data bytes remaining in the transfer. */
uint32_t sdio_data_count_get(void);
/** @brief Check whether any selected SDIO interrupt is enabled and active. */
bool sdio_it_flag_get(sdio_flag_mask_t flags);

/** @brief SDIO Read-Wait signaling mode selection. */
typedef enum {
    SDIO_READ_WAIT_DATA2 = 0U, /*!< Read-Wait controlled via D2 line (DCTRL.RWMOD = 0) */
    SDIO_READ_WAIT_CLK   = 1U  /*!< Read-Wait controlled by stopping SDIO_CK (DCTRL.RWMOD = 1) */
} sdio_read_wait_mode_t;

/** @brief Fill an sdio_cmd_cfg_t structure with default values. */
void sdio_cmd_cfg_default(sdio_cmd_cfg_t *cfg);
/** @brief Fill an sdio_data_cfg_t structure with default values. */
void sdio_data_cfg_default(sdio_data_cfg_t *cfg);
/** @brief Assert or deassert SDIO Read-Wait start (DCTRL.RWSTART). */
void sdio_read_wait_start(bool enable);
/** @brief Assert or deassert SDIO Read-Wait stop (DCTRL.RWSTOP). */
void sdio_read_wait_stop(bool enable);
/** @brief Select SDIO Read-Wait signaling mode (DCTRL.RWMOD). */
void sdio_read_wait_mode_set(sdio_read_wait_mode_t mode);
/** @brief Enable SDIO-specific I/O card operations (DCTRL.SDIOEN). */
void sdio_operation_enable(void);
/** @brief Disable SDIO-specific I/O card operations (DCTRL.SDIOEN). */
void sdio_operation_disable(void);
/** @brief Enable SDIO suspend command flag (CMD.SDIOSUSPEND). */
void sdio_suspend_cmd_enable(void);
/** @brief Disable SDIO suspend command flag (CMD.SDIOSUSPEND). */
void sdio_suspend_cmd_disable(void);
/** @brief Enable CE-ATA command completion signal (CMD.ENCMDCOMPL). */
void sdio_ceata_cmd_completion_enable(void);
/** @brief Disable CE-ATA command completion signal (CMD.ENCMDCOMPL). */
void sdio_ceata_cmd_completion_disable(void);
/** @brief Enable CE-ATA device interrupts (clears active-low CMD.NIEN). */
void sdio_ceata_it_enable(void);
/** @brief Disable CE-ATA device interrupts (sets active-low CMD.NIEN). */
void sdio_ceata_it_disable(void);
/** @brief Mark the command as a CE-ATA command (CMD.CEATACMD). */
void sdio_ceata_cmd_enable(void);
/** @brief Clear the CE-ATA command bit (CMD.CEATACMD). */
void sdio_ceata_cmd_disable(void);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_SDIO_H */
