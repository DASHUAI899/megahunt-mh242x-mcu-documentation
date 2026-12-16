#include "usb_bsp.h"
#include "bsp_joystick.h"
#include "tusb.h"

static void mouse_task(void)
{
    static uint32_t last_report;
    const uint32_t now = tusb_time_millis_api();
    int8_t x = 0;
    int8_t y = 0;

    if (now - last_report < 10 || !tud_hid_ready()) {
        return;
    }
    last_report = now;

    if (!gpio_pin_read(JOYSTICK_UP_PORT, JOYSTICK_UP_PIN)) {
        y = -10;
    } else if (!gpio_pin_read(JOYSTICK_DOWN_PORT, JOYSTICK_DOWN_PIN)) {
        y = 10;
    } else if (!gpio_pin_read(JOYSTICK_LEFT_PORT, JOYSTICK_LEFT_PIN)) {
        x = -10;
    } else if (!gpio_pin_read(JOYSTICK_RIGHT_PORT, JOYSTICK_RIGHT_PIN)) {
        x = 10;
    }
    if (x || y) {
        const uint8_t report[] = { 0, (uint8_t)x, (uint8_t)y, 0 };
        tud_hid_report(0, report, sizeof(report));
    }
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t type,
                               uint8_t *buffer, uint16_t length)
{
    (void)instance;
    (void)report_id;
    (void)type;
    const uint16_t size = tu_min16(length, 4);
    memset(buffer, 0, size);
    return size;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t type,
                           const uint8_t *buffer, uint16_t length)
{
    (void)instance;
    (void)report_id;
    (void)type;
    (void)buffer;
    (void)length;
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

    JoyStick_Init();

    while (1) {
        tud_task();
        mouse_task();
    }
}
