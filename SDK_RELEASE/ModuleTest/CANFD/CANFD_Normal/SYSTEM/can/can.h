/**
 * @file    can.h
 * @brief   CAN / CAN FD board helper interface.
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

#ifndef CAN_HELPER_H
#define CAN_HELPER_H

#include "mh242x.h"

#define CAN_RX0_INT_ENABLE 1

void    bsp_can_init(uint8_t sjw, uint8_t bs1, uint8_t bs2, uint16_t prescaler, uint8_t mode);
void    bsp_canfd_init(can_reg_t *can, bool fd_enable);
uint8_t bsp_can_send(can_reg_t *can, uint32_t std_id, uint32_t ext_id, uint8_t ide, uint8_t rtr,
                     uint8_t len, const uint8_t *data, uint8_t fd_flag, uint8_t fd_brs, uint8_t fd_esi);

#endif /* CAN_HELPER_H */
