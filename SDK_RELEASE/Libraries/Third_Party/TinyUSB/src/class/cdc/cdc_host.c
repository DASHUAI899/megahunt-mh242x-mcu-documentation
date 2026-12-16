/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2019 Ha Thach (tinyusb.org)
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
 *
 * Contribution
 * - Heiko Kuester: add support of CH34x & PL2303, improve support of FTDI & CP210x
 */

#include "tusb_option.h"

#include <stdint.h>

#if (CFG_TUH_ENABLED && CFG_TUH_CDC)

#include "host/usbh.h"
#include "host/usbh_pvt.h"

#include "cdc_host.h"

// Level where CFG_TUSB_DEBUG must be at least for this driver is logged
  #ifndef CFG_TUH_CDC_LOG_LEVEL
    #define CFG_TUH_CDC_LOG_LEVEL 2
  #endif

  #define TU_LOG_DRV(...) TU_LOG(CFG_TUH_CDC_LOG_LEVEL, __VA_ARGS__)
  #define TU_LOG_CDC(_cdc, _format, ...)                                                \
    TU_LOG_DRV("[:%u:%u] CDCh %s " _format "\r\n", _cdc->daddr, _cdc->bInterfaceNumber, \
               serial_drivers[_cdc->serial_drid].name, ##__VA_ARGS__)

//--------------------------------------------------------------------+
// Host CDC Interface
//--------------------------------------------------------------------+

typedef struct {
  uint8_t daddr;
  uint8_t bInterfaceNumber;
  uint8_t bInterfaceSubClass;
  uint8_t bInterfaceProtocol;

  uint8_t ep_notif;
  uint8_t serial_drid; // Serial Driver ID
  bool mounted;        // Enumeration is complete

  struct {
    TU_ATTR_ALIGNED(4) cdc_line_coding_t coding; // Baudrate, stop bits, parity, data width
    cdc_line_control_state_t control_state;      // DTR, RTS
  } line, requested_line;

  tuh_xfer_cb_t user_complete_cb; // required since we handle request internally first

  union {
    struct {
      cdc_acm_capability_t capability;
    } acm;


  };

  struct {
    tu_edpt_stream_t tx;
    tu_edpt_stream_t rx;

    uint8_t tx_ff_buf[CFG_TUH_CDC_TX_BUFSIZE];
    uint8_t rx_ff_buf[CFG_TUH_CDC_RX_BUFSIZE];
  } stream;
} cdch_interface_t;

typedef struct {
  TUH_EPBUF_DEF(tx, CFG_TUH_CDC_TX_EPSIZE);
  TUH_EPBUF_DEF(rx, CFG_TUH_CDC_RX_EPSIZE);
  TUH_EPBUF_DEF(ctrl, 8);
} cdch_epbuf_t;

static cdch_interface_t cdch_data[CFG_TUH_CDC];
CFG_TUH_MEM_SECTION static cdch_epbuf_t cdch_epbuf[CFG_TUH_CDC];

//--------------------------------------------------------------------+
// Serial Driver
//--------------------------------------------------------------------+

// General driver
static void cdch_process_line_state_on_enum(tuh_xfer_t *xfer); // invoked after set config is processed
static void cdch_internal_control_complete(tuh_xfer_t *xfer);
static void cdch_set_line_coding_stage1_baudrate_complete(tuh_xfer_t *xfer);
static void cdch_set_line_coding_stage2_data_format_complete(tuh_xfer_t *xfer);

//------------- ACM prototypes -------------//
static uint16_t acm_open(uint8_t daddr, const tusb_desc_interface_t *itf_desc, uint16_t max_len);
static bool     acm_process_set_config(cdch_interface_t *p_cdc, tuh_xfer_t *xfer);
static void     acm_internal_control_complete(cdch_interface_t *p_cdc, tuh_xfer_t *xfer);
static bool     acm_set_line_coding(cdch_interface_t *p_cdc, tuh_xfer_cb_t complete_cb, uintptr_t user_data);
static bool     acm_set_control_line_state(cdch_interface_t *p_cdc, tuh_xfer_cb_t complete_cb, uintptr_t user_data);

//------------- Common -------------//
enum {
  SERIAL_DRIVER_ACM = 0,

  SERIAL_DRIVER_COUNT
};

typedef bool (*serial_driver_func_t)(cdch_interface_t * p_cdc, tuh_xfer_cb_t complete_cb, uintptr_t user_data);

typedef struct {
  const uint16_t (*vid_pid_list)[2];
  const uint16_t vid_pid_count;
  uint16_t (*const open)(uint8_t daddr, const tusb_desc_interface_t *itf_desc, uint16_t max_len);
  bool (*const process_set_config)(cdch_interface_t *p_cdc, tuh_xfer_t *xfer);
  // internal request complete handler to update line state
  void (*const request_complete)(cdch_interface_t *p_cdc, tuh_xfer_t *xfer);

  serial_driver_func_t set_control_line_state, set_baudrate, set_data_format, set_line_coding;

  #if CFG_TUSB_DEBUG && CFG_TUSB_DEBUG >= CFG_TUH_CDC_LOG_LEVEL
  const char * name;
  #endif
} cdch_serial_driver_t;

#if CFG_TUSB_DEBUG >= CFG_TUH_CDC_LOG_LEVEL
  #define DRIVER_NAME_DECLARE(_str)  .name = _str
#else
  #define DRIVER_NAME_DECLARE(_str)
#endif

// clang-format off
// Note driver list must be in the same order as SERIAL_DRIVER enum
static const cdch_serial_driver_t serial_drivers[] = {
  {
    .vid_pid_list           = NULL,
    .vid_pid_count          = 0,
    .open                   = acm_open,
    .process_set_config     = acm_process_set_config,
    .request_complete       = acm_internal_control_complete,
    .set_control_line_state = acm_set_control_line_state,
    .set_baudrate           = acm_set_line_coding,
    .set_data_format        = acm_set_line_coding,
    .set_line_coding        = acm_set_line_coding,
    DRIVER_NAME_DECLARE("ACM")
  },
};
// clang-format on

TU_VERIFY_STATIC(TU_ARRAY_SIZE(serial_drivers) == SERIAL_DRIVER_COUNT, "Serial driver count mismatch");

//--------------------------------------------------------------------+
// INTERNAL OBJECT & FUNCTION DECLARATION
//--------------------------------------------------------------------+
static bool open_ep_stream_pair(cdch_interface_t *p_cdc, const tusb_desc_endpoint_t *desc_ep);

TU_ATTR_ALWAYS_INLINE static inline cdch_interface_t * get_itf(uint8_t idx) {
  TU_ASSERT(idx < CFG_TUH_CDC, NULL);
  cdch_interface_t * p_cdc = &cdch_data[idx];
  return (p_cdc->daddr != 0) ? p_cdc : NULL;
}

TU_ATTR_ALWAYS_INLINE static inline uint8_t get_idx_by_ptr(cdch_interface_t* p_cdc) {
  return (uint8_t) (p_cdc - cdch_data);
}

static inline uint8_t get_idx_by_ep_addr(uint8_t daddr, uint8_t ep_addr) {
  for(uint8_t i=0; i<CFG_TUH_CDC; i++) {
    cdch_interface_t * p_cdc = &cdch_data[i];
    if ((p_cdc->daddr == daddr) &&
         (ep_addr == p_cdc->ep_notif || ep_addr == p_cdc->stream.rx.ep_addr || ep_addr == p_cdc->stream.tx.ep_addr)) {
      return i;
    }
  }

  return TUSB_INDEX_INVALID_8;
}

// determine the interface from the completed transfer
static cdch_interface_t* get_itf_by_xfer(const tuh_xfer_t * xfer) {
  TU_VERIFY(xfer->daddr != 0, NULL);
  for(uint8_t i=0; i<CFG_TUH_CDC; i++) {
    cdch_interface_t * p_cdc = &cdch_data[i];
    if (p_cdc->daddr == xfer->daddr) {
      switch (p_cdc->serial_drid) {
        case SERIAL_DRIVER_ACM: {
          // Driver use wIndex for bInterfaceNumber
          const uint8_t itf_num = (uint8_t) tu_le16toh(xfer->setup->wIndex);
          if (p_cdc->bInterfaceNumber == itf_num) {
            return p_cdc;
          }
          break;
        }




        default:
          break; // unknown driver
      }
    }
  }

  return NULL;
}

static cdch_interface_t * make_new_itf(uint8_t daddr, tusb_desc_interface_t const * itf_desc) {
  for(uint8_t i=0; i<CFG_TUH_CDC; i++) {
    if (cdch_data[i].daddr == 0) {
      cdch_interface_t * p_cdc = &cdch_data[i];
      p_cdc->daddr              = daddr;
      p_cdc->bInterfaceNumber   = itf_desc->bInterfaceNumber;
      p_cdc->bInterfaceSubClass = itf_desc->bInterfaceSubClass;
      p_cdc->bInterfaceProtocol = itf_desc->bInterfaceProtocol;
      p_cdc->line.coding        = (cdc_line_coding_t) { 0, 0, 0, 0 };
      p_cdc->line.control_state.value = 0;
      return p_cdc;
    }
  }

  return NULL;
}

//--------------------------------------------------------------------+
// Weak stubs: invoked if no strong implementation is available
//--------------------------------------------------------------------+
TU_ATTR_WEAK void tuh_cdc_mount_cb(uint8_t idx) {
  (void) idx;
}

TU_ATTR_WEAK void tuh_cdc_umount_cb(uint8_t idx) {
  (void) idx;
}

TU_ATTR_WEAK void tuh_cdc_rx_cb(uint8_t idx) {
  (void) idx;
}

TU_ATTR_WEAK void tuh_cdc_tx_complete_cb(uint8_t idx) {
  (void) idx;
}

//--------------------------------------------------------------------+
// APPLICATION API
//--------------------------------------------------------------------+

uint8_t tuh_cdc_itf_get_index(uint8_t daddr, uint8_t itf_num) {
  for (uint8_t i = 0; i < CFG_TUH_CDC; i++) {
    const cdch_interface_t * p_cdc = &cdch_data[i];
    if (p_cdc->daddr == daddr && p_cdc->bInterfaceNumber == itf_num) { return i; }
  }
  return TUSB_INDEX_INVALID_8;
}

bool tuh_cdc_itf_get_info(uint8_t idx, tuh_itf_info_t * info) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc && info);

  info->daddr = p_cdc->daddr;

  // re-construct interface descriptor
  tusb_desc_interface_t * desc = &info->desc;
  desc->bLength            = sizeof(tusb_desc_interface_t);
  desc->bDescriptorType    = TUSB_DESC_INTERFACE;

  desc->bInterfaceNumber   = p_cdc->bInterfaceNumber;
  desc->bAlternateSetting  = 0;
  desc->bNumEndpoints      = 2u + (p_cdc->ep_notif ? 1u : 0u);
  desc->bInterfaceClass    = TUSB_CLASS_CDC;
  desc->bInterfaceSubClass = p_cdc->bInterfaceSubClass;
  desc->bInterfaceProtocol = p_cdc->bInterfaceProtocol;
  desc->iInterface         = 0; // not used yet

  return true;
}

bool tuh_cdc_mounted(uint8_t idx) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc);
  return p_cdc->mounted;
}

bool tuh_cdc_get_control_line_state_local(uint8_t idx, uint16_t* line_state) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc);
  *line_state = p_cdc->line.control_state.value;
  return true;
}

bool tuh_cdc_get_line_coding_local(uint8_t idx, cdc_line_coding_t * line_coding) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc);
  *line_coding = p_cdc->line.coding;
  return true;
}

//--------------------------------------------------------------------+
// Write
//--------------------------------------------------------------------+

uint32_t tuh_cdc_write(uint8_t idx, void const * buffer, uint32_t bufsize) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc);
  return tu_edpt_stream_write(&p_cdc->stream.tx, buffer, bufsize);
}

uint32_t tuh_cdc_write_flush(uint8_t idx) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc);
  return tu_edpt_stream_write_xfer(&p_cdc->stream.tx);
}

bool tuh_cdc_write_clear(uint8_t idx) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc);
  tu_edpt_stream_clear(&p_cdc->stream.tx);
  return true;
}

uint32_t tuh_cdc_write_available(uint8_t idx) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc);
  return tu_edpt_stream_write_available(&p_cdc->stream.tx);
}

//--------------------------------------------------------------------+
// Read
//--------------------------------------------------------------------+

uint32_t tuh_cdc_read (uint8_t idx, void * buffer, uint32_t bufsize) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc);
  return tu_edpt_stream_read(&p_cdc->stream.rx, buffer, bufsize);
}

uint32_t tuh_cdc_read_available(uint8_t idx) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc);
  return tu_edpt_stream_read_available(&p_cdc->stream.rx);
}

bool tuh_cdc_peek(uint8_t idx, uint8_t * ch) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc);
  return tu_edpt_stream_peek(&p_cdc->stream.rx, ch);
}

bool tuh_cdc_read_clear (uint8_t idx) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc);

  tu_edpt_stream_clear(&p_cdc->stream.rx);
  (void)tu_edpt_stream_read_xfer(&p_cdc->stream.rx);
  return true;
}

//--------------------------------------------------------------------+
// Control Endpoint API
//--------------------------------------------------------------------+

bool tuh_cdc_set_control_line_state(uint8_t idx, uint16_t line_state, tuh_xfer_cb_t complete_cb, uintptr_t user_data) {
  cdch_interface_t * p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc && p_cdc->serial_drid < SERIAL_DRIVER_COUNT);
  TU_LOG_CDC(p_cdc, "set control line state dtr = %u rts = %u", p_cdc->requested_line.control_state.dtr, p_cdc->requested_line.control_state.rts);
  const cdch_serial_driver_t * driver = &serial_drivers[p_cdc->serial_drid];

  p_cdc->requested_line.control_state.value = (uint8_t) line_state;
  p_cdc->user_complete_cb = complete_cb;
  TU_VERIFY(driver->set_control_line_state(p_cdc, complete_cb ? cdch_internal_control_complete : NULL, user_data));

  if (!complete_cb) {
    // blocking, update line state if request was successful
    p_cdc->line.control_state.value = (uint8_t) line_state;
  }

  return true;
}

bool tuh_cdc_set_baudrate(uint8_t idx, uint32_t baudrate, tuh_xfer_cb_t complete_cb, uintptr_t user_data) {
  cdch_interface_t *p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc && p_cdc->serial_drid < SERIAL_DRIVER_COUNT);
  TU_LOG_CDC(p_cdc, "set baudrate %lu", baudrate);
  const cdch_serial_driver_t *driver = &serial_drivers[p_cdc->serial_drid];

  p_cdc->requested_line = p_cdc->line; // keep current line coding
  p_cdc->requested_line.coding.bit_rate = baudrate;
  p_cdc->user_complete_cb = complete_cb;
  TU_VERIFY(driver->set_baudrate(p_cdc, complete_cb ? cdch_internal_control_complete : NULL, user_data));

  if (!complete_cb) {
    p_cdc->line.coding.bit_rate = baudrate;
  }

  return true;
}

bool tuh_cdc_set_data_format(uint8_t idx, uint8_t stop_bits, uint8_t parity, uint8_t data_bits,
                             tuh_xfer_cb_t complete_cb, uintptr_t user_data) {
  cdch_interface_t *p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc && p_cdc->serial_drid < SERIAL_DRIVER_COUNT);
  TU_LOG_CDC(p_cdc, "set data format %u%c%s",
               data_bits, CDC_LINE_CODING_PARITY_CHAR(parity),
               CDC_LINE_CODING_STOP_BITS_TEXT(stop_bits));
  const cdch_serial_driver_t *driver = &serial_drivers[p_cdc->serial_drid];

  p_cdc->requested_line = p_cdc->line; // keep current line coding
  p_cdc->requested_line.coding.stop_bits = stop_bits;
  p_cdc->requested_line.coding.parity    = parity;
  p_cdc->requested_line.coding.data_bits = data_bits;

  p_cdc->user_complete_cb = complete_cb;
  TU_VERIFY(driver->set_data_format(p_cdc, complete_cb ? cdch_internal_control_complete : NULL, user_data));

  if (!complete_cb) {
    // blocking
    p_cdc->line.coding.stop_bits = stop_bits;
    p_cdc->line.coding.parity    = parity;
    p_cdc->line.coding.data_bits = data_bits;
  }

  return true;
}

bool tuh_cdc_set_line_coding(uint8_t idx, cdc_line_coding_t const *line_coding,
                             tuh_xfer_cb_t complete_cb, uintptr_t user_data) {
  cdch_interface_t *p_cdc = get_itf(idx);
  TU_VERIFY(p_cdc && p_cdc->serial_drid < SERIAL_DRIVER_COUNT);
  TU_LOG_CDC(p_cdc, "set line coding %lu %u%c%s",
               line_coding->bit_rate, line_coding->data_bits,
               CDC_LINE_CODING_PARITY_CHAR(line_coding->parity),
               CDC_LINE_CODING_STOP_BITS_TEXT(line_coding->stop_bits));
  cdch_serial_driver_t const *driver = &serial_drivers[p_cdc->serial_drid];
  p_cdc->requested_line.coding = *line_coding;
  p_cdc->user_complete_cb = complete_cb;

  if (driver->set_line_coding != NULL) {
    // driver support set_line_coding request
    TU_VERIFY(driver->set_line_coding(p_cdc, complete_cb ? cdch_internal_control_complete : NULL, user_data));

    if (!complete_cb) {
      p_cdc->line.coding = *line_coding;
    }
  } else {
    // driver does not support set_line_coding and need 2 stage to set baudrate and data format separately
    if (complete_cb != NULL) {
      // non-blocking
      TU_VERIFY(driver->set_baudrate(p_cdc, cdch_set_line_coding_stage1_baudrate_complete, user_data));
    } else {
      // blocking
      xfer_result_t result = XFER_RESULT_INVALID;

      TU_VERIFY(driver->set_baudrate(p_cdc, NULL, (uintptr_t) &result));
      if (user_data != 0) {
        *((xfer_result_t *) user_data) = result;
      }
      TU_VERIFY(result == XFER_RESULT_SUCCESS);
      p_cdc->line.coding.bit_rate = p_cdc->requested_line.coding.bit_rate; // update baudrate

      result = XFER_RESULT_INVALID;
      TU_VERIFY(driver->set_data_format(p_cdc, NULL, (uintptr_t) &result));
      if (user_data != 0) {
        *((xfer_result_t *) user_data) = result;
      }
      TU_VERIFY(result == XFER_RESULT_SUCCESS);
      p_cdc->line.coding = p_cdc->requested_line.coding; // update data format
    }
  }

  return true;
}

//--------------------------------------------------------------------+
// CLASS-USBH API
//--------------------------------------------------------------------+

bool cdch_init(void) {
  TU_LOG_DRV("sizeof(cdch_interface_t) = %u\r\n", sizeof(cdch_interface_t));
  tu_memclr(cdch_data, sizeof(cdch_data));
  for (size_t i = 0; i < CFG_TUH_CDC; i++) {
    cdch_interface_t *p_cdc = &cdch_data[i];
    cdch_epbuf_t *epbuf = &cdch_epbuf[i];
    TU_ASSERT(tu_edpt_stream_init(&p_cdc->stream.tx, true, true, false, p_cdc->stream.tx_ff_buf,
                                  CFG_TUH_CDC_TX_BUFSIZE, epbuf->tx));
    TU_ASSERT(tu_edpt_stream_init(&p_cdc->stream.rx, true, false, false, p_cdc->stream.rx_ff_buf,
                                  CFG_TUH_CDC_RX_BUFSIZE, epbuf->rx));
  }

  return true;
}

bool cdch_deinit(void) {
  for (size_t i = 0; i < CFG_TUH_CDC; i++) {
    cdch_interface_t *p_cdc = &cdch_data[i];
    (void)tu_edpt_stream_deinit(&p_cdc->stream.tx);
    (void)tu_edpt_stream_deinit(&p_cdc->stream.rx);
  }
  return true;
}

void cdch_close(uint8_t daddr) {
  for (uint8_t idx = 0; idx < CFG_TUH_CDC; idx++) {
    cdch_interface_t *p_cdc = &cdch_data[idx];
    if (p_cdc->daddr == daddr) {
      TU_LOG_CDC(p_cdc, "close");
      tuh_cdc_umount_cb(idx); // invoke callback

      p_cdc->daddr            = 0;
      p_cdc->bInterfaceNumber = 0;
      p_cdc->mounted = false;
      tu_edpt_stream_close(&p_cdc->stream.tx);
      tu_edpt_stream_close(&p_cdc->stream.rx);
    }
  }
}

bool cdch_xfer_cb(uint8_t daddr, uint8_t ep_addr, xfer_result_t event, uint32_t xferred_bytes) {
  // TODO handle stall response, retry failed transfer ...
  TU_VERIFY(event == XFER_RESULT_SUCCESS);

  uint8_t const idx = get_idx_by_ep_addr(daddr, ep_addr);
  cdch_interface_t *p_cdc = get_itf(idx);
  TU_ASSERT(p_cdc);

  if (ep_addr == p_cdc->stream.tx.ep_addr) {
    tuh_cdc_tx_complete_cb(idx); // invoke transmit complete callback

    if (0 == tu_edpt_stream_write_xfer(&p_cdc->stream.tx)) {
      // If there is no data left, a ZLP should be sent if:
      // - xferred_bytes is multiple of EP Packet size and not zero
      (void)tu_edpt_stream_write_zlp_if_needed(&p_cdc->stream.tx, xferred_bytes);
    }
  } else if (ep_addr == p_cdc->stream.rx.ep_addr) {
    {
      tu_edpt_stream_read_xfer_complete(&p_cdc->stream.rx, xferred_bytes);
      tuh_cdc_rx_cb(idx); // invoke receive callback
    }

    // prepare for next transfer if needed
    tu_edpt_stream_read_xfer(&p_cdc->stream.rx);
  } else if (ep_addr == p_cdc->ep_notif) {
    // TODO handle notification endpoint
  } else {
    return false;
  }

  return true;
}

//--------------------------------------------------------------------+
// Enumeration
//--------------------------------------------------------------------+
static bool open_ep_stream_pair(cdch_interface_t *p_cdc, tusb_desc_endpoint_t const *desc_ep) {
  for (size_t i = 0; i < 2; i++) {
    TU_ASSERT(TUSB_DESC_ENDPOINT == desc_ep->bDescriptorType && TUSB_XFER_BULK == desc_ep->bmAttributes.xfer, 0);
    TU_ASSERT(tuh_edpt_open(p_cdc->daddr, desc_ep));
    const uint8_t     ep_dir = tu_edpt_dir(desc_ep->bEndpointAddress);
    tu_edpt_stream_t *stream = (ep_dir == TUSB_DIR_IN) ? &p_cdc->stream.rx : &p_cdc->stream.tx;
    tu_edpt_stream_open(stream, p_cdc->daddr, desc_ep, tu_edpt_packet_size(desc_ep));
    tu_edpt_stream_clear(stream);

    desc_ep = (const tusb_desc_endpoint_t *)tu_desc_next(desc_ep);
  }

  return true;
}

uint16_t cdch_open(uint8_t rhport, uint8_t daddr, const tusb_desc_interface_t *itf_desc, uint16_t max_len) {
  (void)rhport;
  // For CDC: only support ACM subclass
  // Note: Protocol 0xFF can be RNDIS device
  if (TUSB_CLASS_CDC == itf_desc->bInterfaceClass &&
      CDC_COMM_SUBCLASS_ABSTRACT_CONTROL_MODEL == itf_desc->bInterfaceSubClass) {
    return acm_open(daddr, itf_desc, max_len);
  }

  return 0;
}

static void set_config_complete(cdch_interface_t *p_cdc, bool success) {
  if (success) {
    const uint8_t idx = get_idx_by_ptr(p_cdc);
    p_cdc->mounted    = true;
    tuh_cdc_mount_cb(idx);
    // Prepare for incoming data
    tu_edpt_stream_read_xfer(&p_cdc->stream.rx);
  } else {
    // clear the interface entry
    p_cdc->daddr            = 0;
    p_cdc->bInterfaceNumber = 0;
  }

  // notify usbh that driver enumeration is complete
  const uint8_t itf_offset = (p_cdc->serial_drid == SERIAL_DRIVER_ACM) ? 1 : 0;
  usbh_driver_set_config_complete(p_cdc->daddr, p_cdc->bInterfaceNumber + itf_offset);
}

bool cdch_set_config(uint8_t daddr, uint8_t itf_num) {
  const uint8_t     idx   = tuh_cdc_itf_get_index(daddr, itf_num);
  cdch_interface_t *p_cdc = get_itf(idx);
  TU_ASSERT(p_cdc && p_cdc->serial_drid < SERIAL_DRIVER_COUNT);
  TU_LOG_CDC(p_cdc, "set config");

  // fake transfer to kick-off process_set_config()
  tusb_control_request_t request;
  request.wIndex = tu_htole16((uint16_t)itf_num);

  tuh_xfer_t xfer;
  xfer.daddr       = daddr;
  xfer.ep_addr     = 0;
  xfer.result      = XFER_RESULT_SUCCESS;
  xfer.setup       = &request;
  xfer.complete_cb = NULL;
  xfer.buffer      = NULL;
  xfer.user_data   = 0; // initial state 0

  const cdch_serial_driver_t *driver = &serial_drivers[p_cdc->serial_drid];
  if (!driver->process_set_config(p_cdc, &xfer)) {
    set_config_complete(p_cdc, false);
  }

  return true;
}

// return false if there is no active transfer
static bool set_line_state_on_enum(cdch_interface_t *p_cdc, tuh_xfer_t *xfer) {
  enum {
    ENUM_SET_LINE_CODING = 0,
    ENUM_SET_LINE_CONTROL,
    ENUM_SET_LINE_COMPLETE,
  };
  #ifdef CFG_TUH_CDC_LINE_CODING_ON_ENUM
  const uint8_t idx = get_idx_by_ptr(p_cdc);
  #endif
  const uintptr_t state = xfer->user_data;

  switch (state) {
    case ENUM_SET_LINE_CODING: {
      #ifdef CFG_TUH_CDC_LINE_CODING_ON_ENUM
      {
        const cdc_line_coding_t line_coding = (cdc_line_coding_t) CFG_TUH_CDC_LINE_CODING_ON_ENUM;
        TU_ASSERT(tuh_cdc_set_line_coding(idx, &line_coding,
                                          cdch_process_line_state_on_enum, ENUM_SET_LINE_CONTROL));
        break;
      }
      #endif
      TU_ATTR_FALLTHROUGH;
    }

    case ENUM_SET_LINE_CONTROL:
      #ifdef CFG_TUH_CDC_LINE_CONTROL_ON_ENUM
      TU_ASSERT(tuh_cdc_set_control_line_state(idx, CFG_TUH_CDC_LINE_CONTROL_ON_ENUM,
                                               cdch_process_line_state_on_enum, ENUM_SET_LINE_COMPLETE));
      break;
      #else
      TU_ATTR_FALLTHROUGH;
      #endif

    case ENUM_SET_LINE_COMPLETE:
      set_config_complete(p_cdc, true);
      break;

    default:
      return false;
  }

  return true;
}

static void cdch_process_line_state_on_enum(tuh_xfer_t *xfer) {
  cdch_interface_t *p_cdc = get_itf_by_xfer(xfer);
  TU_ASSERT(p_cdc && p_cdc->serial_drid < SERIAL_DRIVER_COUNT,);
  if (xfer->result != XFER_RESULT_SUCCESS || !set_line_state_on_enum(p_cdc, xfer)) {
    set_config_complete(p_cdc, false);
  }
}


static void cdch_internal_control_complete(tuh_xfer_t *xfer) {
  cdch_interface_t *p_cdc = get_itf_by_xfer(xfer);
  TU_ASSERT(p_cdc && p_cdc->serial_drid < SERIAL_DRIVER_COUNT,);
  TU_LOG_DRV("  request result = %u\r\n", xfer->result);
  const cdch_serial_driver_t *driver = &serial_drivers[p_cdc->serial_drid];
  driver->request_complete(p_cdc, xfer);

  // Invoke application callback
  xfer->complete_cb = p_cdc->user_complete_cb;
  if (xfer->complete_cb != NULL) {
    xfer->complete_cb(xfer);
  }
}

static void cdch_set_line_coding_stage1_baudrate_complete(tuh_xfer_t *xfer) {
  cdch_interface_t *p_cdc = get_itf_by_xfer(xfer);
  TU_ASSERT(p_cdc && p_cdc->serial_drid < SERIAL_DRIVER_COUNT,);
  TU_LOG_DRV("  stage1 set baudrate result = %u\r\n", xfer->result);
  const cdch_serial_driver_t *driver = &serial_drivers[p_cdc->serial_drid];

  if (xfer->result == XFER_RESULT_SUCCESS) {
    p_cdc->line.coding.bit_rate = p_cdc->requested_line.coding.bit_rate; // update baudrate
    TU_ASSERT(driver->set_data_format(p_cdc, cdch_set_line_coding_stage2_data_format_complete, xfer->user_data),);
  } else {
    xfer->complete_cb = p_cdc->user_complete_cb;
    if (xfer->complete_cb != NULL) {
      xfer->complete_cb(xfer);
    }
  }
}

static void cdch_set_line_coding_stage2_data_format_complete(tuh_xfer_t *xfer) {
  cdch_interface_t *p_cdc = get_itf_by_xfer(xfer);
  TU_ASSERT(p_cdc && p_cdc->serial_drid < SERIAL_DRIVER_COUNT,);
  TU_LOG_DRV("  stage2 set data format result = %u\r\n", xfer->result);

  if (xfer->result == XFER_RESULT_SUCCESS) {
    p_cdc->line.coding = p_cdc->requested_line.coding; // update data format
  }

  xfer->complete_cb = p_cdc->user_complete_cb;
  if (xfer->complete_cb != NULL) {
    xfer->complete_cb(xfer);
  }
}

//--------------------------------------------------------------------+
// ACM
//--------------------------------------------------------------------+

// internal control complete to update state such as line state, encoding
static void acm_internal_control_complete(cdch_interface_t *p_cdc, tuh_xfer_t *xfer) {
  TU_VERIFY (xfer->result == XFER_RESULT_SUCCESS,);
  const tusb_control_request_t * setup = xfer->setup;

  switch (setup->bRequest) {
    case CDC_REQUEST_SET_CONTROL_LINE_STATE:
      p_cdc->line.control_state = p_cdc->requested_line.control_state;
      break;

    case CDC_REQUEST_SET_LINE_CODING:
      p_cdc->line.coding = p_cdc->requested_line.coding;
      break;

    default:
      break; // unknown request
  }
}

static bool acm_set_control_line_state(cdch_interface_t *p_cdc, tuh_xfer_cb_t complete_cb, uintptr_t user_data) {
  TU_VERIFY(p_cdc->acm.capability.support_line_request != 0);

  const tusb_control_request_t request = {
    .bmRequestType_bit = {
      .recipient = TUSB_REQ_RCPT_INTERFACE,
      .type      = TUSB_REQ_TYPE_CLASS,
      .direction = TUSB_DIR_OUT
    },
    .bRequest = CDC_REQUEST_SET_CONTROL_LINE_STATE,
    .wValue   = tu_htole16((uint16_t) p_cdc->requested_line.control_state.value),
    .wIndex   = tu_htole16((uint16_t) p_cdc->bInterfaceNumber),
    .wLength  = 0
  };

  tuh_xfer_t xfer = {
    .daddr       = p_cdc->daddr,
    .ep_addr     = 0,
    .setup       = &request,
    .buffer      = NULL,
    .complete_cb = complete_cb,
    .user_data   = user_data
  };

  return tuh_control_xfer(&xfer);
}

static bool acm_set_line_coding(cdch_interface_t *p_cdc, tuh_xfer_cb_t complete_cb, uintptr_t user_data) {
  TU_VERIFY(p_cdc->acm.capability.support_line_request != 0);
  TU_VERIFY((p_cdc->requested_line.coding.data_bits >= 5 && p_cdc->requested_line.coding.data_bits <= 8) ||
            p_cdc->requested_line.coding.data_bits == 16);

  tusb_control_request_t const request = {
    .bmRequestType_bit = {
      .recipient = TUSB_REQ_RCPT_INTERFACE,
      .type      = TUSB_REQ_TYPE_CLASS,
      .direction = TUSB_DIR_OUT
    },
    .bRequest = CDC_REQUEST_SET_LINE_CODING,
    .wValue   = 0,
    .wIndex   = tu_htole16((uint16_t) p_cdc->bInterfaceNumber),
    .wLength  = tu_htole16((uint16_t) sizeof(cdc_line_coding_t))
  };

  // use local ctrl buf to hold line coding since user line_coding variable does not live long enough
  uint8_t const idx = get_idx_by_ptr(p_cdc);
  uint8_t *ctrl_buf = cdch_epbuf[idx].ctrl;
  memcpy(ctrl_buf, &p_cdc->requested_line.coding, sizeof(cdc_line_coding_t));

  tuh_xfer_t xfer = {
    .daddr       = p_cdc->daddr,
    .ep_addr     = 0,
    .setup       = &request,
    .buffer      = ctrl_buf,
    .complete_cb = complete_cb,
    .user_data   = user_data
  };

  return tuh_control_xfer(&xfer);
}

//------------- Enumeration -------------//
enum {
  CONFIG_ACM_COMPLETE = 0
};

static uint16_t acm_open(uint8_t daddr, const tusb_desc_interface_t *itf_desc, uint16_t max_len) {
  const uint8_t *p_desc   = (const uint8_t *)itf_desc;
  const uint8_t *desc_end = p_desc + max_len;

  cdch_interface_t *p_cdc = make_new_itf(daddr, itf_desc);
  TU_VERIFY(p_cdc, 0);
  p_cdc->serial_drid = SERIAL_DRIVER_ACM;

  //------------- Control Interface -------------//
  p_desc = tu_desc_next(p_desc);

  // Communication Functional Descriptors
  while ((p_desc < desc_end) && (TUSB_DESC_CS_INTERFACE == tu_desc_type(p_desc))) {
    if (CDC_FUNC_DESC_ABSTRACT_CONTROL_MANAGEMENT == cdc_functional_desc_typeof(p_desc)) {
      // save ACM bmCapabilities
      p_cdc->acm.capability = ((cdc_desc_func_acm_t const *) p_desc)->bmCapabilities;
    }

    p_desc = tu_desc_next(p_desc);
  }

  // Open notification endpoint of control interface if any
  if (itf_desc->bNumEndpoints == 1) {
    TU_ASSERT(TUSB_DESC_ENDPOINT == tu_desc_type(p_desc), 0);
    const tusb_desc_endpoint_t *desc_ep = (const tusb_desc_endpoint_t *)p_desc;
    TU_ASSERT(tuh_edpt_open(daddr, desc_ep), 0);
    p_cdc->ep_notif = desc_ep->bEndpointAddress;

    p_desc = tu_desc_next(p_desc);
  }

  //------------- Data Interface (if any) -------------//
  if (TUSB_DESC_INTERFACE == tu_desc_type(p_desc)) {
    const tusb_desc_interface_t *data_itf = (const tusb_desc_interface_t *)p_desc;
    if (data_itf->bInterfaceClass == TUSB_CLASS_CDC_DATA) {
      p_desc = tu_desc_next(p_desc); // next to endpoint descriptor

      // data endpoints expected to be in pairs
      TU_ASSERT(open_ep_stream_pair(p_cdc, (const tusb_desc_endpoint_t *)p_desc), 0);
      p_desc += data_itf->bNumEndpoints * sizeof(tusb_desc_endpoint_t);
    }
  }

  return (uint16_t)((uintptr_t)p_desc - (uintptr_t)itf_desc);
}

static bool acm_process_set_config(cdch_interface_t *p_cdc, tuh_xfer_t *xfer) {
  TU_ASSERT(xfer->result == XFER_RESULT_SUCCESS);
  (void) p_cdc;
  const uintptr_t state = xfer->user_data;

  switch (state) {
    case CONFIG_ACM_COMPLETE: {
      xfer->user_data = 0; // kick-off set line state on enum
      cdch_process_line_state_on_enum(xfer);
      break;
    }

    default:
      return false; // invalid state
  }

  return true;
}

#endif
