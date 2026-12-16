/**
 * @file    mh242x_tim.h
 * @brief   General-purpose and advanced Timer (TIM) driver interface for MH242x series MCUs.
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

#ifndef MH242X_TIM_H
#define MH242X_TIM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Valid TIM peripheral instances */
#define TIM_INSTANCE_VALID(x)                                                               \
    (((x) == TIM1) || ((x) == TIM2) || ((x) == TIM3) || ((x) == TIM4) || ((x) == TIM5) ||   \
     ((x) == TIM6) || ((x) == TIM7) || ((x) == TIM8) || ((x) == TIM9) || ((x) == TIM10) ||  \
     ((x) == TIM11) || ((x) == TIM12) || ((x) == TIM13) || ((x) == TIM14) || ((x) == TIM20))

typedef enum {
    TIM_COUNTER_UP             = 0x0000U,
    TIM_COUNTER_DOWN           = 0x0010U,
    TIM_COUNTER_CENTER_ALIGN1  = 0x0020U,
    TIM_COUNTER_CENTER_ALIGN2  = 0x0040U,
    TIM_COUNTER_CENTER_ALIGN3  = 0x0060U
} tim_counter_mode_t;

typedef enum {
    TIM_CKD_DIV1 = 0x0000U,
    TIM_CKD_DIV2 = 0x0100U,
    TIM_CKD_DIV4 = 0x0200U
} tim_ckd_t;

typedef enum {
    TIM_OC_MODE_TIMING   = 0x0000U,
    TIM_OC_MODE_ACTIVE   = 0x0010U,
    TIM_OC_MODE_INACTIVE = 0x0020U,
    TIM_OC_MODE_TOGGLE   = 0x0030U,
    TIM_OC_MODE_PWM1     = 0x0060U,
    TIM_OC_MODE_PWM2     = 0x0070U
} tim_oc_mode_t;

typedef enum {
    TIM_OC_POLARITY_HIGH = 0x0000U,
    TIM_OC_POLARITY_LOW  = 0x0002U
} tim_oc_polarity_t;

typedef enum {
    TIM_CH_1 = 1U,
    TIM_CH_2 = 2U,
    TIM_CH_3 = 3U,
    TIM_CH_4 = 4U
} tim_channel_t;

typedef struct {
    uint16_t           prescaler;
    tim_counter_mode_t counter_mode;
    uint32_t           period;
    tim_ckd_t          clock_div;
    uint8_t            rep_counter;
} tim_base_cfg_t;

typedef struct {
    tim_oc_mode_t     mode;
    bool              output_enable;
    uint32_t          pulse;
    tim_oc_polarity_t polarity;
} tim_oc_cfg_t;

#define TIM_IT_UPDATE   (0x0001U)
#define TIM_IT_CC1      (0x0002U)
#define TIM_IT_CC2      (0x0004U)
#define TIM_IT_CC3      (0x0008U)
#define TIM_IT_CC4      (0x0010U)
#define TIM_IT_COM      (0x0020U)
#define TIM_IT_TRIGGER  (0x0040U)
#define TIM_IT_BREAK    (0x0080U)
typedef uint16_t tim_it_mask_t;

#define TIM_FLAG_UPDATE  (0x0001U)
#define TIM_FLAG_CC1     (0x0002U)
#define TIM_FLAG_CC2     (0x0004U)
#define TIM_FLAG_CC3     (0x0008U)
#define TIM_FLAG_CC4     (0x0010U)
#define TIM_FLAG_COM     (0x0020U)
#define TIM_FLAG_TRIGGER (0x0040U)
#define TIM_FLAG_BREAK   (0x0080U)
#define TIM_FLAG_CC1OF   (0x0200U)
#define TIM_FLAG_CC2OF   (0x0400U)
#define TIM_FLAG_CC3OF   (0x0800U)
#define TIM_FLAG_CC4OF   (0x1000U)
typedef uint16_t tim_flag_mask_t;

/**
 * @brief  Fill TIM configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void tim_base_cfg_default(tim_base_cfg_t *cfg);
/**
 * @brief  TIM base init operation.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @param  cfg  Pointer to the module configuration structure.
 */
void tim_base_init(tim_reg_t *tim, const tim_base_cfg_t *cfg);
/**
 * @brief  Enable TIM peripheral.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 */
void tim_enable(tim_reg_t *tim);
/**
 * @brief  Disable TIM peripheral.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 */
void tim_disable(tim_reg_t *tim);
/**
 * @brief  Enable TIM arr preload.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 */
void tim_arr_preload_enable(tim_reg_t *tim);
/**
 * @brief  Disable TIM arr preload.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 */
void tim_arr_preload_disable(tim_reg_t *tim);
/**
 * @brief  Set TIM counter.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @param  value  Parameter value.
 */
void tim_counter_set(tim_reg_t *tim, uint32_t value);
/**
 * @brief  Get TIM counter.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @retval Operation result (uint32_t).
 */
uint32_t tim_counter_get(const tim_reg_t *tim);

/**
 * @brief  Fill TIM configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void tim_oc_cfg_default(tim_oc_cfg_t *cfg);
/**
 * @brief  TIM oc init operation.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @param  ch  Channel selector enum.
 * @param  cfg  Pointer to the module configuration structure.
 */
void tim_oc_init(tim_reg_t *tim, tim_channel_t ch, const tim_oc_cfg_t *cfg);
/**
 * @brief  Enable TIM oc preload.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @param  ch  Channel selector enum.
 */
void tim_oc_preload_enable(tim_reg_t *tim, tim_channel_t ch);
/**
 * @brief  Disable TIM oc preload.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @param  ch  Channel selector enum.
 */
void tim_oc_preload_disable(tim_reg_t *tim, tim_channel_t ch);
/**
 * @brief  Set TIM compare.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @param  ch  Channel selector enum.
 * @param  value  Parameter value.
 */
void tim_compare_set(tim_reg_t *tim, tim_channel_t ch, uint32_t value);
/**
 * @brief  Enable TIM ctrl pwm outputs.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 */
void tim_ctrl_pwm_outputs_enable(tim_reg_t *tim);
/**
 * @brief  Disable TIM ctrl pwm outputs.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 */
void tim_ctrl_pwm_outputs_disable(tim_reg_t *tim);

/**
 * @brief  Enable TIM interrupt sources.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void tim_it_enable(tim_reg_t *tim, tim_it_mask_t it);
/**
 * @brief  Disable TIM interrupt sources.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void tim_it_disable(tim_reg_t *tim, tim_it_mask_t it);
/**
 * @brief  Check whether the specified TIM interrupt flag is active.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 * @retval true if active/set, false otherwise.
 */
bool tim_it_flag_get(const tim_reg_t *tim, tim_it_mask_t it);
/**
 * @brief  Clear the specified TIM interrupt pending flags.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void tim_it_flag_clear(tim_reg_t *tim, tim_it_mask_t it);
/**
 * @brief  Check whether the specified TIM status flag is set.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool tim_flag_get(const tim_reg_t *tim, tim_flag_mask_t flag);
/**
 * @brief  Clear the specified TIM status flags.
 * @param  tim  Timer instance (TIM1 .. TIM14 or TIM20).
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 */
void tim_flag_clear(tim_reg_t *tim, tim_flag_mask_t flag);

/** @brief Set the auto-reload register. A preloaded value takes effect on update. */
void tim_arr_set(tim_reg_t *tim, uint32_t period);
/** @brief Set the prescaler. Generate an update to load it immediately if requested. */
void tim_prescaler_set(tim_reg_t *tim, uint16_t prescaler, bool immediate);
/** @brief Read the prescaler register. */
uint16_t tim_prescaler_get(const tim_reg_t *tim);

typedef enum {
    TIM_IC_DIRECT = 1U,
    TIM_IC_INDIRECT = 2U,
    TIM_IC_TRIGGER = 3U
} tim_ic_input_t;

typedef enum {
    TIM_IC_RISING = 0U,
    TIM_IC_FALLING = 2U,
    TIM_IC_BOTH_EDGES = 10U
} tim_ic_edge_t;

typedef struct {
    tim_ic_input_t input;
    tim_ic_edge_t edge;
    uint8_t prescaler; /*!< 0..3: capture every 1, 2, 4 or 8 events. */
    uint8_t filter;    /*!< 0..15: input filter encoding. */
} tim_ic_cfg_t;

/** @brief Fill a direct rising-edge capture configuration. */
void tim_ic_cfg_default(tim_ic_cfg_t *cfg);
/** @brief Configure and enable a supported input capture channel. */
mh_status_t tim_ic_init(tim_reg_t *tim, tim_channel_t channel, const tim_ic_cfg_t *cfg);
/** @brief Read the capture/compare register for a supported channel. */
mh_status_t tim_capture_get(const tim_reg_t *tim, tim_channel_t channel, uint32_t *value);

#define TIM_DMA_UPDATE  MH_BIT(8U)
#define TIM_DMA_CC1     MH_BIT(9U)
#define TIM_DMA_CC2     MH_BIT(10U)
#define TIM_DMA_CC3     MH_BIT(11U)
#define TIM_DMA_CC4     MH_BIT(12U)
#define TIM_DMA_COM     MH_BIT(13U)
#define TIM_DMA_TRIGGER MH_BIT(14U)
typedef uint16_t tim_dma_mask_t;

/** @brief Enable selected DMA requests supported by this timer. */
void tim_dma_enable(tim_reg_t *tim, tim_dma_mask_t requests);
/** @brief Disable selected DMA requests supported by this timer. */
void tim_dma_disable(tim_reg_t *tim, tim_dma_mask_t requests);
/** @brief Configure the DMA burst register index (0..18) and transfer count (1..18). */
mh_status_t tim_dma_burst_config(tim_reg_t *tim, uint8_t register_index, uint8_t count);

typedef struct {
    uint8_t dead_time;    /*!< Raw DTG encoding. */
    uint8_t lock_level;   /*!< 0..3. Nonzero settings remain locked until reset. */
    bool idle_off_state;
    bool run_off_state;
    bool break_enable;
    bool break_active_high;
    bool automatic_output_enable;
} tim_break_cfg_t;

/** @brief Configure break and dead time for TIM1, TIM8 or TIM20 with main output disabled. */
mh_status_t tim_break_config(tim_reg_t *tim, const tim_break_cfg_t *cfg);
/** @brief Configure a complementary PWM output on an advanced timer channel 1..3. */
mh_status_t tim_oc_complementary_config(tim_reg_t *tim, tim_channel_t channel,
                                        bool active_low, bool enable);

/** @brief Reset TIM1..TIM14 or TIM20 to their hardware defaults.
 *  @return MH_ERR_PARAM if the instance has no confirmed reset bit in this driver.
 */
mh_status_t tim_deinit(tim_reg_t *tim);

/** @brief TIM update request source selection (CR1.URS). */
typedef enum {
    TIM_UPDATE_SRC_GLOBAL  = 0x0000U, /*!< Counter overflow/underflow, UG bit, or slave reset */
    TIM_UPDATE_SRC_REGULAR = 0x0004U  /*!< Counter overflow/underflow only */
} tim_update_src_t;

/** @brief TIM one-pulse mode selection (CR1.OPM). */
typedef enum {
    TIM_OPM_REPETITIVE = 0x0000U,
    TIM_OPM_SINGLE     = 0x0008U
} tim_opm_t;

/** @brief TIM forced output compare level (CCMRx.OCxM). */
typedef enum {
    TIM_FORCED_INACTIVE = 0x0040U,
    TIM_FORCED_ACTIVE   = 0x0050U
} tim_forced_oc_t;

/* TIM software event generation bitmasks (EGR) */
#define TIM_EVENT_UPDATE  MH_BIT(0U)
#define TIM_EVENT_CC1     MH_BIT(1U)
#define TIM_EVENT_CC2     MH_BIT(2U)
#define TIM_EVENT_CC3     MH_BIT(3U)
#define TIM_EVENT_CC4     MH_BIT(4U)
#define TIM_EVENT_COM     MH_BIT(5U)
#define TIM_EVENT_TRIGGER MH_BIT(6U)
#define TIM_EVENT_BREAK   MH_BIT(7U)
typedef uint16_t tim_event_mask_t;

/** @brief TIM trigger selection (SMCR.TS[6:4]). */
typedef enum {
    TIM_TS_ITR0    = 0x0000U,
    TIM_TS_ITR1    = 0x0010U,
    TIM_TS_ITR2    = 0x0020U,
    TIM_TS_ITR3    = 0x0030U,
    TIM_TS_TI1F_ED = 0x0040U,
    TIM_TS_TI1FP1  = 0x0050U,
    TIM_TS_TI2FP2  = 0x0060U,
    TIM_TS_ETRF    = 0x0070U
} tim_ts_t;

/** @brief TIM master mode TRGO output selection (CR2.MMS[6:4]). */
typedef enum {
    TIM_TRGO_RESET  = 0x0000U,
    TIM_TRGO_ENABLE = 0x0010U,
    TIM_TRGO_UPDATE = 0x0020U,
    TIM_TRGO_OC1    = 0x0030U,
    TIM_TRGO_OC1REF = 0x0040U,
    TIM_TRGO_OC2REF = 0x0050U,
    TIM_TRGO_OC3REF = 0x0060U,
    TIM_TRGO_OC4REF = 0x0070U
} tim_trgo_t;

/** @brief TIM slave mode selection (SMCR.SMS[2:0]). */
typedef enum {
    TIM_SLAVE_MODE_DISABLE = 0x0000U,
    TIM_SLAVE_MODE_RESET   = 0x0004U,
    TIM_SLAVE_MODE_GATED   = 0x0005U,
    TIM_SLAVE_MODE_TRIGGER = 0x0006U,
    TIM_SLAVE_MODE_EXT1    = 0x0007U
} tim_slave_mode_t;

/** @brief TIM external trigger prescaler (SMCR.ETPS[13:12]). */
typedef enum {
    TIM_ETR_PSC_OFF  = 0x0000U,
    TIM_ETR_PSC_DIV2 = 0x1000U,
    TIM_ETR_PSC_DIV4 = 0x2000U,
    TIM_ETR_PSC_DIV8 = 0x3000U
} tim_etr_psc_t;

/** @brief TIM external trigger polarity (SMCR.ETP). */
typedef enum {
    TIM_ETR_POL_NONINVERTED = 0x0000U,
    TIM_ETR_POL_INVERTED    = 0x8000U
} tim_etr_pol_t;

/** @brief TIM quadrature encoder interface mode (SMCR.SMS[2:0]). */
typedef enum {
    TIM_ENCODER_MODE_TI1  = 0x0001U,
    TIM_ENCODER_MODE_TI2  = 0x0002U,
    TIM_ENCODER_MODE_TI12 = 0x0003U
} tim_encoder_mode_t;

/** @brief TIM TIx external clock source selection. */
typedef enum {
    TIM_TI_EXT_CLK_TI1ED = 0x0040U,
    TIM_TI_EXT_CLK_TI1   = 0x0050U,
    TIM_TI_EXT_CLK_TI2   = 0x0060U
} tim_ti_ext_clk_t;

/* Time-base dynamic controls */
/** @brief Change the counter direction / center-aligned mode (CR1.CMS/DIR). */
void tim_counter_mode_set(tim_reg_t *tim, tim_counter_mode_t mode);
/** @brief Enable or disable update event generation (CR1.UDIS). */
void tim_update_disable_set(tim_reg_t *tim, bool disable);
/** @brief Select the update interrupt/DMA request source (CR1.URS). */
void tim_update_request_source_set(tim_reg_t *tim, tim_update_src_t src);
/** @brief Select repetitive or single one-pulse mode (CR1.OPM). */
void tim_one_pulse_mode_set(tim_reg_t *tim, tim_opm_t mode);
/** @brief Configure the dead-time / filter clock division ratio (CR1.CKD). */
void tim_clock_div_set(tim_reg_t *tim, tim_ckd_t ckd);

/* Output compare and channel dynamic controls */
/** @brief Change the output compare mode on a channel (disables CCx first). */
void tim_oc_mode_set(tim_reg_t *tim, tim_channel_t ch, tim_oc_mode_t mode);
/** @brief Force the output compare waveform active or inactive on a channel. */
void tim_forced_oc_set(tim_reg_t *tim, tim_channel_t ch, tim_forced_oc_t forced);
/** @brief Enable output compare fast mode on a channel (CCMRx.OCxFE). */
void tim_oc_fast_enable(tim_reg_t *tim, tim_channel_t ch);
/** @brief Disable output compare fast mode on a channel (CCMRx.OCxFE). */
void tim_oc_fast_disable(tim_reg_t *tim, tim_channel_t ch);
/** @brief Enable ETRF clearing of OCxREF on a channel (CCMRx.OCxCE). */
void tim_oc_clear_ref_enable(tim_reg_t *tim, tim_channel_t ch);
/** @brief Disable ETRF clearing of OCxREF on a channel (CCMRx.OCxCE). */
void tim_oc_clear_ref_disable(tim_reg_t *tim, tim_channel_t ch);
/** @brief Set main output compare polarity on a channel (CCER.CCxP). */
void tim_oc_polarity_set(tim_reg_t *tim, tim_channel_t ch, tim_oc_polarity_t polarity);
/** @brief Set complementary output compare polarity on channel 1..3 (CCER.CCxNP). */
void tim_oc_n_polarity_set(tim_reg_t *tim, tim_channel_t ch, tim_oc_polarity_t polarity);
/** @brief Enable capture/compare output on a channel (CCER.CCxE). */
void tim_cc_enable(tim_reg_t *tim, tim_channel_t ch);
/** @brief Disable capture/compare output on a channel (CCER.CCxE). */
void tim_cc_disable(tim_reg_t *tim, tim_channel_t ch);
/** @brief Enable complementary output on channel 1..3 (CCER.CCxNE). */
void tim_cc_n_enable(tim_reg_t *tim, tim_channel_t ch);
/** @brief Disable complementary output on channel 1..3 (CCER.CCxNE). */
void tim_cc_n_disable(tim_reg_t *tim, tim_channel_t ch);

/* Input capture, PWM input, BDTR default, COM, and events */
/** @brief Configure dual-channel PWM input mode (CH1 & CH2 with opposite polarity). */
mh_status_t tim_pwmi_config(tim_reg_t *tim, tim_channel_t channel, const tim_ic_cfg_t *cfg);
/** @brief Set input capture prescaler (0..3) on a channel. */
void tim_ic_prescaler_set(tim_reg_t *tim, tim_channel_t ch, uint8_t prescaler);
/** @brief Fill a tim_break_cfg_t structure with safe default values. */
void tim_break_cfg_default(tim_break_cfg_t *cfg);
/** @brief Select commutation event source: true = COMG+TRGI, false = COMG only (CR2.CCUS). */
void tim_com_select(tim_reg_t *tim, bool trigger_com);
/** @brief Enable or disable capture/compare preload control (CR2.CCPC). */
void tim_cc_preload_control(tim_reg_t *tim, bool enable);
/** @brief Generate software timer events (EGR). */
void tim_event_generate(tim_reg_t *tim, tim_event_mask_t events);
/** @brief Select CCx DMA request source: true = update event, false = CCx event (CR2.CCDS). */
void tim_cc_dma_select(tim_reg_t *tim, bool on_update);

/* Clocking, synchronization, encoder, Hall sensor, and option remap */
/** @brief Select internal clock source (clears SMCR.SMS). */
void tim_internal_clock_config(tim_reg_t *tim);
/** @brief Configure internal trigger (ITRx) as external clock mode 1. */
void tim_itrx_ext_clock_config(tim_reg_t *tim, tim_ts_t input_trigger);
/** @brief Configure TIx pin as external clock mode 1. */
void tim_tix_ext_clock_config(tim_reg_t *tim, tim_ti_ext_clk_t clk_src,
                              tim_ic_edge_t edge, uint8_t filter);
/** @brief Configure ETR as external clock mode 1. */
void tim_etr_clock_mode1_config(tim_reg_t *tim, tim_etr_psc_t psc,
                                tim_etr_pol_t pol, uint8_t filter);
/** @brief Configure ETR as external clock mode 2 (sets SMCR.ECE). */
void tim_etr_clock_mode2_config(tim_reg_t *tim, tim_etr_psc_t psc,
                                tim_etr_pol_t pol, uint8_t filter);
/** @brief Select the input trigger source (SMCR.TS). */
void tim_input_trigger_set(tim_reg_t *tim, tim_ts_t trigger);
/** @brief Select the master mode TRGO output trigger (CR2.MMS). */
void tim_output_trigger_set(tim_reg_t *tim, tim_trgo_t trgo);
/** @brief Select the slave mode (SMCR.SMS). */
void tim_slave_mode_set(tim_reg_t *tim, tim_slave_mode_t mode);
/** @brief Enable or disable master/slave synchronization delay (SMCR.MSM). */
void tim_master_slave_mode_set(tim_reg_t *tim, bool enable);
/** @brief Configure external trigger prescaler, polarity, and filter (SMCR.ETP/ETPS/ETF). */
void tim_etr_config(tim_reg_t *tim, tim_etr_psc_t psc, tim_etr_pol_t pol, uint8_t filter);
/** @brief Configure quadrature encoder interface mode on TI1/TI2. */
void tim_encoder_interface_config(tim_reg_t *tim, tim_encoder_mode_t mode,
                                  tim_ic_edge_t ic1_edge, tim_ic_edge_t ic2_edge);
/** @brief Enable Hall sensor XOR input (CH1/CH2/CH3 -> TI1, CR2.TI1S). */
void tim_hall_sensor_enable(tim_reg_t *tim);
/** @brief Disable Hall sensor XOR input (CR2.TI1S). */
void tim_hall_sensor_disable(tim_reg_t *tim);
/** @brief Write the timer input remap option register (OR, TIM2/TIM5/TIM11). */
void tim_remap_config(tim_reg_t *tim, uint16_t remap);

/** @brief TIM OCxREF clear source selection (SMCR.OCCS). */
typedef enum {
    TIM_OCREF_CLEAR_ETRF     = 0x0000U,
    TIM_OCREF_CLEAR_OCREFCLR = 0x0008U
} tim_ocref_clear_src_t;

/** @brief Select the OCREF clear input source (ETRF or OCREF_CLR, SMCR.OCCS). */
void tim_ocref_clear_source_set(tim_reg_t *tim, tim_ocref_clear_src_t src);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_TIM_H */
