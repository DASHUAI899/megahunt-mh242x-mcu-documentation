/**
 * @file    mh242x_dac.h
 * @brief   Digital-to-Analog Converter (DAC) driver interface for MH242x series MCUs.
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

#ifndef MH242X_DAC_H
#define MH242X_DAC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

typedef enum {
    DAC_CH_1 = 0U,
    DAC_CH_2 = 16U
} dac_channel_t;

typedef enum {
    DAC_TRIG_NONE     = 0x00000000UL,
    DAC_TRIG_T6_TRGO  = 0x00000004UL,
    DAC_TRIG_T8_TRGO  = 0x0000000CUL,
    DAC_TRIG_T7_TRGO  = 0x00000014UL,
    DAC_TRIG_T5_TRGO  = 0x0000001CUL,
    DAC_TRIG_T2_TRGO  = 0x00000024UL,
    DAC_TRIG_T4_TRGO  = 0x0000002CUL,
    DAC_TRIG_EXT_IT9  = 0x00000034UL,
    DAC_TRIG_SOFTWARE = 0x0000003CUL
} dac_trigger_t;

typedef enum {
    DAC_WAVE_NONE     = 0x00000000UL,
    DAC_WAVE_NOISE    = 0x00000040UL,
    DAC_WAVE_TRIANGLE = 0x00000080UL
} dac_wave_t;

typedef enum {
    DAC_AMP_1    = 0x00000000UL,
    DAC_AMP_3    = 0x00000100UL,
    DAC_AMP_7    = 0x00000200UL,
    DAC_AMP_15   = 0x00000300UL,
    DAC_AMP_31   = 0x00000400UL,
    DAC_AMP_63   = 0x00000500UL,
    DAC_AMP_127  = 0x00000600UL,
    DAC_AMP_255  = 0x00000700UL,
    DAC_AMP_511  = 0x00000800UL,
    DAC_AMP_1023 = 0x00000900UL,
    DAC_AMP_2047 = 0x00000A00UL,
    DAC_AMP_4095 = 0x00000B00UL
} dac_amplitude_t;

typedef enum {
    DAC_ALIGN_12B_R = 0U,
    DAC_ALIGN_12B_L = 1U,
    DAC_ALIGN_8B_R  = 2U
} dac_align_t;

typedef struct {
    dac_trigger_t   trigger;
    dac_wave_t      wave;
    dac_amplitude_t lfsr_amplitude;
    bool            output_buffer_enable;
} dac_cfg_t;

/**
 * @brief  Reset DAC peripheral to its default state.
 */
void     dac_deinit(void);
/**
 * @brief  Fill DAC configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     dac_cfg_default(dac_cfg_t *cfg);
/**
 * @brief  Initialize DAC peripheral according to cfg.
 * @param  ch  Channel selector enum.
 * @param  cfg  Pointer to the module configuration structure.
 */
void     dac_init(dac_channel_t ch, const dac_cfg_t *cfg);
/**
 * @brief  Enable DAC peripheral.
 * @param  ch  Channel selector enum.
 */
void     dac_enable(dac_channel_t ch);
/**
 * @brief  Disable DAC peripheral.
 * @param  ch  Channel selector enum.
 */
void     dac_disable(dac_channel_t ch);
/**
 * @brief  Enable DAC sw trigger.
 * @param  ch  Channel selector enum.
 */
void     dac_sw_trigger_enable(dac_channel_t ch);
/**
 * @brief  Set DAC data.
 * @param  ch  Channel selector enum.
 * @param  align  Parameter align.
 * @param  data  Data value to write or transmit.
 */
void     dac_data_set(dac_channel_t ch, dac_align_t align, uint16_t data);
/**
 * @brief  Get DAC output.
 * @param  ch  Channel selector enum.
 * @retval Operation result (uint16_t).
 */
uint16_t dac_output_get(dac_channel_t ch);

/** @brief Trigger both DAC channels in one register write. */
void dac_dual_sw_trigger(void);
/** @brief Write both channel samples. Each input is unshifted, including in left-aligned mode. */
void dac_dual_data_set(dac_align_t align, uint16_t channel1, uint16_t channel2);
/** @brief Enable DMA requests for the selected DAC channel. */
void dac_dma_enable(dac_channel_t channel);
/** @brief Disable DMA requests for the selected DAC channel. */
void dac_dma_disable(dac_channel_t channel);
/** @brief Enable DMA underrun interrupts for the selected channel. */
void dac_underrun_it_enable(dac_channel_t channel);
/** @brief Disable DMA underrun interrupts for the selected channel. */
void dac_underrun_it_disable(dac_channel_t channel);
/** @brief Read the selected channel's DMA underrun status. */
bool dac_underrun_flag_get(dac_channel_t channel);
/** @brief Read the DMA underrun status when the corresponding interrupt is enabled. */
bool dac_underrun_it_flag_get(dac_channel_t channel);
/** @brief Clear the selected channel's DMA underrun flag. */
void dac_underrun_flag_clear(dac_channel_t channel);
/** @brief Dynamically enable noise or triangle wave generation on a DAC channel. */
void dac_wave_enable(dac_channel_t ch, dac_wave_t wave);
/** @brief Dynamically disable noise or triangle wave generation on a DAC channel. */
void dac_wave_disable(dac_channel_t ch, dac_wave_t wave);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_DAC_H */
