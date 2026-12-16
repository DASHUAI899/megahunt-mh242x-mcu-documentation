#include "usb_bsp.h"
#include "tusb.h"

static uint8_t pending[CFG_TUD_HID_EP_BUFSIZE];
static uint16_t pending_size;

void tud_umount_cb(void)
{
    pending_size = 0;
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t type,
                               uint8_t *buffer, uint16_t length)
{
    (void)instance;
    (void)report_id;
    (void)type;
    const uint16_t size = tu_min16(length, pending_size);
    memcpy(buffer, pending, size);
    return size;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t type,
                           const uint8_t *buffer, uint16_t length)
{
    (void)instance;
    (void)report_id;
    if (type == HID_REPORT_TYPE_OUTPUT && length && pending_size == 0) {
        pending_size = tu_min16(length, sizeof(pending));
        memcpy(pending, buffer, pending_size);
    }
}

static void hid_loopback_task(void)
{
    if (pending_size && tud_hid_ready() && tud_hid_report(0, pending, pending_size)) {
        pending_size = 0;
    }
}

int main(void)
{
    const tusb_rhport_init_t usb = {
        .role = TUSB_ROLE_DEVICE,
        .speed = USB_HIGH_SPEED ? TUSB_SPEED_HIGH : TUSB_SPEED_FULL,
    };

    if (!usb_board_init() || !tusb_init(USB_RHPORT, &usb)) {
        while (1) {}
    }

    while (1) {
        tud_task();
        hid_loopback_task();
    }
}
