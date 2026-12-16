/**
 * @file    mh242x_rtc.c
 * @brief   Real-Time Clock (RTC) calendar, wakeup, and backup register driver implementation for MH242x series MCUs.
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

#include "mh242x_rtc.h"

#define RTC_WPR_KEY1          (0xCAUL)
#define RTC_WPR_KEY2          (0x53UL)
#define RTC_WPR_LOCK          (0xFFUL)

#define RTC_ISR_WUTWF_MASK    MH_BIT(2U)
#define RTC_ISR_RSF_MASK      MH_BIT(5U)
#define RTC_ISR_INITF_MASK    MH_BIT(6U)
#define RTC_ISR_INIT_MASK     MH_BIT(7U)
#define RTC_ISR_RSF_CLR_MASK  (0xFFFFFF5FUL)

#define RTC_CR_BYPSHAD_MASK   MH_BIT(5U)
#define RTC_CR_FMT_MASK       MH_BIT(6U)
#define RTC_CR_WUTE_MASK      MH_BIT(10U)
#define RTC_CR_WUCKSEL_MASK   (0x07UL)

#define RTC_PRER_PREDIV_S_MASK (0x7FFFUL)
#define RTC_PRER_PREDIV_A_POS  (16U)
#define RTC_PRER_PREDIV_A_MASK (0x7FUL << RTC_PRER_PREDIV_A_POS)

#define RTC_TR_RESERVED_MASK  (0x007F7F7FUL)
#define RTC_TR_PM_MASK        MH_BIT(22U)
#define RTC_TR_HOUR_POS       (16U)
#define RTC_TR_HOUR_MASK      (0x3FUL << RTC_TR_HOUR_POS)
#define RTC_TR_MIN_POS        (8U)
#define RTC_TR_MIN_MASK       (0x7FUL << RTC_TR_MIN_POS)
#define RTC_TR_SEC_POS        (0U)
#define RTC_TR_SEC_MASK       (0x7FUL << RTC_TR_SEC_POS)

#define RTC_DR_RESERVED_MASK  (0x00FFFF3FUL)
#define RTC_DR_YEAR_POS       (16U)
#define RTC_DR_YEAR_MASK      (0xFFUL << RTC_DR_YEAR_POS)
#define RTC_DR_WDU_POS        (13U)
#define RTC_DR_WDU_MASK       (0x07UL << RTC_DR_WDU_POS)
#define RTC_DR_MONTH_POS      (8U)
#define RTC_DR_MONTH_MASK     (0x1FUL << RTC_DR_MONTH_POS)
#define RTC_DR_DATE_POS       (0U)
#define RTC_DR_DATE_MASK      (0x3FUL << RTC_DR_DATE_POS)

#define RTC_INIT_TIMEOUT      (0x00010000UL)

static uint8_t rtc_bin_to_bcd(uint8_t val)
{
    return (uint8_t)(((val / 10U) << 4U) | (val % 10U));
}

static uint8_t rtc_bcd_to_bin(uint8_t val)
{
    return (uint8_t)(((val >> 4U) * 10U) + (val & 0x0FU));
}

static void rtc_write_protect_disable(void)
{
    RTC->wpr = RTC_WPR_KEY1;
    RTC->wpr = RTC_WPR_KEY2;
}

static void rtc_write_protect_enable(void)
{
    RTC->wpr = RTC_WPR_LOCK;
}

static mh_status_t rtc_enter_init_mode(void)
{
    uint32_t cnt = 0UL;

    if ((RTC->isr & RTC_ISR_INITF_MASK) == 0UL) {
        RTC->isr = 0xFFFFFFFFUL;
        while (((RTC->isr & RTC_ISR_INITF_MASK) == 0UL) && (cnt < RTC_INIT_TIMEOUT)) {
            cnt++;
        }
        if ((RTC->isr & RTC_ISR_INITF_MASK) == 0UL) {
            return MH_ERR_TIMEOUT;
        }
    }
    return MH_OK;
}

static void rtc_exit_init_mode(void)
{
    MH_REG_CLR(RTC->isr, RTC_ISR_INIT_MASK);
}

static mh_status_t rtc_wait_synchro(void)
{
    uint32_t cnt = 0UL;

    rtc_write_protect_disable();
    RTC->isr &= RTC_ISR_RSF_CLR_MASK;
    while (((RTC->isr & RTC_ISR_RSF_MASK) == 0UL) && (cnt < RTC_INIT_TIMEOUT)) {
        cnt++;
    }
    rtc_write_protect_enable();
    return ((RTC->isr & RTC_ISR_RSF_MASK) != 0UL) ? MH_OK : MH_ERR_TIMEOUT;
}

void rtc_cfg_default(rtc_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->hour_format  = RTC_HOUR_FORMAT_24;
    cfg->async_prediv = 0x7FUL;
    cfg->sync_prediv  = 0xFFUL;
}

mh_status_t rtc_init(const rtc_cfg_t *cfg)
{
    mh_status_t status;

    if (cfg == NULL) {
        return MH_ERR_PARAM;
    }

    rtc_write_protect_disable();
    status = rtc_enter_init_mode();
    if (status == MH_OK) {
        MH_REG_MOD(RTC->cr, RTC_CR_FMT_MASK, (uint32_t)cfg->hour_format);
        RTC->prer = (cfg->sync_prediv & RTC_PRER_PREDIV_S_MASK);
        RTC->prer |= MH_FIELD_PREP(RTC_PRER_PREDIV_A_MASK, RTC_PRER_PREDIV_A_POS, cfg->async_prediv);
        rtc_exit_init_mode();
    }
    rtc_write_protect_enable();
    return status;
}

mh_status_t rtc_time_set(rtc_format_t fmt, const rtc_time_t *time)
{
    mh_status_t status;
    uint8_t     hh;
    uint8_t     mm;
    uint8_t     ss;
    uint32_t    tr;

    if (time == NULL) {
        return MH_ERR_PARAM;
    }

    if (fmt == RTC_FORMAT_BIN) {
        hh = rtc_bin_to_bcd(time->hours);
        mm = rtc_bin_to_bcd(time->minutes);
        ss = rtc_bin_to_bcd(time->seconds);
    } else {
        hh = time->hours;
        mm = time->minutes;
        ss = time->seconds;
    }

    tr = MH_FIELD_PREP(RTC_TR_HOUR_MASK, RTC_TR_HOUR_POS, hh) |
         MH_FIELD_PREP(RTC_TR_MIN_MASK, RTC_TR_MIN_POS, mm) |
         MH_FIELD_PREP(RTC_TR_SEC_MASK, RTC_TR_SEC_POS, ss) |
         ((time->am_pm == RTC_PM) ? RTC_TR_PM_MASK : 0UL);

    rtc_write_protect_disable();
    status = rtc_enter_init_mode();
    if (status == MH_OK) {
        RTC->tr = tr & RTC_TR_RESERVED_MASK;
        rtc_exit_init_mode();
    }
    rtc_write_protect_enable();

    if ((status == MH_OK) && ((RTC->cr & RTC_CR_BYPSHAD_MASK) == 0UL)) {
        status = rtc_wait_synchro();
    }
    return status;
}

void rtc_time_get(rtc_format_t fmt, rtc_time_t *time)
{
    uint32_t tr;

    if (time == NULL) {
        return;
    }

    tr = RTC->tr & RTC_TR_RESERVED_MASK;
    time->hours   = (uint8_t)MH_FIELD_GET(RTC_TR_HOUR_MASK, RTC_TR_HOUR_POS, tr);
    time->minutes = (uint8_t)MH_FIELD_GET(RTC_TR_MIN_MASK, RTC_TR_MIN_POS, tr);
    time->seconds = (uint8_t)MH_FIELD_GET(RTC_TR_SEC_MASK, RTC_TR_SEC_POS, tr);
    time->am_pm   = ((tr & RTC_TR_PM_MASK) != 0UL) ? RTC_PM : RTC_AM;

    if (fmt == RTC_FORMAT_BIN) {
        time->hours   = rtc_bcd_to_bin(time->hours);
        time->minutes = rtc_bcd_to_bin(time->minutes);
        time->seconds = rtc_bcd_to_bin(time->seconds);
    }
}

mh_status_t rtc_date_set(rtc_format_t fmt, const rtc_date_t *date)
{
    mh_status_t status;
    uint8_t     yy;
    uint8_t     mm;
    uint8_t     dd;
    uint32_t    dr;

    if (date == NULL) {
        return MH_ERR_PARAM;
    }

    if (fmt == RTC_FORMAT_BIN) {
        yy = rtc_bin_to_bcd(date->year);
        mm = rtc_bin_to_bcd(date->month);
        dd = rtc_bin_to_bcd(date->date);
    } else {
        yy = date->year;
        mm = date->month;
        dd = date->date;
    }

    dr = MH_FIELD_PREP(RTC_DR_YEAR_MASK, RTC_DR_YEAR_POS, yy) |
         MH_FIELD_PREP(RTC_DR_WDU_MASK, RTC_DR_WDU_POS, date->weekday) |
         MH_FIELD_PREP(RTC_DR_MONTH_MASK, RTC_DR_MONTH_POS, mm) |
         MH_FIELD_PREP(RTC_DR_DATE_MASK, RTC_DR_DATE_POS, dd);

    rtc_write_protect_disable();
    status = rtc_enter_init_mode();
    if (status == MH_OK) {
        RTC->dr = dr & RTC_DR_RESERVED_MASK;
        rtc_exit_init_mode();
    }
    rtc_write_protect_enable();

    if ((status == MH_OK) && ((RTC->cr & RTC_CR_BYPSHAD_MASK) == 0UL)) {
        status = rtc_wait_synchro();
    }
    return status;
}

void rtc_date_get(rtc_format_t fmt, rtc_date_t *date)
{
    uint32_t dr;

    if (date == NULL) {
        return;
    }

    dr = RTC->dr & RTC_DR_RESERVED_MASK;
    date->year    = (uint8_t)MH_FIELD_GET(RTC_DR_YEAR_MASK, RTC_DR_YEAR_POS, dr);
    date->weekday = (uint8_t)MH_FIELD_GET(RTC_DR_WDU_MASK, RTC_DR_WDU_POS, dr);
    date->month   = (uint8_t)MH_FIELD_GET(RTC_DR_MONTH_MASK, RTC_DR_MONTH_POS, dr);
    date->date    = (uint8_t)MH_FIELD_GET(RTC_DR_DATE_MASK, RTC_DR_DATE_POS, dr);

    if (fmt == RTC_FORMAT_BIN) {
        date->year  = rtc_bcd_to_bin(date->year);
        date->month = rtc_bcd_to_bin(date->month);
        date->date  = rtc_bcd_to_bin(date->date);
    }
}

void rtc_wakeup_clock_set(rtc_wakeup_clk_t clk)
{
    rtc_write_protect_disable();
    MH_REG_MOD(RTC->cr, RTC_CR_WUCKSEL_MASK, (uint32_t)clk & RTC_CR_WUCKSEL_MASK);
    rtc_write_protect_enable();
}

void rtc_wakeup_counter_set(uint16_t count)
{
    rtc_write_protect_disable();
    RTC->wutr = (uint32_t)count;
    rtc_write_protect_enable();
}

void rtc_wakeup_enable(void)
{
    rtc_write_protect_disable();
    MH_REG_SET(RTC->cr, RTC_CR_WUTE_MASK);
    rtc_write_protect_enable();
}

void rtc_wakeup_disable(void)
{
    uint32_t cnt = 0UL;

    rtc_write_protect_disable();
    MH_REG_CLR(RTC->cr, RTC_CR_WUTE_MASK);
    while (((RTC->isr & RTC_ISR_WUTWF_MASK) == 0UL) && (cnt < RTC_INIT_TIMEOUT)) {
        cnt++;
    }
    rtc_write_protect_enable();
}

void rtc_it_enable(uint32_t it)
{
    rtc_write_protect_disable();
    MH_REG_SET(RTC->cr, it & (RTC_IT_ALRA | RTC_IT_ALRB | RTC_IT_WUT | RTC_IT_TS));
    if ((it & RTC_IT_TAMP) != 0UL) {
        MH_REG_SET(RTC->tafcr, RTC_IT_TAMP);
    }
    rtc_write_protect_enable();
}

void rtc_it_disable(uint32_t it)
{
    rtc_write_protect_disable();
    MH_REG_CLR(RTC->cr, it & (RTC_IT_ALRA | RTC_IT_ALRB | RTC_IT_WUT | RTC_IT_TS));
    if ((it & RTC_IT_TAMP) != 0UL) {
        MH_REG_CLR(RTC->tafcr, RTC_IT_TAMP);
    }
    rtc_write_protect_enable();
}

bool rtc_flag_get(uint32_t flag)
{
    return (RTC->isr & flag) != 0UL;
}

void rtc_flag_clear(uint32_t flag)
{
    RTC->isr = ((~(flag | RTC_ISR_INIT_MASK)) | (RTC->isr & RTC_ISR_INIT_MASK));
}

void rtc_backup_write(uint8_t index, uint32_t data)
{
    if (index < RTC_BKP_DR_COUNT) {
        RTC->bkpr[index] = data;
    }
}

uint32_t rtc_backup_read(uint8_t index)
{
    if (index >= RTC_BKP_DR_COUNT) {
        return 0UL;
    }
    return RTC->bkpr[index];
}

#define RTC_ALARM_ISR_A_WRITE      MH_BIT(0U)
#define RTC_ALARM_CR_A_ENABLE      MH_BIT(8U)
#define RTC_ALARM_DAY_POS          (24U)
#define RTC_ALARM_DAY_MASK         (0x3FUL << RTC_ALARM_DAY_POS)
#define RTC_ALARM_WEEKDAY_MASK     MH_BIT(30U)
#define RTC_ALARM_IGNORE_MASK      (RTC_ALARM_IGNORE_SECONDS | RTC_ALARM_IGNORE_MINUTES | \
                                    RTC_ALARM_IGNORE_HOURS | RTC_ALARM_IGNORE_DAY)
#define RTC_ALARM_VALID(alarm)     (((alarm) == RTC_ALARM_A) || ((alarm) == RTC_ALARM_B))

void rtc_alarm_cfg_default(rtc_alarm_cfg_t *cfg)
{
    if (cfg != NULL) {
        *cfg = (rtc_alarm_cfg_t){0};
        cfg->time.hours = 1U;
        cfg->day = 1U;
    }
}

mh_status_t rtc_alarm_set(rtc_alarm_t alarm, const rtc_alarm_cfg_t *cfg)
{
    uint32_t control;
    uint32_t write_flag;
    uint32_t count = 0UL;
    uint32_t value;
    bool twelve_hour;

    if (!RTC_ALARM_VALID(alarm) || (cfg == NULL)) {
        return MH_ERR_PARAM;
    }

    control = RTC->cr;
    twelve_hour = (control & RTC_CR_FMT_MASK) != 0UL;
    if ((cfg->time.hours > (twelve_hour ? 12U : 23U)) ||
        (twelve_hour && (cfg->time.hours == 0U)) ||
        (cfg->time.minutes > 59U) || (cfg->time.seconds > 59U) ||
        ((cfg->time.am_pm != RTC_AM) && (cfg->time.am_pm != RTC_PM)) ||
        (cfg->day == 0U) || (cfg->day > (cfg->weekday ? 7U : 31U)) ||
        ((cfg->ignore & ~RTC_ALARM_IGNORE_MASK) != 0UL)) {
        return MH_ERR_PARAM;
    }
    if ((control & (RTC_ALARM_CR_A_ENABLE << (uint32_t)alarm)) != 0UL) {
        return MH_ERR_BUSY;
    }

    write_flag = RTC_ALARM_ISR_A_WRITE << (uint32_t)alarm;
    while (((RTC->isr & write_flag) == 0UL) && (count < RTC_INIT_TIMEOUT)) {
        count++;
    }
    if ((RTC->isr & write_flag) == 0UL) {
        return MH_ERR_TIMEOUT;
    }

    value = cfg->ignore |
            MH_FIELD_PREP(RTC_ALARM_DAY_MASK, RTC_ALARM_DAY_POS, rtc_bin_to_bcd(cfg->day)) |
            MH_FIELD_PREP(RTC_TR_HOUR_MASK, RTC_TR_HOUR_POS, rtc_bin_to_bcd(cfg->time.hours)) |
            MH_FIELD_PREP(RTC_TR_MIN_MASK, RTC_TR_MIN_POS, rtc_bin_to_bcd(cfg->time.minutes)) |
            MH_FIELD_PREP(RTC_TR_SEC_MASK, RTC_TR_SEC_POS, rtc_bin_to_bcd(cfg->time.seconds)) |
            (cfg->weekday ? RTC_ALARM_WEEKDAY_MASK : 0UL) |
            ((twelve_hour && (cfg->time.am_pm == RTC_PM)) ? RTC_TR_PM_MASK : 0UL);

    rtc_write_protect_disable();
    if (alarm == RTC_ALARM_A) {
        RTC->alrmar = value;
    } else {
        RTC->alrmbr = value;
    }
    rtc_write_protect_enable();
    return MH_OK;
}

mh_status_t rtc_alarm_get(rtc_alarm_t alarm, rtc_alarm_cfg_t *cfg)
{
    uint32_t value;

    if (!RTC_ALARM_VALID(alarm) || (cfg == NULL)) {
        return MH_ERR_PARAM;
    }

    value = (alarm == RTC_ALARM_A) ? RTC->alrmar : RTC->alrmbr;
    cfg->time.hours = rtc_bcd_to_bin((uint8_t)MH_FIELD_GET(RTC_TR_HOUR_MASK, RTC_TR_HOUR_POS, value));
    cfg->time.minutes = rtc_bcd_to_bin((uint8_t)MH_FIELD_GET(RTC_TR_MIN_MASK, RTC_TR_MIN_POS, value));
    cfg->time.seconds = rtc_bcd_to_bin((uint8_t)MH_FIELD_GET(RTC_TR_SEC_MASK, RTC_TR_SEC_POS, value));
    cfg->time.am_pm = ((value & RTC_TR_PM_MASK) != 0UL) ? RTC_PM : RTC_AM;
    cfg->day = rtc_bcd_to_bin((uint8_t)MH_FIELD_GET(RTC_ALARM_DAY_MASK, RTC_ALARM_DAY_POS, value));
    cfg->weekday = (value & RTC_ALARM_WEEKDAY_MASK) != 0UL;
    cfg->ignore = value & RTC_ALARM_IGNORE_MASK;
    return MH_OK;
}

void rtc_alarm_enable(rtc_alarm_t alarm)
{
    if (RTC_ALARM_VALID(alarm)) {
        rtc_write_protect_disable();
        MH_REG_SET(RTC->cr, RTC_ALARM_CR_A_ENABLE << (uint32_t)alarm);
        rtc_write_protect_enable();
    }
}

void rtc_alarm_disable(rtc_alarm_t alarm)
{
    if (RTC_ALARM_VALID(alarm)) {
        rtc_write_protect_disable();
        MH_REG_CLR(RTC->cr, RTC_ALARM_CR_A_ENABLE << (uint32_t)alarm);
        rtc_write_protect_enable();
    }
}

uint16_t rtc_wakeup_counter_get(void)
{
    return (uint16_t)RTC->wutr;
}

bool rtc_it_flag_get(rtc_it_mask_t it)
{
    uint32_t cr_it   = it & (RTC_IT_ALRA | RTC_IT_ALRB | RTC_IT_WUT | RTC_IT_TS);
    uint32_t enabled = RTC->cr & cr_it;
    uint32_t isr     = RTC->isr;

    if ((isr & (enabled >> 4U)) != 0UL) {
        return true;
    }
    if ((RTC->tafcr & RTC_IT_TAMP) != 0UL) {
        if (((it & RTC_IT_TAMP1) != 0UL) && ((isr & RTC_FLAG_TAMP1F) != 0UL)) {
            return true;
        }
        if (((it & RTC_IT_TAMP2) != 0UL) && ((isr & RTC_FLAG_TAMP2F) != 0UL)) {
            return true;
        }
    }
    return false;
}

#define RTC_ISR_SHPF_MASK       MH_BIT(3U)
#define RTC_ISR_RECALPF_MASK    MH_BIT(16U)
#define RTC_CR_ALARMS_MASK      (MH_BIT(8U) | MH_BIT(9U))
#define RTC_DATE_RESET          (0x00002101UL)
#define RTC_PRESCALER_RESET     (0x007F00FFUL)
#define RTC_WAKEUP_RELOAD_RESET (0x0000FFFFUL)

mh_status_t rtc_deinit(void)
{
    uint32_t control = RTC->cr;
    uint32_t count = 0UL;
    mh_status_t status;

    if ((RTC->isr & (RTC_ISR_INIT_MASK | RTC_ISR_SHPF_MASK | RTC_ISR_RECALPF_MASK)) != 0UL) {
        return MH_ERR_BUSY;
    }

    rtc_write_protect_disable();
    RTC->cr = control & ~(RTC_CR_ALARMS_MASK | RTC_CR_WUTE_MASK);
    while (((RTC->isr & RTC_ISR_WUTWF_MASK) == 0UL) && (count < RTC_INIT_TIMEOUT)) {
        count++;
    }
    if ((RTC->isr & RTC_ISR_WUTWF_MASK) == 0UL) {
        RTC->cr = control;
        rtc_write_protect_enable();
        return MH_ERR_TIMEOUT;
    }

    status = rtc_enter_init_mode();
    if (status != MH_OK) {
        rtc_exit_init_mode();
        RTC->cr = control;
        rtc_write_protect_enable();
        return status;
    }

    RTC->cr = 0UL;
    RTC->tr = 0UL;
    RTC->dr = RTC_DATE_RESET;
    RTC->prer = RTC_PRESCALER_RESET;
    RTC->wutr = RTC_WAKEUP_RELOAD_RESET;
    RTC->calibr = 0UL;
    RTC->calr = 0UL;
    RTC->alrmar = 0UL;
    RTC->alrmbr = 0UL;
    RTC->alrmassr = 0UL;
    RTC->alrmbssr = 0UL;
    RTC->tafcr = 0UL;
    RTC->isr = 0UL;
    rtc_write_protect_enable();
    return rtc_wait_synchro();
}

#define RTC_CR_TSEDGE_MASK        MH_BIT(3U)
#define RTC_CR_REFCKON_MASK       MH_BIT(4U)
#define RTC_CR_DCE_MASK           MH_BIT(7U)
#define RTC_CR_TSE_MASK           MH_BIT(11U)
#define RTC_CR_BKP_MASK           MH_BIT(18U)
#define RTC_CR_COSEL_MASK         MH_BIT(19U)
#define RTC_CR_POL_MASK           MH_BIT(20U)
#define RTC_CR_OSEL_MASK          (0x3UL << 21U)
#define RTC_CR_COE_MASK           MH_BIT(23U)
#define RTC_ALRMSSR_SS_MASK       (0x7FFFUL)
#define RTC_ALRMSSR_MASKSS_POS    (24U)
#define RTC_ALRMSSR_MASKSS_MASK   (0xFUL << RTC_ALRMSSR_MASKSS_POS)
#define RTC_CALIBR_DC_MASK        (0x1FUL)
#define RTC_CALR_CALM_MASK        (0x01FFUL)
#define RTC_CALR_CALP_MASK        MH_BIT(15U)
#define RTC_SHIFTR_SUBFS_MASK     (0x7FFFUL)
#define RTC_SHIFTR_ADD1S_MASK     MH_BIT(31U)
#define RTC_TAFCR_TAMPTS_MASK     MH_BIT(7U)
#define RTC_TAFCR_TAMPFREQ_MASK   (0x7UL << 8U)
#define RTC_TAFCR_TAMPFLT_MASK    (0x3UL << 11U)
#define RTC_TAFCR_TAMPPRCH_MASK   (0x3UL << 13U)
#define RTC_TAFCR_TAMPPUDIS_MASK  MH_BIT(15U)
#define RTC_TAFCR_TAMP1INSEL_MASK MH_BIT(16U)
#define RTC_TAFCR_TSINSEL_MASK    MH_BIT(17U)
#define RTC_TAFCR_ALARMOUT_MASK   MH_BIT(18U)

void rtc_write_protection_enable(void)
{
    rtc_write_protect_enable();
}

void rtc_write_protection_disable(void)
{
    rtc_write_protect_disable();
}

mh_status_t rtc_init_mode_enter(void)
{
    return rtc_enter_init_mode();
}

void rtc_init_mode_exit(void)
{
    rtc_exit_init_mode();
}

mh_status_t rtc_synchro_wait(void)
{
    return rtc_wait_synchro();
}

mh_status_t rtc_ref_clock_enable(void)
{
    mh_status_t status;

    rtc_write_protect_disable();
    status = rtc_enter_init_mode();
    if (status == MH_OK) {
        MH_REG_SET(RTC->cr, RTC_CR_REFCKON_MASK);
        rtc_exit_init_mode();
    }
    rtc_write_protect_enable();
    return status;
}

mh_status_t rtc_ref_clock_disable(void)
{
    mh_status_t status;

    rtc_write_protect_disable();
    status = rtc_enter_init_mode();
    if (status == MH_OK) {
        MH_REG_CLR(RTC->cr, RTC_CR_REFCKON_MASK);
        rtc_exit_init_mode();
    }
    rtc_write_protect_enable();
    return status;
}

void rtc_bypass_shadow_enable(void)
{
    rtc_write_protect_disable();
    MH_REG_SET(RTC->cr, RTC_CR_BYPSHAD_MASK);
    rtc_write_protect_enable();
}

void rtc_bypass_shadow_disable(void)
{
    rtc_write_protect_disable();
    MH_REG_CLR(RTC->cr, RTC_CR_BYPSHAD_MASK);
    rtc_write_protect_enable();
}

void rtc_time_cfg_default(rtc_time_t *time)
{
    if (time != NULL) {
        time->hours   = 0U;
        time->minutes = 0U;
        time->seconds = 0U;
        time->am_pm   = RTC_AM;
    }
}

void rtc_date_cfg_default(rtc_date_t *date)
{
    if (date != NULL) {
        date->weekday = 1U;
        date->month   = 1U;
        date->date    = 1U;
        date->year    = 0U;
    }
}

uint32_t rtc_subsecond_get(void)
{
    uint32_t ss = RTC->ssr;
    /* Read DR to unlock shadow registers */
    (void)RTC->dr;
    return ss & 0xFFFFUL;
}

void rtc_alarm_subsecond_config(rtc_alarm_t alarm, uint16_t subsecond, uint8_t mask_bits)
{
    uint32_t reg_val;

    if (!RTC_ALARM_VALID(alarm)) {
        return;
    }
    reg_val = ((uint32_t)subsecond & RTC_ALRMSSR_SS_MASK) |
              MH_FIELD_PREP(RTC_ALRMSSR_MASKSS_MASK, RTC_ALRMSSR_MASKSS_POS, mask_bits);

    rtc_write_protect_disable();
    if (alarm == RTC_ALARM_A) {
        RTC->alrmassr = reg_val;
    } else {
        RTC->alrmbssr = reg_val;
    }
    rtc_write_protect_enable();
}

uint32_t rtc_alarm_subsecond_get(rtc_alarm_t alarm)
{
    if (alarm == RTC_ALARM_A) {
        return RTC->alrmassr & RTC_ALRMSSR_SS_MASK;
    }
    if (alarm == RTC_ALARM_B) {
        return RTC->alrmbssr & RTC_ALRMSSR_SS_MASK;
    }
    return 0UL;
}

void rtc_daylight_saving_config(rtc_dst_t adjustment, rtc_store_op_t store_op)
{
    rtc_write_protect_disable();
    MH_REG_CLR(RTC->cr, RTC_CR_BKP_MASK);
    MH_REG_SET(RTC->cr, ((uint32_t)adjustment & (RTC_DST_ADD1H | RTC_DST_SUB1H)) |
                        ((uint32_t)store_op & RTC_CR_BKP_MASK));
    rtc_write_protect_enable();
}

uint32_t rtc_store_operation_get(void)
{
    return RTC->cr & RTC_CR_BKP_MASK;
}

void rtc_output_config(rtc_output_t output, rtc_output_pol_t polarity)
{
    rtc_write_protect_disable();
    MH_REG_MOD(RTC->cr, RTC_CR_OSEL_MASK | RTC_CR_POL_MASK,
               ((uint32_t)output & RTC_CR_OSEL_MASK) |
               ((uint32_t)polarity & RTC_CR_POL_MASK));
    rtc_write_protect_enable();
}

void rtc_output_type_set(rtc_output_type_t type)
{
    MH_REG_MOD(RTC->tafcr, RTC_TAFCR_ALARMOUT_MASK,
               (uint32_t)type & RTC_TAFCR_ALARMOUT_MASK);
}

mh_status_t rtc_coarse_calib_config(rtc_calib_sign_t sign, uint8_t value)
{
    mh_status_t status;

    rtc_write_protect_disable();
    status = rtc_enter_init_mode();
    if (status == MH_OK) {
        RTC->calibr = ((uint32_t)sign & MH_BIT(7U)) | ((uint32_t)value & RTC_CALIBR_DC_MASK);
        rtc_exit_init_mode();
    }
    rtc_write_protect_enable();
    return status;
}

mh_status_t rtc_coarse_calib_enable(void)
{
    mh_status_t status;

    rtc_write_protect_disable();
    status = rtc_enter_init_mode();
    if (status == MH_OK) {
        MH_REG_SET(RTC->cr, RTC_CR_DCE_MASK);
        rtc_exit_init_mode();
    }
    rtc_write_protect_enable();
    return status;
}

mh_status_t rtc_coarse_calib_disable(void)
{
    mh_status_t status;

    rtc_write_protect_disable();
    status = rtc_enter_init_mode();
    if (status == MH_OK) {
        MH_REG_CLR(RTC->cr, RTC_CR_DCE_MASK);
        rtc_exit_init_mode();
    }
    rtc_write_protect_enable();
    return status;
}

void rtc_calib_output_config(rtc_calib_out_t output)
{
    rtc_write_protect_disable();
    MH_REG_MOD(RTC->cr, RTC_CR_COSEL_MASK, (uint32_t)output & RTC_CR_COSEL_MASK);
    rtc_write_protect_enable();
}

void rtc_calib_output_enable(void)
{
    rtc_write_protect_disable();
    MH_REG_SET(RTC->cr, RTC_CR_COE_MASK);
    rtc_write_protect_enable();
}

void rtc_calib_output_disable(void)
{
    rtc_write_protect_disable();
    MH_REG_CLR(RTC->cr, RTC_CR_COE_MASK);
    rtc_write_protect_enable();
}

mh_status_t rtc_smooth_calib_config(rtc_smooth_calib_period_t period, bool plus_pulses,
                                    uint16_t minus_pulses)
{
    uint32_t cnt = 0UL;

    rtc_write_protect_disable();
    while (((RTC->isr & RTC_ISR_RECALPF_MASK) != 0UL) && (cnt < RTC_INIT_TIMEOUT)) {
        cnt++;
    }
    if ((RTC->isr & RTC_ISR_RECALPF_MASK) != 0UL) {
        rtc_write_protect_enable();
        return MH_ERR_TIMEOUT;
    }

    RTC->calr = ((uint32_t)period & (MH_BIT(13U) | MH_BIT(14U))) |
                (plus_pulses ? RTC_CALR_CALP_MASK : 0UL) |
                ((uint32_t)minus_pulses & RTC_CALR_CALM_MASK);
    rtc_write_protect_enable();
    return MH_OK;
}

void rtc_timestamp_enable(rtc_timestamp_edge_t edge)
{
    rtc_write_protect_disable();
    MH_REG_MOD(RTC->cr, RTC_CR_TSEDGE_MASK | RTC_CR_TSE_MASK,
               ((uint32_t)edge & RTC_CR_TSEDGE_MASK) | RTC_CR_TSE_MASK);
    rtc_write_protect_enable();
}

void rtc_timestamp_disable(void)
{
    rtc_write_protect_disable();
    MH_REG_CLR(RTC->cr, RTC_CR_TSE_MASK);
    rtc_write_protect_enable();
}

void rtc_timestamp_get(rtc_format_t fmt, rtc_time_t *time, rtc_date_t *date)
{
    uint32_t tmptime;
    uint32_t tmpdate;

    tmptime = RTC->tstr & RTC_TR_RESERVED_MASK;
    tmpdate = RTC->tsdr & RTC_DR_RESERVED_MASK;

    if (time != NULL) {
        time->hours   = (uint8_t)MH_FIELD_GET(RTC_TR_HOUR_MASK, RTC_TR_HOUR_POS, tmptime);
        time->minutes = (uint8_t)MH_FIELD_GET(RTC_TR_MIN_MASK, RTC_TR_MIN_POS, tmptime);
        time->seconds = (uint8_t)MH_FIELD_GET(RTC_TR_SEC_MASK, RTC_TR_SEC_POS, tmptime);
        time->am_pm   = ((tmptime & RTC_TR_PM_MASK) != 0UL) ? RTC_PM : RTC_AM;
        if (fmt == RTC_FORMAT_BIN) {
            time->hours   = rtc_bcd_to_bin(time->hours);
            time->minutes = rtc_bcd_to_bin(time->minutes);
            time->seconds = rtc_bcd_to_bin(time->seconds);
        }
    }
    if (date != NULL) {
        date->year    = 0U;
        date->weekday = (uint8_t)MH_FIELD_GET(RTC_DR_WDU_MASK, RTC_DR_WDU_POS, tmpdate);
        date->month   = (uint8_t)MH_FIELD_GET(RTC_DR_MONTH_MASK, RTC_DR_MONTH_POS, tmpdate);
        date->date    = (uint8_t)MH_FIELD_GET(RTC_DR_DATE_MASK, RTC_DR_DATE_POS, tmpdate);
        if (fmt == RTC_FORMAT_BIN) {
            date->month = rtc_bcd_to_bin(date->month);
            date->date  = rtc_bcd_to_bin(date->date);
        }
    }
}

uint32_t rtc_timestamp_subsecond_get(void)
{
    return RTC->tsssr & 0xFFFFUL;
}

void rtc_timestamp_pin_set(rtc_af_pin_t pin)
{
    MH_REG_MOD(RTC->tafcr, RTC_TAFCR_TSINSEL_MASK,
               (pin == RTC_PIN_PI8) ? RTC_TAFCR_TSINSEL_MASK : 0UL);
}

void rtc_tamper_trigger_set(rtc_tamper_t tamper, rtc_tamper_trig_t trigger)
{
    uint32_t trg_mask = ((uint32_t)tamper << 1U) & (MH_BIT(1U) | MH_BIT(4U));

    MH_REG_MOD(RTC->tafcr, trg_mask,
               (trigger == RTC_TAMPER_TRIG_FALLING_OR_HIGH) ? trg_mask : 0UL);
}

void rtc_tamper_enable(rtc_tamper_t tamper)
{
    MH_REG_SET(RTC->tafcr, (uint32_t)tamper & (RTC_TAMPER_1 | RTC_TAMPER_2));
}

void rtc_tamper_disable(rtc_tamper_t tamper)
{
    MH_REG_CLR(RTC->tafcr, (uint32_t)tamper & (RTC_TAMPER_1 | RTC_TAMPER_2));
}

void rtc_tamper_filter_set(rtc_tamper_filter_t filter)
{
    MH_REG_MOD(RTC->tafcr, RTC_TAFCR_TAMPFLT_MASK, (uint32_t)filter & RTC_TAFCR_TAMPFLT_MASK);
}

void rtc_tamper_sampling_freq_set(rtc_tamper_freq_t freq)
{
    MH_REG_MOD(RTC->tafcr, RTC_TAFCR_TAMPFREQ_MASK, (uint32_t)freq & RTC_TAFCR_TAMPFREQ_MASK);
}

void rtc_tamper_precharge_set(rtc_tamper_precharge_t duration)
{
    MH_REG_MOD(RTC->tafcr, RTC_TAFCR_TAMPPRCH_MASK, (uint32_t)duration & RTC_TAFCR_TAMPPRCH_MASK);
}

void rtc_tamper_pullup_enable(void)
{
    /* TAFCR.TAMPPUDIS is active-low: 0 enables internal pull-up */
    MH_REG_CLR(RTC->tafcr, RTC_TAFCR_TAMPPUDIS_MASK);
}

void rtc_tamper_pullup_disable(void)
{
    MH_REG_SET(RTC->tafcr, RTC_TAFCR_TAMPPUDIS_MASK);
}

void rtc_tamper_timestamp_enable(void)
{
    MH_REG_SET(RTC->tafcr, RTC_TAFCR_TAMPTS_MASK);
}

void rtc_tamper_timestamp_disable(void)
{
    MH_REG_CLR(RTC->tafcr, RTC_TAFCR_TAMPTS_MASK);
}

void rtc_tamper_pin_set(rtc_af_pin_t pin)
{
    MH_REG_MOD(RTC->tafcr, RTC_TAFCR_TAMP1INSEL_MASK,
               (pin == RTC_PIN_PI8) ? RTC_TAFCR_TAMP1INSEL_MASK : 0UL);
}

mh_status_t rtc_synchro_shift_config(bool add_1s, uint16_t sub_fs)
{
    uint32_t cnt = 0UL;
    mh_status_t status;

    rtc_write_protect_disable();
    while (((RTC->isr & RTC_ISR_SHPF_MASK) != 0UL) && (cnt < RTC_INIT_TIMEOUT)) {
        cnt++;
    }
    if ((RTC->isr & RTC_ISR_SHPF_MASK) != 0UL) {
        rtc_write_protect_enable();
        return MH_ERR_TIMEOUT;
    }
    if ((RTC->cr & RTC_CR_REFCKON_MASK) != 0UL) {
        rtc_write_protect_enable();
        return MH_ERR_BUSY;
    }

    RTC->shiftr = (add_1s ? RTC_SHIFTR_ADD1S_MASK : 0UL) |
                  ((uint32_t)sub_fs & RTC_SHIFTR_SUBFS_MASK);
    status = rtc_wait_synchro();
    rtc_write_protect_enable();
    return status;
}

void rtc_it_flag_clear(rtc_it_mask_t it)
{
    uint32_t flags = (it & (RTC_IT_ALRA | RTC_IT_ALRB | RTC_IT_WUT | RTC_IT_TS |
                            RTC_IT_TAMP1 | RTC_IT_TAMP2)) >> 4U;

    RTC->isr = ((~(flags | RTC_ISR_INIT_MASK)) | (RTC->isr & RTC_ISR_INIT_MASK));
}
