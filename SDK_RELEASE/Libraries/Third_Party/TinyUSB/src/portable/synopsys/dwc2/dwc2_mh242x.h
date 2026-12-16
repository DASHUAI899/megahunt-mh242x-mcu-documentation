/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2021, Ha Thach (tinyusb.org)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 * This file is part of the TinyUSB stack.
 */

#ifndef DWC2_MH242X_H_
#define DWC2_MH242X_H_

#include "mh242x.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DWC2_EP_MAX 6
#define MH242X_DWC2_CORE_ID 0x4f5a0000u

#define MH_GCCFG_PWRDWN     TU_BIT(16)
#define MH_GCCFG_VBUSASEN   TU_BIT(18)
#define MH_GCCFG_VBUSBSEN   TU_BIT(19)
#define MH_GCCFG_NOVBUSSENS TU_BIT(21)
#define MH_GCCFG_VBDEN      TU_BIT(21)
#define MH_GCCFG_VBVALOVAL  TU_BIT(23)
#define MH_GCCFG_VBVALEXTOEN TU_BIT(24)
#define MH_GCCFG_PULLDOWNEN TU_BIT(25)

// Root port 0 uses the internal FS PHY. Root port 1 uses the HS ULPI PHY.
static const dwc2_controller_t _dwc2_controller[] = {
  { .reg_base = 0x50000000u, .irqnum = OTG_FS_IRQn, .ep_count = 4, .otg_dfifo_depth = 320 },
  { .reg_base = 0x40040000u, .irqnum = OTG_HS_IRQn, .ep_count = 6, .otg_dfifo_depth = 1024 },
};

// The board enables the controller and PHY clocks before tusb_init().
TU_ATTR_ALWAYS_INLINE static inline void dwc2_clock_init(uint8_t rhport, tusb_role_t role) {
  (void) rhport;
  (void) role;
}

TU_ATTR_ALWAYS_INLINE static inline void dwc2_int_set(uint8_t rhport, tusb_role_t role, bool enabled) {
  (void) role;
  const IRQn_Type irqn = (IRQn_Type) _dwc2_controller[rhport].irqnum;
  if (enabled) {
    NVIC_EnableIRQ(irqn);
  } else {
    NVIC_DisableIRQ(irqn);
  }
}

#define dwc2_dcd_int_enable(_rhport)  dwc2_int_set(_rhport, TUSB_ROLE_DEVICE, true)
#define dwc2_dcd_int_disable(_rhport) dwc2_int_set(_rhport, TUSB_ROLE_DEVICE, false)


TU_ATTR_ALWAYS_INLINE static inline void dwc2_remote_wakeup_delay(void) {
  // try to delay for 1 ms
  uint32_t count = SystemCoreClock / 1000;
  while (count--) {
    __NOP();
  }
}

static inline void dwc2_phy_init(dwc2_regs_t* dwc2, uint8_t hs_phy_type) {
  if (hs_phy_type == GHWCFG2_HSPHY_NOT_SUPPORTED) {
    dwc2->mh_gccfg |= MH_GCCFG_PWRDWN;
  } else {
    dwc2->mh_gccfg &= ~MH_GCCFG_PWRDWN;
  }
}

static inline void dwc2_phy_deinit(dwc2_regs_t* dwc2, uint8_t hs_phy_type) {
  if (hs_phy_type == GHWCFG2_HSPHY_NOT_SUPPORTED) {
    dwc2->mh_gccfg &= ~MH_GCCFG_PWRDWN;
  }
}

// MCU specific PHY update, it is called AFTER init() and core reset
static inline void dwc2_phy_update(dwc2_regs_t* dwc2, uint8_t hs_phy_type) {
  // used to set turnaround time for fullspeed, nothing to do in highspeed mode
  if (hs_phy_type == GHWCFG2_HSPHY_NOT_SUPPORTED) {
    // The full-speed turnaround setting depends on the AHB clock
    uint32_t turnaround;

    if (SystemCoreClock >= 32000000u) {
      turnaround = 0x6u;
    } else if (SystemCoreClock >= 27500000u) {
      turnaround = 0x7u;
    } else if (SystemCoreClock >= 24000000u) {
      turnaround = 0x8u;
    } else if (SystemCoreClock >= 21800000u) {
      turnaround = 0x9u;
    }
    else if (SystemCoreClock >= 20000000u) {
      turnaround = 0xAu;
    }
    else if (SystemCoreClock >= 18500000u) {
      turnaround = 0xBu;
    }
    else if (SystemCoreClock >= 17200000u) {
      turnaround = 0xCu;
    }
    else if (SystemCoreClock >= 16000000u) {
      turnaround = 0xDu;
    }
    else if (SystemCoreClock >= 15000000u) {
      turnaround = 0xEu;
    }
    else {
      turnaround = 0xFu;
    }

    dwc2->gusbcfg = (dwc2->gusbcfg & ~GUSBCFG_TRDT_Msk) | (turnaround << GUSBCFG_TRDT_Pos);
  }
}

//------------- GCCFG configuration -------------//
static inline void dwc2_mh242x_gccfg_cfg(dwc2_regs_t* dwc2, bool vbus_sensing, bool is_host) {
  if (is_host) {
    vbus_sensing = false;
  }

  uint32_t gccfg = dwc2->mh_gccfg;
  if (dwc2->guid < 0x2000) {
    // use VBUSASEN/VBUSBSEN/NOVBUSSENS bits
    if (is_host) {
      gccfg &= ~(MH_GCCFG_NOVBUSSENS | MH_GCCFG_VBUSBSEN | MH_GCCFG_VBUSASEN);
    } else {
      if (vbus_sensing) {
        gccfg &= ~MH_GCCFG_NOVBUSSENS;
        gccfg |= MH_GCCFG_VBUSBSEN;
      } else {
        gccfg |= MH_GCCFG_NOVBUSSENS;
        gccfg &= ~(MH_GCCFG_VBUSBSEN | MH_GCCFG_VBUSASEN);
      }
    }
  } else if (dwc2->guid < 0x5000) {
    // the later version uses VBDEN with battery charging detection
    if (vbus_sensing) {
      gccfg |= MH_GCCFG_VBDEN;
    } else {
      gccfg &= ~MH_GCCFG_VBDEN;
    }
  } else {
    // Software VBUS override for newer core configurations.
    if (is_host) {
      gccfg |= MH_GCCFG_PULLDOWNEN;
      gccfg &= ~(MH_GCCFG_VBDEN | MH_GCCFG_VBVALEXTOEN | MH_GCCFG_VBVALOVAL);
    } else {
      gccfg &= ~MH_GCCFG_PULLDOWNEN;
      if (vbus_sensing) {
        gccfg |= MH_GCCFG_VBDEN;
        gccfg &= ~(MH_GCCFG_VBVALEXTOEN | MH_GCCFG_VBVALOVAL);
      } else {
        gccfg &= ~MH_GCCFG_VBDEN;
        gccfg |= MH_GCCFG_VBVALEXTOEN | MH_GCCFG_VBVALOVAL;
      }
    }
  }

  dwc2->mh_gccfg = gccfg;
}

#ifdef __cplusplus
}
#endif

#endif
