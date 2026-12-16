#include "usb_bsp.h"
#include "tusb.h"

int main(void)
{
    const tusb_rhport_init_t usb = {
        .role = TUSB_ROLE_DEVICE,
        .speed = USB_HIGH_SPEED ? TUSB_SPEED_HIGH : TUSB_SPEED_FULL,
    };
    uint8_t pending[CFG_TUD_CDC_EP_BUFSIZE];
    uint32_t size = 0;
    uint32_t offset = 0;

    if (!usb_board_init() || !tusb_init(USB_RHPORT, &usb)) {
        while (1) {}
    }

    while (1) {
        tud_task();

        if (!tud_mounted()) {
            offset = size = 0;
            continue;
        }

        if (offset == size) {
            offset = 0;
            size = tud_cdc_read(pending, sizeof(pending));
        }
        if (offset < size) {
            offset += tud_cdc_write(pending + offset, size - offset);
            tud_cdc_write_flush();
        }
    }
}
