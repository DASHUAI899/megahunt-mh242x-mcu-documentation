/**
 * @file    mh242x_rtc.h
 * @brief   Real-Time Clock (RTC) calendar, wakeup, and backup register driver interface for MH242x series MCUs.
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

#ifndef MH242X_RTC_H
#define MH242X_RTC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

#define RTC_BKP_DR_COUNT (20U)

typedef enum {
    RTC_HOUR_FORMAT_24 = 0x00UL,
    RTC_HOUR_FORMAT_12 = 0x40UL
} rtc_hour_format_t;

typedef enum {
    RTC_FORMAT_BIN = 0U,
    RTC_FORMAT_BCD = 1U
} rtc_format_t;

typedef enum {
    RTC_AM = 0x00U,
    RTC_PM = 0x40U
} rtc_ampm_t;

typedef enum {
    RTC_WAKEUP_CLK_RTCCLK_DIV16  = 0x00UL,
    RTC_WAKEUP_CLK_RTCCLK_DIV8   = 0x01UL,
    RTC_WAKEUP_CLK_RTCCLK_DIV4   = 0x02UL,
    RTC_WAKEUP_CLK_RTCCLK_DIV2   = 0x03UL,
    RTC_WAKEUP_CLK_CK_SPRE_16BIT = 0x04UL,
    RTC_WAKEUP_CLK_CK_SPRE_17BIT = 0x06UL
} rtc_wakeup_clk_t;

typedef struct {
    rtc_hour_format_t hour_format;
    uint32_t          async_prediv;
    uint32_t          sync_prediv;
} rtc_cfg_t;

typedef struct {
    uint8_t    hours;
    uint8_t    minutes;
    uint8_t    seconds;
    rtc_ampm_t am_pm;
} rtc_time_t;

typedef struct {
    uint8_t weekday; /*!< 1 (Monday) .. 7 (Sunday) */
    uint8_t month;   /*!< 1 .. 12 */
    uint8_t date;    /*!< 1 .. 31 */
    uint8_t year;    /*!< 0 .. 99 */
} rtc_date_t;

#define RTC_FLAG_ALRAWF  MH_BIT(0U)
#define RTC_FLAG_ALRBWF  MH_BIT(1U)
#define RTC_FLAG_WUTWF   MH_BIT(2U)
#define RTC_FLAG_SHPF    MH_BIT(3U)
#define RTC_FLAG_INITS   MH_BIT(4U)
#define RTC_FLAG_RSF     MH_BIT(5U)
#define RTC_FLAG_INITF   MH_BIT(6U)
#define RTC_FLAG_ALRAF   MH_BIT(8U)
#define RTC_FLAG_ALRBF   MH_BIT(9U)
#define RTC_FLAG_WUTF    MH_BIT(10U)
#define RTC_FLAG_TSF     MH_BIT(11U)
#define RTC_FLAG_TSOVF   MH_BIT(12U)
#define RTC_FLAG_TAMP1F  MH_BIT(13U)
#define RTC_FLAG_TAMP2F  MH_BIT(14U)
#define RTC_FLAG_RECALPF MH_BIT(16U)
typedef uint32_t rtc_flag_mask_t;

#define RTC_IT_TAMP      MH_BIT(2U)  /*!< Enable tamper interrupt (TAFCR.TAMPIE) */
#define RTC_IT_ALRA      MH_BIT(12U)
#define RTC_IT_ALRB      MH_BIT(13U)
#define RTC_IT_WUT       MH_BIT(14U)
#define RTC_IT_TS        MH_BIT(15U)
#define RTC_IT_TAMP1     MH_BIT(17U) /*!< Tamper 1 interrupt pending check/clear */
#define RTC_IT_TAMP2     MH_BIT(18U) /*!< Tamper 2 interrupt pending check/clear */
typedef uint32_t rtc_it_mask_t;

/**
 * @brief  Fill RTC configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void        rtc_cfg_default(rtc_cfg_t *cfg);
/**
 * @brief  Initialize RTC peripheral according to cfg.
 * @param  cfg  Pointer to the module configuration structure.
 * @retval MH_OK on success, or negative mh_status_t error code.
 */
mh_status_t rtc_init(const rtc_cfg_t *cfg);
/**
 * @brief  Set RTC time.
 * @param  fmt  Parameter fmt.
 * @param  time  Parameter time.
 * @retval MH_OK on success, or negative mh_status_t error code.
 */
mh_status_t rtc_time_set(rtc_format_t fmt, const rtc_time_t *time);
/**
 * @brief  Get RTC time.
 * @param  fmt  Parameter fmt.
 * @param  time  Parameter time.
 */
void        rtc_time_get(rtc_format_t fmt, rtc_time_t *time);
/**
 * @brief  Set RTC date.
 * @param  fmt  Parameter fmt.
 * @param  date  Parameter date.
 * @retval MH_OK on success, or negative mh_status_t error code.
 */
mh_status_t rtc_date_set(rtc_format_t fmt, const rtc_date_t *date);
/**
 * @brief  Get RTC date.
 * @param  fmt  Parameter fmt.
 * @param  date  Parameter date.
 */
void        rtc_date_get(rtc_format_t fmt, rtc_date_t *date);

/**
 * @brief  Set RTC wakeup clock.
 * @param  clk  Parameter clk.
 */
void        rtc_wakeup_clock_set(rtc_wakeup_clk_t clk);
/**
 * @brief  Set RTC wakeup counter.
 * @param  count  Parameter count.
 */
void        rtc_wakeup_counter_set(uint16_t count);
/**
 * @brief  Enable RTC wakeup.
 */
void        rtc_wakeup_enable(void);
/**
 * @brief  Disable RTC wakeup.
 */
void        rtc_wakeup_disable(void);

/**
 * @brief  Enable RTC interrupt sources.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void        rtc_it_enable(rtc_it_mask_t it);
/**
 * @brief  Disable RTC interrupt sources.
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void        rtc_it_disable(rtc_it_mask_t it);
/**
 * @brief  Check whether the specified RTC status flag is set.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 * @retval true if active/set, false otherwise.
 */
bool        rtc_flag_get(rtc_flag_mask_t flag);
/**
 * @brief  Clear the specified RTC status flags.
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 */
void        rtc_flag_clear(rtc_flag_mask_t flag);

/**
 * @brief  RTC backup write operation.
 * @param  index  Zero-based register/slot index.
 * @param  data  Data value to write or transmit.
 */
void        rtc_backup_write(uint8_t index, uint32_t data);
/**
 * @brief  RTC backup read operation.
 * @param  index  Zero-based register/slot index.
 * @retval Operation result (uint32_t).
 */
uint32_t    rtc_backup_read(uint8_t index);

typedef enum {
    RTC_ALARM_A = 0U,
    RTC_ALARM_B = 1U
} rtc_alarm_t;

#define RTC_ALARM_IGNORE_SECONDS MH_BIT(7U)
#define RTC_ALARM_IGNORE_MINUTES MH_BIT(15U)
#define RTC_ALARM_IGNORE_HOURS   MH_BIT(23U)
#define RTC_ALARM_IGNORE_DAY     MH_BIT(31U)
typedef uint32_t rtc_alarm_mask_t;

typedef struct {
    rtc_time_t       time;     /*!< Binary hour, minute and second values. */
    uint8_t          day;      /*!< Day of month (1..31) or weekday (1..7). */
    bool             weekday;  /*!< Compare weekday instead of day of month. */
    rtc_alarm_mask_t ignore;   /*!< Fields excluded from the comparison. */
} rtc_alarm_cfg_t;

/** @brief Fill an alarm configuration for 01:00:00 on day 1 (AM in 12-hour mode). */
void rtc_alarm_cfg_default(rtc_alarm_cfg_t *cfg);
/** @brief Set a disabled alarm. Return MH_ERR_TIMEOUT if its register stays unwritable. */
mh_status_t rtc_alarm_set(rtc_alarm_t alarm, const rtc_alarm_cfg_t *cfg);
/** @brief Read the selected alarm configuration in binary form. */
mh_status_t rtc_alarm_get(rtc_alarm_t alarm, rtc_alarm_cfg_t *cfg);
/** @brief Enable the selected alarm. */
void rtc_alarm_enable(rtc_alarm_t alarm);
/** @brief Disable the selected alarm. */
void rtc_alarm_disable(rtc_alarm_t alarm);
/** @brief Return the programmed wakeup counter reload value. */
uint16_t rtc_wakeup_counter_get(void);
/** @brief Check whether an enabled alarm or wakeup interrupt is active. */
bool rtc_it_flag_get(rtc_it_mask_t it);

/** @brief Restore calendar, alarms and wakeup timer defaults and keep backup registers.
 *  @return MH_ERR_BUSY while initialization, shift or recalibration is active.
 *  @return MH_ERR_TIMEOUT if the wakeup write window or synchronization does not complete.
 */
mh_status_t rtc_deinit(void);

/** @brief RTC daylight saving time adjustment. */
typedef enum {
    RTC_DST_SUB1H = MH_BIT(17U),
    RTC_DST_ADD1H = MH_BIT(16U)
} rtc_dst_t;

/** @brief RTC daylight saving backup flag (CR.BKP). */
typedef enum {
    RTC_STORE_OP_RESET = 0x00000000UL,
    RTC_STORE_OP_SET   = MH_BIT(18U)
} rtc_store_op_t;

/** @brief RTC_ALARM output signal selection (CR.OSEL[22:21]). */
typedef enum {
    RTC_OUTPUT_DISABLE = 0x00000000UL,
    RTC_OUTPUT_ALARMA  = (1UL << 21U),
    RTC_OUTPUT_ALARMB  = (2UL << 21U),
    RTC_OUTPUT_WAKEUP  = (3UL << 21U)
} rtc_output_t;

/** @brief RTC_ALARM output polarity (CR.POL). */
typedef enum {
    RTC_OUTPUT_POL_HIGH = 0x00000000UL,
    RTC_OUTPUT_POL_LOW  = MH_BIT(20U)
} rtc_output_pol_t;

/** @brief RTC_ALARM output driver type (TAFCR.ALARMOUTTYPE). */
typedef enum {
    RTC_OUTPUT_TYPE_OPENDRAIN = 0x00000000UL,
    RTC_OUTPUT_TYPE_PUSHPULL  = MH_BIT(18U)
} rtc_output_type_t;

/** @brief RTC coarse calibration sign (CALIBR.DCS). */
typedef enum {
    RTC_CALIB_SIGN_POSITIVE = 0x00000000UL,
    RTC_CALIB_SIGN_NEGATIVE = MH_BIT(7U)
} rtc_calib_sign_t;

/** @brief RTC calibration output frequency (CR.COSEL). */
typedef enum {
    RTC_CALIB_OUT_512HZ = 0x00000000UL,
    RTC_CALIB_OUT_1HZ   = MH_BIT(19U)
} rtc_calib_out_t;

/** @brief RTC smooth calibration window period (CALR.CALW8 / CALW16). */
typedef enum {
    RTC_SMOOTH_CALIB_PERIOD_32S = 0x00000000UL,
    RTC_SMOOTH_CALIB_PERIOD_16S = MH_BIT(13U),
    RTC_SMOOTH_CALIB_PERIOD_8S  = MH_BIT(14U)
} rtc_smooth_calib_period_t;

/** @brief RTC timestamp active edge (CR.TSEDGE). */
typedef enum {
    RTC_TIMESTAMP_EDGE_RISING  = 0x00000000UL,
    RTC_TIMESTAMP_EDGE_FALLING = MH_BIT(3U)
} rtc_timestamp_edge_t;

/** @brief RTC tamper channel selection (TAFCR.TAMP1E / TAMP2E). */
typedef enum {
    RTC_TAMPER_1 = MH_BIT(0U),
    RTC_TAMPER_2 = MH_BIT(3U)
} rtc_tamper_t;

/** @brief RTC tamper active edge/level selection. */
typedef enum {
    RTC_TAMPER_TRIG_RISING_OR_LOW   = 0U,
    RTC_TAMPER_TRIG_FALLING_OR_HIGH = 1U
} rtc_tamper_trig_t;

/** @brief RTC tamper digital filter count (TAFCR.TAMPFLT[12:11]). */
typedef enum {
    RTC_TAMPER_FILTER_DISABLE = 0x00000000UL,
    RTC_TAMPER_FILTER_2SAMPLE = (1UL << 11U),
    RTC_TAMPER_FILTER_4SAMPLE = (2UL << 11U),
    RTC_TAMPER_FILTER_8SAMPLE = (3UL << 11U)
} rtc_tamper_filter_t;

/** @brief RTC tamper sampling frequency (TAFCR.TAMPFREQ[10:8]). */
typedef enum {
    RTC_TAMPER_FREQ_DIV32768 = (0UL << 8U),
    RTC_TAMPER_FREQ_DIV16384 = (1UL << 8U),
    RTC_TAMPER_FREQ_DIV8192  = (2UL << 8U),
    RTC_TAMPER_FREQ_DIV4096  = (3UL << 8U),
    RTC_TAMPER_FREQ_DIV2048  = (4UL << 8U),
    RTC_TAMPER_FREQ_DIV1024  = (5UL << 8U),
    RTC_TAMPER_FREQ_DIV512   = (6UL << 8U),
    RTC_TAMPER_FREQ_DIV256   = (7UL << 8U)
} rtc_tamper_freq_t;

/** @brief RTC tamper pin precharge duration (TAFCR.TAMPPRCH[14:13]). */
typedef enum {
    RTC_TAMPER_PRECHARGE_1CLK = (0UL << 13U),
    RTC_TAMPER_PRECHARGE_2CLK = (1UL << 13U),
    RTC_TAMPER_PRECHARGE_4CLK = (2UL << 13U),
    RTC_TAMPER_PRECHARGE_8CLK = (3UL << 13U)
} rtc_tamper_precharge_t;

/** @brief RTC tamper/timestamp AF pin mapping (TAFCR.TAMP1INSEL / TSINSEL). */
typedef enum {
    RTC_PIN_PC13 = 0U,
    RTC_PIN_PI8  = 1U
} rtc_af_pin_t;

/* Core control, write protection, init mode, synchro, and shadow bypass */
/** @brief Enable RTC register write protection (WPR = 0xFF). */
void        rtc_write_protection_enable(void);
/** @brief Disable RTC register write protection (WPR = 0xCA, 0x53). */
void        rtc_write_protection_disable(void);
/** @brief Enter RTC initialization mode (waits for ISR.INITF). */
mh_status_t rtc_init_mode_enter(void);
/** @brief Exit RTC initialization mode (clears ISR.INIT). */
void        rtc_init_mode_exit(void);
/** @brief Wait for RTC calendar shadow registers to synchronize (ISR.RSF). */
mh_status_t rtc_synchro_wait(void);
/** @brief Enable reference clock detection (CR.REFCKON). */
mh_status_t rtc_ref_clock_enable(void);
/** @brief Disable reference clock detection (CR.REFCKON). */
mh_status_t rtc_ref_clock_disable(void);
/** @brief Bypass calendar shadow registers (CR.BYPSHAD = 1). */
void        rtc_bypass_shadow_enable(void);
/** @brief Use calendar shadow registers (CR.BYPSHAD = 0). */
void        rtc_bypass_shadow_disable(void);

/* Time/Date defaults, subsecond, and alarm subsecond */
/** @brief Fill an rtc_time_t structure with default values (00:00:00 AM). */
void        rtc_time_cfg_default(rtc_time_t *time);
/** @brief Fill an rtc_date_t structure with default values (Monday, Jan 1, 00). */
void        rtc_date_cfg_default(rtc_date_t *date);
/** @brief Read the current RTC subsecond counter (SSR[15:0]). */
uint32_t    rtc_subsecond_get(void);
/** @brief Configure Alarm A/B subsecond value (0..0x7FFF) and comparison mask (0..15). */
void        rtc_alarm_subsecond_config(rtc_alarm_t alarm, uint16_t subsecond, uint8_t mask_bits);
/** @brief Read Alarm A/B subsecond comparison value (ALRMxSSR[14:0]). */
uint32_t    rtc_alarm_subsecond_get(rtc_alarm_t alarm);

/* Daylight saving, output pin, and calibration */
/** @brief Adjust calendar by +/-1 hour and update CR.BKP store operation bit. */
void        rtc_daylight_saving_config(rtc_dst_t adjustment, rtc_store_op_t store_op);
/** @brief Return the CR.BKP daylight saving store operation bit. */
uint32_t    rtc_store_operation_get(void);
/** @brief Configure RTC_ALARM output source and polarity (CR.OSEL / CR.POL). */
void        rtc_output_config(rtc_output_t output, rtc_output_pol_t polarity);
/** @brief Configure RTC_ALARM output pin type (TAFCR.ALARMOUTTYPE). */
void        rtc_output_type_set(rtc_output_type_t type);
/** @brief Configure coarse digital calibration sign and 5-bit value (0..31). */
mh_status_t rtc_coarse_calib_config(rtc_calib_sign_t sign, uint8_t value);
/** @brief Enable coarse digital calibration (CR.DCE). */
mh_status_t rtc_coarse_calib_enable(void);
/** @brief Disable coarse digital calibration (CR.DCE). */
mh_status_t rtc_coarse_calib_disable(void);
/** @brief Select calibration output frequency (512Hz or 1Hz, CR.COSEL). */
void        rtc_calib_output_config(rtc_calib_out_t output);
/** @brief Enable calibration output on RTC_CALIB pin (CR.COE). */
void        rtc_calib_output_enable(void);
/** @brief Disable calibration output (CR.COE). */
void        rtc_calib_output_disable(void);
/** @brief Configure smooth digital calibration (CALR). */
mh_status_t rtc_smooth_calib_config(rtc_smooth_calib_period_t period, bool plus_pulses,
                                    uint16_t minus_pulses);

/* Timestamp, tamper, synchronization shift, and interrupt pending clear */
/** @brief Enable timestamp capture on the selected edge (CR.TSEDGE / CR.TSE). */
void        rtc_timestamp_enable(rtc_timestamp_edge_t edge);
/** @brief Disable timestamp capture (CR.TSE). */
void        rtc_timestamp_disable(void);
/** @brief Read captured timestamp time and date in BIN or BCD format. */
void        rtc_timestamp_get(rtc_format_t fmt, rtc_time_t *time, rtc_date_t *date);
/** @brief Read captured timestamp subsecond value (TSSSR[15:0]). */
uint32_t    rtc_timestamp_subsecond_get(void);
/** @brief Select timestamp input pin (PC13 or PI8, TAFCR.TSINSEL). */
void        rtc_timestamp_pin_set(rtc_af_pin_t pin);
/** @brief Configure trigger edge/level for Tamper 1 or Tamper 2. */
void        rtc_tamper_trigger_set(rtc_tamper_t tamper, rtc_tamper_trig_t trigger);
/** @brief Enable Tamper 1 or Tamper 2 detection (TAFCR.TAMPxE). */
void        rtc_tamper_enable(rtc_tamper_t tamper);
/** @brief Disable Tamper 1 or Tamper 2 detection (TAFCR.TAMPxE). */
void        rtc_tamper_disable(rtc_tamper_t tamper);
/** @brief Configure tamper digital filter sample count (TAFCR.TAMPFLT). */
void        rtc_tamper_filter_set(rtc_tamper_filter_t filter);
/** @brief Configure tamper input sampling frequency (TAFCR.TAMPFREQ). */
void        rtc_tamper_sampling_freq_set(rtc_tamper_freq_t freq);
/** @brief Configure tamper pin precharge duration (TAFCR.TAMPPRCH). */
void        rtc_tamper_precharge_set(rtc_tamper_precharge_t duration);
/** @brief Enable internal pull-up on tamper pins (clears TAFCR.TAMPPUDIS). */
void        rtc_tamper_pullup_enable(void);
/** @brief Disable internal pull-up on tamper pins (sets TAFCR.TAMPPUDIS). */
void        rtc_tamper_pullup_disable(void);
/** @brief Enable timestamp capture upon tamper detection (TAFCR.TAMPTS). */
void        rtc_tamper_timestamp_enable(void);
/** @brief Disable timestamp capture upon tamper detection (TAFCR.TAMPTS). */
void        rtc_tamper_timestamp_disable(void);
/** @brief Select Tamper 1 input pin (PC13 or PI8, TAFCR.TAMP1INSEL). */
void        rtc_tamper_pin_set(rtc_af_pin_t pin);
/** @brief Shift RTC clock by optionally adding 1s and subtracting subsecond fraction (0..0x7FFF). */
mh_status_t rtc_synchro_shift_config(bool add_1s, uint16_t sub_fs);
/** @brief Clear selected RTC interrupt pending flags (RTC_IT_ALRA/ALRB/WUT/TS/TAMP1/TAMP2). */
void        rtc_it_flag_clear(rtc_it_mask_t it);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_RTC_H */
