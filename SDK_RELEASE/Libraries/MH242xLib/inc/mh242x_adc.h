/**
 * @file    mh242x_adc.h
 * @brief   Analog-to-Digital Converter (ADC) driver interface for MH242x series MCUs.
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

#ifndef MH242X_ADC_H
#define MH242X_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Valid ADC peripheral instances */
#define ADC_INSTANCE_VALID(x) (((x) == ADC1) || ((x) == ADC2) || ((x) == ADC3))

/**
 * @brief ADC input channel selection.
 */
typedef enum {
    ADC_CH_0        = 0U,
    ADC_CH_1        = 1U,
    ADC_CH_2        = 2U,
    ADC_CH_3        = 3U,
    ADC_CH_4        = 4U,
    ADC_CH_5        = 5U,
    ADC_CH_6        = 6U,
    ADC_CH_7        = 7U,
    ADC_CH_8        = 8U,
    ADC_CH_9        = 9U,
    ADC_CH_10       = 10U,
    ADC_CH_11       = 11U,
    ADC_CH_12       = 12U,
    ADC_CH_13       = 13U,
    ADC_CH_14       = 14U,
    ADC_CH_15       = 15U,
    ADC_CH_TEMPSENS = 16U,
    ADC_CH_VREFINT  = 17U,
    ADC_CH_VBAT     = 18U,
    ADC_CH_19       = 19U,
    ADC_CH_20       = 20U,
    ADC_CH_21       = 21U,
    ADC_CH_22       = 22U,
    ADC_CH_23       = 23U
} adc_channel_t;

/**
 * @brief ADC regular conversion sequence rank (1-based: 1..16).
 */
typedef enum {
    ADC_RANK_1  = 1U,
    ADC_RANK_2  = 2U,
    ADC_RANK_3  = 3U,
    ADC_RANK_4  = 4U,
    ADC_RANK_5  = 5U,
    ADC_RANK_6  = 6U,
    ADC_RANK_7  = 7U,
    ADC_RANK_8  = 8U,
    ADC_RANK_9  = 9U,
    ADC_RANK_10 = 10U,
    ADC_RANK_11 = 11U,
    ADC_RANK_12 = 12U,
    ADC_RANK_13 = 13U,
    ADC_RANK_14 = 14U,
    ADC_RANK_15 = 15U,
    ADC_RANK_16 = 16U
} adc_rank_t;

/**
 * @brief ADC channel sample time selection (in ADC clock cycles).
 */
typedef enum {
    ADC_SAMPLETIME_3CYCLES   = 0U,
    ADC_SAMPLETIME_15CYCLES  = 1U,
    ADC_SAMPLETIME_28CYCLES  = 2U,
    ADC_SAMPLETIME_56CYCLES  = 3U,
    ADC_SAMPLETIME_84CYCLES  = 4U,
    ADC_SAMPLETIME_112CYCLES = 5U,
    ADC_SAMPLETIME_144CYCLES = 6U,
    ADC_SAMPLETIME_480CYCLES = 7U
} adc_sample_time_t;

typedef enum {
    ADC_RES_12B = (0U << ADC_CR1_RES_POS),
    ADC_RES_10B = (1U << ADC_CR1_RES_POS),
    ADC_RES_8B  = (2U << ADC_CR1_RES_POS),
    ADC_RES_6B  = (3U << ADC_CR1_RES_POS)
} adc_res_t;

typedef enum {
    ADC_ALIGN_RIGHT = 0UL,
    ADC_ALIGN_LEFT  = ADC_CR2_ALIGN_MASK
} adc_align_t;

typedef enum {
    ADC_EXT_TRIG_EDGE_NONE    = (0UL << ADC_CR2_EXTEN_POS),
    ADC_EXT_TRIG_EDGE_RISING  = (1UL << ADC_CR2_EXTEN_POS),
    ADC_EXT_TRIG_EDGE_FALLING = (2UL << ADC_CR2_EXTEN_POS),
    ADC_EXT_TRIG_EDGE_BOTH    = (3UL << ADC_CR2_EXTEN_POS)
} adc_ext_trig_edge_t;

typedef enum {
    ADC_COMMON_MODE_INDEPENDENT = 0UL
} adc_common_mode_t;

typedef enum {
    ADC_PRESCALER_DIV2 = (0UL << ADC_CCR_ADCPRE_POS),
    ADC_PRESCALER_DIV4 = (1UL << ADC_CCR_ADCPRE_POS),
    ADC_PRESCALER_DIV6 = (2UL << ADC_CCR_ADCPRE_POS),
    ADC_PRESCALER_DIV8 = (3UL << ADC_CCR_ADCPRE_POS)
} adc_prescaler_t;

typedef enum {
    ADC_DMA_ACCESS_DISABLED = (0UL << ADC_CCR_DMA_POS),
    ADC_DMA_ACCESS_MODE1    = (1UL << ADC_CCR_DMA_POS),
    ADC_DMA_ACCESS_MODE2    = (2UL << ADC_CCR_DMA_POS),
    ADC_DMA_ACCESS_MODE3    = (3UL << ADC_CCR_DMA_POS)
} adc_dma_access_t;

typedef enum {
    ADC_TWO_SAMPLING_DELAY_5CYCLES  = (0UL << ADC_CCR_DELAY_POS),
    ADC_TWO_SAMPLING_DELAY_10CYCLES = (5UL << ADC_CCR_DELAY_POS),
    ADC_TWO_SAMPLING_DELAY_20CYCLES = (15UL << ADC_CCR_DELAY_POS)
} adc_sampling_delay_t;

typedef struct {
    adc_common_mode_t    mode;
    adc_prescaler_t      prescaler;
    adc_dma_access_t     dma_access;
    adc_sampling_delay_t two_sampling_delay;
} adc_common_cfg_t;

typedef struct {
    adc_res_t           resolution;
    bool                scan_mode;
    bool                continuous_mode;
    adc_ext_trig_edge_t ext_trig_edge;
    uint32_t            ext_trig_src;
    adc_align_t         data_align;
    uint8_t             nbr_of_conv;
} adc_cfg_t;

/**
 * @brief  Reset all ADC peripherals to their default state.
 */
void adc_deinit(void);

/**
 * @brief  Fill an adc_common_cfg_t structure with default values.
 * @param  cfg  Pointer to the common ADC configuration structure.
 */
void adc_common_cfg_default(adc_common_cfg_t *cfg);

/**
 * @brief  Initialize common ADC prescaler, multi-ADC mode, and DMA access mode.
 * @param  cfg  Pointer to the common ADC configuration structure.
 */
void adc_common_init(const adc_common_cfg_t *cfg);

/**
 * @brief  Fill an adc_cfg_t structure with default values (12-bit, single, right-aligned).
 * @param  cfg  Pointer to the ADC configuration structure.
 */
void adc_cfg_default(adc_cfg_t *cfg);

/**
 * @brief  Initialize the specified ADC peripheral.
 * @param  adc  ADC instance (ADC1, ADC2, or ADC3).
 * @param  cfg  Pointer to the ADC configuration structure (nbr_of_conv: 1..16).
 */
void adc_init(adc_reg_t *adc, const adc_cfg_t *cfg);

/**
 * @brief  Enable the specified ADC peripheral (sets CR2.ADON).
 * @param  adc  ADC instance (ADC1, ADC2, or ADC3).
 */
void adc_enable(adc_reg_t *adc);

/**
 * @brief  Disable the specified ADC peripheral (clears CR2.ADON).
 * @param  adc  ADC instance (ADC1, ADC2, or ADC3).
 */
void adc_disable(adc_reg_t *adc);

/**
 * @brief  Configure one channel slot in the regular conversion sequence.
 * @param  adc          ADC instance (see ADC_INSTANCE_VALID).
 * @param  channel      ADC input channel (adc_channel_t: ADC_CH_0 .. ADC_CH_VBAT).
 * @param  rank         1-based conversion sequence rank (adc_rank_t: ADC_RANK_1 .. ADC_RANK_16).
 * @param  sample_time  Channel sampling time (adc_sample_time_t: ADC_SAMPLETIME_3CYCLES .. ADC_SAMPLETIME_480CYCLES).
 */
void adc_regular_channel_config(adc_reg_t *adc, adc_channel_t channel, adc_rank_t rank,
                                adc_sample_time_t sample_time);

/**
 * @brief  Start a software-triggered conversion of the regular channel sequence.
 * @param  adc  ADC instance (ADC1, ADC2, or ADC3).
 */
void adc_sw_start(adc_reg_t *adc);

/**
 * @brief  Read the latest converted regular-channel result.
 * @param  adc  ADC instance (ADC1, ADC2, or ADC3).
 * @retval 16-bit conversion result from ADC->dr.
 */
uint16_t adc_data_get(const adc_reg_t *adc);

/**
 * @brief  Enable DMA requests for the specified ADC.
 * @param  adc  ADC instance (ADC1, ADC2, or ADC3).
 */
void adc_dma_enable(adc_reg_t *adc);

/**
 * @brief  Disable DMA requests for the specified ADC.
 * @param  adc  ADC instance (ADC1, ADC2, or ADC3).
 */
void adc_dma_disable(adc_reg_t *adc);

/**
 * @brief  Keep issuing DMA requests after the last transfer (CR2.DDS = 1).
 * @param  adc  ADC instance (ADC1, ADC2, or ADC3).
 */
void adc_dma_last_transfer_enable(adc_reg_t *adc);

/**
 * @brief  Stop issuing DMA requests after the last transfer (CR2.DDS = 0).
 * @param  adc  ADC instance (ADC1, ADC2, or ADC3).
 */
void adc_dma_last_transfer_disable(adc_reg_t *adc);

/**
 * @brief  Enable the internal VBAT measurement channel (CCR.VBATE).
 */
void adc_vbat_enable(void);

/**
 * @brief  Disable the internal VBAT measurement channel.
 */
void adc_vbat_disable(void);

/**
 * @brief  Enable the internal temperature sensor and VREFINT channels (CCR.TSVREFE).
 */
void adc_temp_vref_enable(void);

/**
 * @brief  Disable the internal temperature sensor and VREFINT channels.
 */
void adc_temp_vref_disable(void);

#define ADC_FLAG_AWD      MH_BIT(0U)
#define ADC_FLAG_EOC      MH_BIT(1U)
#define ADC_FLAG_JEOC     MH_BIT(2U)
#define ADC_FLAG_JSTRT    MH_BIT(3U)
#define ADC_FLAG_STRT     MH_BIT(4U)
#define ADC_FLAG_OVR      MH_BIT(5U)
typedef uint32_t adc_flag_mask_t;

/** @brief Enable ADC interrupts selected by ADC_FLAG_AWD, EOC, JEOC and OVR. */
void adc_it_enable(adc_reg_t *adc, adc_flag_mask_t flags);
/** @brief Disable selected ADC interrupts. Conversion-start flags have no interrupts. */
void adc_it_disable(adc_reg_t *adc, adc_flag_mask_t flags);
/** @brief Read selected raw ADC status flags. */
bool adc_flag_get(const adc_reg_t *adc, adc_flag_mask_t flags);
/** @brief Clear the selected latched ADC status flags. */
void adc_flag_clear(adc_reg_t *adc, adc_flag_mask_t flags);
/** @brief Check whether a selected ADC interrupt is enabled and pending. */
bool adc_it_flag_get(const adc_reg_t *adc, adc_flag_mask_t flags);
/** @brief Return the packed common data value in multimode. */
uint32_t adc_multi_data_get(void);

/** @brief Set the extra common ADC prescaler to a divisor of 1..8 with all ADCs disabled. */
mh_status_t adc_ext_clock_div_set(uint8_t divisor);
/** @brief Select the extended sampling mode for a channel (0..23) with its ADC disabled. */
mh_status_t adc_ext_sample_time_set(adc_reg_t *adc, adc_channel_t channel, bool enable);

typedef struct {
    adc_channel_t channel;
    adc_sample_time_t sample_time;
    uint16_t offset; /*!< 12-bit offset subtracted from the injected result. */
} adc_injected_channel_cfg_t;

typedef struct {
    adc_injected_channel_cfg_t channel[4]; /*!< Channels in conversion order. */
    uint8_t count;                         /*!< 1..4 channels. */
    uint8_t trigger_source;                /*!< Raw JEXTSEL encoding (0..15). */
    adc_ext_trig_edge_t trigger_edge;
    bool automatic;                         /*!< Run after regular conversion. */
    bool discontinuous;                     /*!< Advance one rank per trigger. */
} adc_injected_cfg_t;

/** @brief Load one channel-0 rank with software triggering. */
void adc_injected_cfg_default(adc_injected_cfg_t *cfg);
/** @brief Configure injected ranks, offsets and triggering while the ADC is disabled. */
mh_status_t adc_injected_init(adc_reg_t *adc, const adc_injected_cfg_t *cfg);
/** @brief Start a software-triggered injected conversion on an enabled ADC. */
mh_status_t adc_injected_sw_start(adc_reg_t *adc);
/** @brief Read the software start request bit, which hardware clears at start. */
bool adc_injected_sw_start_get(const adc_reg_t *adc);
/** @brief Read the raw injected conversion result for a 1-based rank. */
mh_status_t adc_injected_data_get(const adc_reg_t *adc, uint8_t rank, uint16_t *result);

typedef enum {
    ADC_WATCHDOG_DISABLED = 0U,
    ADC_WATCHDOG_REGULAR = 1U,
    ADC_WATCHDOG_INJECTED = 2U,
    ADC_WATCHDOG_BOTH = 3U
} adc_watchdog_group_t;

typedef struct {
    adc_watchdog_group_t group;
    adc_channel_t channel; /*!< Used only when single_channel is true. */
    uint16_t low_threshold;
    uint16_t high_threshold;
    bool single_channel;
} adc_watchdog_cfg_t;

/** @brief Configure watchdog thresholds and channel selection with the ADC disabled. */
mh_status_t adc_watchdog_config(adc_reg_t *adc, const adc_watchdog_cfg_t *cfg);

/** @brief Select EOC per conversion or per regular sequence with the ADC disabled. */
mh_status_t adc_eoc_each_conversion_set(adc_reg_t *adc, bool enable);

/** @brief Check whether a regular software-triggered conversion is still pending start (CR2.SWSTART). */
bool adc_sw_start_get(const adc_reg_t *adc);

/** @brief Enable or disable continuous conversion mode (CR2.CONT). */
void adc_continuous_mode_set(adc_reg_t *adc, bool enable);

/** @brief Set the regular discontinuous mode subgroup length (1..8 channels, CR1.DISCNUM). */
void adc_disc_mode_count_set(adc_reg_t *adc, uint8_t count);

/** @brief Enable discontinuous mode on regular channels (CR1.DISCEN). */
void adc_disc_mode_enable(adc_reg_t *adc);

/** @brief Disable discontinuous mode on regular channels (CR1.DISCEN). */
void adc_disc_mode_disable(adc_reg_t *adc);

/** @brief Enable or disable multi-ADC DMA requests after the last transfer (CCR.DDS). */
void adc_multi_dma_last_transfer_set(bool enable);

/** @brief Set analog watchdog 12-bit high and low thresholds (HTR/LTR). */
void adc_watchdog_thresholds_set(adc_reg_t *adc, uint16_t high_threshold, uint16_t low_threshold);

/** @brief Select the single channel monitored by the analog watchdog (CR1.AWDCH). */
void adc_watchdog_single_channel_set(adc_reg_t *adc, adc_channel_t channel);

/** @brief Configure one channel slot (rank 1..4) in the injected conversion sequence. */
void adc_injected_channel_config(adc_reg_t *adc, adc_channel_t channel, uint8_t rank,
                                 adc_sample_time_t sample_time);

/** @brief Set the injected conversion sequence length (1..4, JSQR.JL). */
void adc_injected_seq_len_set(adc_reg_t *adc, uint8_t length);

/** @brief Set the 12-bit data offset for an injected rank (1..4, JOFR1..JOFR4). */
void adc_injected_offset_set(adc_reg_t *adc, uint8_t rank, uint16_t offset);

/** @brief Configure external trigger source (0..15) and edge for the injected group. */
void adc_injected_ext_trig_config(adc_reg_t *adc, uint8_t trigger_source,
                                  adc_ext_trig_edge_t trigger_edge);

/** @brief Enable automatic injected group conversion after regular group (CR1.JAUTO). */
void adc_auto_injected_enable(adc_reg_t *adc);

/** @brief Disable automatic injected group conversion (CR1.JAUTO). */
void adc_auto_injected_disable(adc_reg_t *adc);

/** @brief Enable discontinuous mode on injected channels (CR1.JDISCEN). */
void adc_injected_disc_mode_enable(adc_reg_t *adc);

/** @brief Disable discontinuous mode on injected channels (CR1.JDISCEN). */
void adc_injected_disc_mode_disable(adc_reg_t *adc);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_ADC_H */
