/**
 * @file    mh242x_usart.h
 * @brief   USART / UART peripheral driver interface for MH242x series MCUs.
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

#ifndef MH242X_USART_H
#define MH242X_USART_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mh242x.h"

/* Valid USART/UART peripheral instances */
#define USART_INSTANCE_VALID(x)                                                             \
    (((x) == USART1) || ((x) == USART2) || ((x) == USART3) || ((x) == UART4) ||             \
     ((x) == UART5) || ((x) == USART6) || ((x) == UART7) || ((x) == UART8))

/* USART transmit/receive mode bitmasks */
#define USART_MODE_RX          (USART_CR1_RE_MASK)
#define USART_MODE_TX          (USART_CR1_TE_MASK)
#define USART_MODE_TX_RX       (USART_CR1_RE_MASK | USART_CR1_TE_MASK)
typedef uint16_t usart_mode_mask_t;

/* USART DMA request bitmasks */
#define USART_DMA_RX           (USART_CR3_DMAR_MASK)
#define USART_DMA_TX           (USART_CR3_DMAT_MASK)
typedef uint16_t usart_dma_mask_t;

/* USART status flags (SR register) */
#define USART_FLAG_PE          (USART_SR_PE_MASK)
#define USART_FLAG_FE          (USART_SR_FE_MASK)
#define USART_FLAG_NE          (USART_SR_NE_MASK)
#define USART_FLAG_ORE         (USART_SR_ORE_MASK)
#define USART_FLAG_IDLE        (USART_SR_IDLE_MASK)
#define USART_FLAG_RXNE        (USART_SR_RXNE_MASK)
#define USART_FLAG_TC          (USART_SR_TC_MASK)
#define USART_FLAG_TXE         (USART_SR_TXE_MASK)
#define USART_FLAG_LBD         (USART_SR_LBD_MASK)
#define USART_FLAG_CTS         (USART_SR_CTS_MASK)
typedef uint16_t usart_flag_mask_t;

/**
 * @brief USART data word length.
 */
typedef enum {
    USART_WORD_LEN_8B = 0x0000U,       /*!< 8 data bits */
    USART_WORD_LEN_9B = USART_CR1_M_MASK /*!< 9 data bits */
} usart_word_len_t;

/**
 * @brief USART stop bits configuration.
 */
typedef enum {
    USART_STOP_BITS_1   = (0x0U << USART_CR2_STOP_POS), /*!< 1 stop bit */
    USART_STOP_BITS_0_5 = (0x1U << USART_CR2_STOP_POS), /*!< 0.5 stop bit */
    USART_STOP_BITS_2   = (0x2U << USART_CR2_STOP_POS), /*!< 2 stop bits */
    USART_STOP_BITS_1_5 = (0x3U << USART_CR2_STOP_POS)  /*!< 1.5 stop bits */
} usart_stop_bits_t;

/**
 * @brief USART parity control.
 */
typedef enum {
    USART_PARITY_NONE = 0x0000U,                            /*!< No parity */
    USART_PARITY_EVEN = USART_CR1_PCE_MASK,                 /*!< Even parity */
    USART_PARITY_ODD  = USART_CR1_PCE_MASK | USART_CR1_PS_MASK /*!< Odd parity */
} usart_parity_t;

/**
 * @brief USART hardware flow control.
 */
typedef enum {
    USART_FLOW_CTRL_NONE    = 0x0000U,                              /*!< Flow control disabled */
    USART_FLOW_CTRL_RTS     = USART_CR3_RTSE_MASK,                  /*!< RTS enabled */
    USART_FLOW_CTRL_CTS     = USART_CR3_CTSE_MASK,                  /*!< CTS enabled */
    USART_FLOW_CTRL_RTS_CTS = USART_CR3_RTSE_MASK | USART_CR3_CTSE_MASK /*!< RTS and CTS enabled */
} usart_flow_ctrl_t;

/* USART interrupt source bitmasks (combinable with bitwise OR) */
#define USART_IT_PE            MH_BIT(0U) /*!< Parity error interrupt */
#define USART_IT_TXE           MH_BIT(1U) /*!< Transmit data register empty interrupt */
#define USART_IT_TC            MH_BIT(2U) /*!< Transmission complete interrupt */
#define USART_IT_RXNE          MH_BIT(3U) /*!< Read data register not empty interrupt */
#define USART_IT_IDLE          MH_BIT(4U) /*!< Idle line detected interrupt */
#define USART_IT_LBD           MH_BIT(5U) /*!< LIN break detection interrupt */
#define USART_IT_CTS           MH_BIT(6U) /*!< CTS change interrupt */
#define USART_IT_ERR           MH_BIT(7U) /*!< Frame / noise / overrun error interrupt */
typedef uint32_t usart_it_mask_t;

/**
 * @brief USART asynchronous initialization configuration structure.
 */
typedef struct {
    uint32_t          baudrate;  /*!< Communication baud rate in bps */
    usart_word_len_t  word_len;  /*!< Frame word length */
    usart_stop_bits_t stop_bits; /*!< Number of stop bits */
    usart_parity_t    parity;    /*!< Parity mode */
    usart_flow_ctrl_t flow_ctrl; /*!< Hardware flow control */
    usart_mode_mask_t mode;      /*!< Bitmask of USART_MODE_RX / USART_MODE_TX */
} usart_cfg_t;

/* Lifecycle and initialization */
void        usart_deinit(usart_reg_t *usart);
/**
 * @brief  Fill USART configuration structure with default values.
 * @param  cfg  Pointer to the module configuration structure.
 */
void        usart_cfg_default(usart_cfg_t *cfg);
/**
 * @brief  Initialize USART peripheral according to cfg.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 * @param  cfg  Pointer to the module configuration structure.
 * @retval MH_OK on success, or negative mh_status_t error code.
 */
mh_status_t usart_init(usart_reg_t *usart, const usart_cfg_t *cfg);
/**
 * @brief  Enable USART peripheral.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 */
void        usart_enable(usart_reg_t *usart);
/**
 * @brief  Disable USART peripheral.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 */
void        usart_disable(usart_reg_t *usart);
/**
 * @brief  Set USART baudrate.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 * @param  baudrate  Parameter baudrate.
 * @retval MH_OK on success, or negative mh_status_t error code.
 */
mh_status_t usart_baudrate_set(usart_reg_t *usart, uint32_t baudrate);

/* Feature controls */
void usart_oversampling8_enable(usart_reg_t *usart);
/**
 * @brief  Disable USART oversampling8.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 */
void usart_oversampling8_disable(usart_reg_t *usart);
/**
 * @brief  Enable USART onebit.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 */
void usart_onebit_enable(usart_reg_t *usart);
/**
 * @brief  Disable USART onebit.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 */
void usart_onebit_disable(usart_reg_t *usart);
/**
 * @brief  Enable USART halfduplex.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 */
void usart_halfduplex_enable(usart_reg_t *usart);
/**
 * @brief  Disable USART halfduplex.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 */
void usart_halfduplex_disable(usart_reg_t *usart);
/**
 * @brief  Enable USART txrx swap.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 */
void usart_txrx_swap_enable(usart_reg_t *usart);
/**
 * @brief  Disable USART txrx swap.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 */
void usart_txrx_swap_disable(usart_reg_t *usart);

/* Data transfer */
void     usart_data_send(usart_reg_t *usart, uint16_t data);
/**
 * @brief  USART data recv operation.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 * @retval Operation result (uint16_t).
 */
uint16_t usart_data_recv(const usart_reg_t *usart);

/* DMA control */
void usart_dma_enable(usart_reg_t *usart, usart_dma_mask_t dma_req);
/**
 * @brief  Disable USART dma.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 * @param  dma_req  Parameter dma_req.
 */
void usart_dma_disable(usart_reg_t *usart, usart_dma_mask_t dma_req);

/* Status flags and interrupts */
bool usart_flag_get(const usart_reg_t *usart, usart_flag_mask_t flag);
/**
 * @brief  Clear the specified USART status flags.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 * @param  flag  Status flag bitmask (module *_FLAG_* constant).
 */
void usart_flag_clear(usart_reg_t *usart, usart_flag_mask_t flag);
/**
 * @brief  USART flag clear idle operation.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 */
void usart_flag_clear_idle(const usart_reg_t *usart);
/**
 * @brief  Enable USART interrupt sources.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void usart_it_enable(usart_reg_t *usart, usart_it_mask_t it);
/**
 * @brief  Disable USART interrupt sources.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void usart_it_disable(usart_reg_t *usart, usart_it_mask_t it);
/**
 * @brief  Check whether the specified USART interrupt flag is active.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 * @retval true if active/set, false otherwise.
 */
bool usart_it_flag_get(const usart_reg_t *usart, usart_it_mask_t it);
/**
 * @brief  Clear the specified USART interrupt pending flags.
 * @param  usart  USART/UART instance (USART1..USART6, UART4..UART8).
 * @param  it  Interrupt bitmask (supports bitwise OR of module *_IT_* constants).
 */
void usart_it_flag_clear(usart_reg_t *usart, usart_it_mask_t it);

/** @brief USART synchronous clock polarity (CR2.CPOL). */
typedef enum {
    USART_CPOL_LOW  = 0x0000U,
    USART_CPOL_HIGH = MH_BIT(10U)
} usart_cpol_t;

/** @brief USART synchronous clock phase (CR2.CPHA). */
typedef enum {
    USART_CPHA_1EDGE = 0x0000U,
    USART_CPHA_2EDGE = MH_BIT(9U)
} usart_cpha_t;

/** @brief USART multiprocessor wakeup method (CR1.WAKE). */
typedef enum {
    USART_WAKEUP_IDLE_LINE = 0x0000U,
    USART_WAKEUP_ADDR_MARK = MH_BIT(11U)
} usart_wakeup_t;

/** @brief USART LIN break detection length (CR2.LBDL). */
typedef enum {
    USART_LIN_BREAK_10B = 0x0000U,
    USART_LIN_BREAK_11B = MH_BIT(5U)
} usart_lin_break_len_t;

/** @brief USART IrDA power mode (CR3.IRLP). */
typedef enum {
    USART_IRDA_MODE_NORMAL    = 0x0000U,
    USART_IRDA_MODE_LOW_POWER = MH_BIT(2U)
} usart_irda_mode_t;

/** @brief USART synchronous clock configuration structure. */
typedef struct {
    bool         clock_enable;   /*!< Enable CK pin output (CR2.CLKEN) */
    usart_cpol_t cpol;           /*!< Clock polarity */
    usart_cpha_t cpha;           /*!< Clock phase */
    bool         last_bit_clock; /*!< Output clock pulse for last data bit (CR2.LBCL) */
} usart_clock_cfg_t;

/* Synchronous clock, prescaler, multiprocessor, LIN, SmartCard, and IrDA controls */
/** @brief Fill a usart_clock_cfg_t structure with default values. */
void usart_clock_cfg_default(usart_clock_cfg_t *cfg);
/** @brief Configure synchronous clock output parameters (CR2.CLKEN/CPOL/CPHA/LBCL). */
void usart_clock_init(usart_reg_t *usart, const usart_clock_cfg_t *cfg);
/** @brief Set the SmartCard/IrDA prescaler value (GTPR.PSC[7:0]). */
void usart_prescaler_set(usart_reg_t *usart, uint8_t prescaler);
/** @brief Set the 4-bit USART node address for multiprocessor communication (CR2.ADD[3:0]). */
void usart_address_set(usart_reg_t *usart, uint8_t address);
/** @brief Select the multiprocessor wakeup method (CR1.WAKE). */
void usart_wakeup_method_set(usart_reg_t *usart, usart_wakeup_t method);
/** @brief Enter receiver mute mode (sets CR1.RWU). */
void usart_receiver_wakeup_enable(usart_reg_t *usart);
/** @brief Exit receiver mute mode (clears CR1.RWU). */
void usart_receiver_wakeup_disable(usart_reg_t *usart);
/** @brief Select LIN break detection length (CR2.LBDL). */
void usart_lin_break_detect_len_set(usart_reg_t *usart, usart_lin_break_len_t len);
/** @brief Enable LIN mode (CR2.LINEN). */
void usart_lin_enable(usart_reg_t *usart);
/** @brief Disable LIN mode (CR2.LINEN). */
void usart_lin_disable(usart_reg_t *usart);
/** @brief Transmit a break character (sets CR1.SBK). */
void usart_break_send(usart_reg_t *usart);
/** @brief Enable SmartCard mode (CR3.SCEN). */
void usart_smartcard_enable(usart_reg_t *usart);
/** @brief Disable SmartCard mode (CR3.SCEN). */
void usart_smartcard_disable(usart_reg_t *usart);
/** @brief Enable SmartCard NACK transmission on parity error (CR3.NACK). */
void usart_smartcard_nack_enable(usart_reg_t *usart);
/** @brief Disable SmartCard NACK transmission (CR3.NACK). */
void usart_smartcard_nack_disable(usart_reg_t *usart);
/** @brief Set the SmartCard guard time in baud clock cycles (GTPR.GT[15:8]). */
void usart_guard_time_set(usart_reg_t *usart, uint8_t guard_time);
/** @brief Select IrDA normal or low-power mode (CR3.IRLP). */
void usart_irda_mode_set(usart_reg_t *usart, usart_irda_mode_t mode);
/** @brief Enable IrDA mode (CR3.IREN). */
void usart_irda_enable(usart_reg_t *usart);
/** @brief Disable IrDA mode (CR3.IREN). */
void usart_irda_disable(usart_reg_t *usart);

#ifdef __cplusplus
}
#endif

#endif /* MH242X_USART_H */
