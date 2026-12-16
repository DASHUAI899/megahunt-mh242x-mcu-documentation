/**
 * @file    mh242x_sdio.c
 * @brief   Secure Digital Input/Output (SDIO) driver implementation for MH242x series MCUs.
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

#include "mh242x_sdio.h"
#include "mh242x_rcc.h"

#define SDIO_CLKCR_CLEAR_MASK     (0xFFFF8100UL)
#define SDIO_CLKCR_CLKEN_MASK     MH_BIT(8U)
#define SDIO_POWER_STATE_MASK     (0x03UL)
#define SDIO_POWER_ON_VAL         (0x03UL)
#define SDIO_POWER_OFF_VAL        (0x00UL)
#define SDIO_CMD_CLEAR_MASK       (0xFFFFF800UL)
#define SDIO_CMD_INDEX_MASK       (0x3FUL)
#define SDIO_CMD_CPSMEN_MASK      MH_BIT(10U)
#define SDIO_DCTRL_CLEAR_MASK     (0xFFFFFF08UL)
#define SDIO_DCTRL_DTEN_MASK      MH_BIT(0U)
#define SDIO_DCTRL_DMAEN_MASK     MH_BIT(3U)

void sdio_deinit(void)
{
    rcc_apb2_reset_enable(RCC_APB2_SDIO);
    rcc_apb2_reset_disable(RCC_APB2_SDIO);
}

void sdio_cfg_default(sdio_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->clock_div        = 0U;
    cfg->clock_edge       = SDIO_CLK_EDGE_RISING;
    cfg->clock_bypass     = SDIO_CLK_BYPASS_DISABLE;
    cfg->clock_power_save = SDIO_CLK_PWRSAV_DISABLE;
    cfg->bus_wide         = SDIO_BUS_WIDE_1B;
    cfg->hw_flow_ctrl     = SDIO_HWFC_DISABLE;
}

void sdio_init(const sdio_cfg_t *cfg)
{
    uint32_t clkcr;

    if (cfg == NULL) {
        return;
    }
    clkcr = SDIO->clkcr & SDIO_CLKCR_CLEAR_MASK;
    clkcr |= (uint32_t)cfg->clock_div | cfg->clock_power_save | cfg->clock_bypass |
             cfg->bus_wide | cfg->clock_edge | cfg->hw_flow_ctrl;
    SDIO->clkcr = clkcr;
}

void sdio_clock_enable(void)
{
    MH_REG_SET(SDIO->clkcr, SDIO_CLKCR_CLKEN_MASK);
}

void sdio_clock_disable(void)
{
    MH_REG_CLR(SDIO->clkcr, SDIO_CLKCR_CLKEN_MASK);
}

void sdio_power_on(void)
{
    SDIO->power = SDIO_POWER_ON_VAL;
}

void sdio_power_off(void)
{
    SDIO->power = SDIO_POWER_OFF_VAL;
}

uint32_t sdio_power_get(void)
{
    return SDIO->power & SDIO_POWER_STATE_MASK;
}

void sdio_cmd_send(const sdio_cmd_cfg_t *cfg)
{
    uint32_t cmd;

    if (cfg == NULL) {
        return;
    }
    SDIO->arg = cfg->arg;
    cmd = (SDIO->cmd & SDIO_CMD_CLEAR_MASK) | (cfg->cmd_index & SDIO_CMD_INDEX_MASK) |
          cfg->response | cfg->wait | (cfg->cpsm_enable ? SDIO_CMD_CPSMEN_MASK : 0UL);
    SDIO->cmd = cmd;
}

uint8_t sdio_cmd_resp_get(void)
{
    return (uint8_t)(SDIO->respcmd & SDIO_CMD_INDEX_MASK);
}

uint32_t sdio_resp_get(sdio_resp_reg_t resp_reg)
{
    switch (resp_reg) {
    case SDIO_RESP_REG1:
        return SDIO->resp1;
    case SDIO_RESP_REG2:
        return SDIO->resp2;
    case SDIO_RESP_REG3:
        return SDIO->resp3;
    case SDIO_RESP_REG4:
        return SDIO->resp4;
    default:
        return 0UL;
    }
}

void sdio_data_config(const sdio_data_cfg_t *cfg)
{
    uint32_t dctrl;

    if (cfg == NULL) {
        return;
    }
    SDIO->dtimer = cfg->timeout;
    SDIO->dlen   = cfg->length;
    dctrl = (SDIO->dctrl & SDIO_DCTRL_CLEAR_MASK) | cfg->block_size | cfg->direction |
            cfg->mode | (cfg->dpsm_enable ? SDIO_DCTRL_DTEN_MASK : 0UL);
    SDIO->dctrl = dctrl;
}

uint32_t sdio_data_read(void)
{
    return SDIO->fifo;
}

void sdio_data_write(uint32_t data)
{
    SDIO->fifo = data;
}

uint32_t sdio_fifo_count_get(void)
{
    return SDIO->fifocnt;
}

void sdio_dma_enable(void)
{
    MH_REG_SET(SDIO->dctrl, SDIO_DCTRL_DMAEN_MASK);
}

void sdio_dma_disable(void)
{
    MH_REG_CLR(SDIO->dctrl, SDIO_DCTRL_DMAEN_MASK);
}

void sdio_it_enable(uint32_t it)
{
    MH_REG_SET(SDIO->mask, it);
}

void sdio_it_disable(uint32_t it)
{
    MH_REG_CLR(SDIO->mask, it);
}

bool sdio_flag_get(uint32_t flag)
{
    return (SDIO->sta & flag) != 0UL;
}

void sdio_flag_clear(uint32_t flags)
{
    SDIO->icr = flags;
}

uint32_t sdio_data_count_get(void)
{
    return SDIO->dcount & ((1UL << 25U) - 1UL);
}

bool sdio_it_flag_get(sdio_flag_mask_t flags)
{
    return (SDIO->sta & SDIO->mask & flags) != 0UL;
}

#define SDIO_DCTRL_RWSTART_MASK    MH_BIT(8U)
#define SDIO_DCTRL_RWSTOP_MASK     MH_BIT(9U)
#define SDIO_DCTRL_RWMOD_MASK      MH_BIT(10U)
#define SDIO_DCTRL_SDIOEN_MASK     MH_BIT(11U)
#define SDIO_CMD_SDIOSUSPEND_MASK  MH_BIT(11U)
#define SDIO_CMD_ENCMDCOMPL_MASK   MH_BIT(12U)
#define SDIO_CMD_NIEN_MASK         MH_BIT(13U)
#define SDIO_CMD_CEATACMD_MASK     MH_BIT(14U)

void sdio_cmd_cfg_default(sdio_cmd_cfg_t *cfg)
{
    if (cfg != NULL) {
        cfg->arg         = 0UL;
        cfg->cmd_index   = 0UL;
        cfg->response    = SDIO_RESP_NONE;
        cfg->wait        = SDIO_WAIT_NO;
        cfg->cpsm_enable = false;
    }
}

void sdio_data_cfg_default(sdio_data_cfg_t *cfg)
{
    if (cfg != NULL) {
        cfg->timeout     = 0xFFFFFFFFUL;
        cfg->length      = 0UL;
        cfg->block_size  = SDIO_DATABLOCK_SIZE_1B;
        cfg->direction   = SDIO_DIR_TO_CARD;
        cfg->mode        = SDIO_MODE_BLOCK;
        cfg->dpsm_enable = false;
    }
}

void sdio_read_wait_start(bool enable)
{
    MH_REG_MOD(SDIO->dctrl, SDIO_DCTRL_RWSTART_MASK, enable ? SDIO_DCTRL_RWSTART_MASK : 0UL);
}

void sdio_read_wait_stop(bool enable)
{
    MH_REG_MOD(SDIO->dctrl, SDIO_DCTRL_RWSTOP_MASK, enable ? SDIO_DCTRL_RWSTOP_MASK : 0UL);
}

void sdio_read_wait_mode_set(sdio_read_wait_mode_t mode)
{
    MH_REG_MOD(SDIO->dctrl, SDIO_DCTRL_RWMOD_MASK,
               (mode == SDIO_READ_WAIT_CLK) ? SDIO_DCTRL_RWMOD_MASK : 0UL);
}

void sdio_operation_enable(void)
{
    MH_REG_SET(SDIO->dctrl, SDIO_DCTRL_SDIOEN_MASK);
}

void sdio_operation_disable(void)
{
    MH_REG_CLR(SDIO->dctrl, SDIO_DCTRL_SDIOEN_MASK);
}

void sdio_suspend_cmd_enable(void)
{
    MH_REG_SET(SDIO->cmd, SDIO_CMD_SDIOSUSPEND_MASK);
}

void sdio_suspend_cmd_disable(void)
{
    MH_REG_CLR(SDIO->cmd, SDIO_CMD_SDIOSUSPEND_MASK);
}

void sdio_ceata_cmd_completion_enable(void)
{
    MH_REG_SET(SDIO->cmd, SDIO_CMD_ENCMDCOMPL_MASK);
}

void sdio_ceata_cmd_completion_disable(void)
{
    MH_REG_CLR(SDIO->cmd, SDIO_CMD_ENCMDCOMPL_MASK);
}

void sdio_ceata_it_enable(void)
{
    /* CMD.NIEN is active-low: 0 enables CE-ATA device interrupts */
    MH_REG_CLR(SDIO->cmd, SDIO_CMD_NIEN_MASK);
}

void sdio_ceata_it_disable(void)
{
    MH_REG_SET(SDIO->cmd, SDIO_CMD_NIEN_MASK);
}

void sdio_ceata_cmd_enable(void)
{
    MH_REG_SET(SDIO->cmd, SDIO_CMD_CEATACMD_MASK);
}

void sdio_ceata_cmd_disable(void)
{
    MH_REG_CLR(SDIO->cmd, SDIO_CMD_CEATACMD_MASK);
}
