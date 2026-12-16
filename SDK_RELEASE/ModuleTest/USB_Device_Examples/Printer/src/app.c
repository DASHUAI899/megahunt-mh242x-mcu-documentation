#include "usb_bsp.h"
#include "tusb.h"

#define PRINTER_PACKET_SIZE (USB_HIGH_SPEED ? 512 : 64)

static uint8_t command_state;
static uint8_t reply[PRINTER_PACKET_SIZE + 2];
static uint16_t reply_size;
static uint16_t reply_offset;

static void printer_reset(void)
{
    command_state = 0;
    reply_size = 0;
    reply_offset = 0;
}

void tud_umount_cb(void)
{
    printer_reset();
}

void tud_printer_soft_reset_cb(uint8_t itf)
{
    tud_printer_n_read_flush(itf);
    tud_printer_n_write_clear(itf);
    printer_reset();
}

uint8_t tud_printer_get_port_status_cb(uint8_t itf)
{
    (void)itf;
    return 0x38;
}

const uint8_t *tud_printer_get_device_id_cb(uint8_t itf)
{
    static const char id[] = "MFG:Masung;CMD:ESC/POS;MDL:USB2.0_(ESP-002);CLS:PRINTER;";
    static uint8_t descriptor[sizeof(id) + 1];
    (void)itf;

    descriptor[0] = 0;
    descriptor[1] = sizeof(descriptor);
    memcpy(descriptor + 2, id, sizeof(id) - 1);
    return descriptor;
}

static uint8_t printer_status(uint8_t command)
{
    switch (command) {
    case 1: return 0x16;
    case 2:
    case 4: return 0x12;
    case 5: return 0x14;
    default: return 0;
    }
}

static void printer_task(void)
{
    if (!tud_mounted()) {
        return;
    }
    if (reply_offset == reply_size) {
        uint8_t input[PRINTER_PACKET_SIZE];
        const uint32_t length = tud_printer_read(input, sizeof(input));
        reply_offset = reply_size = 0;

        for (uint32_t i = 0; i < length; ++i) {
            const uint8_t value = input[i];
            if (command_state == 2) {
                const uint8_t status = printer_status(value);
                command_state = 0;
                if (status) {
                    reply[reply_size++] = status;
                    continue;
                }
                reply[reply_size++] = 0x10;
                reply[reply_size++] = 0x04;
            } else if (command_state == 1) {
                if (value == 0x04) {
                    command_state = 2;
                    continue;
                }
                reply[reply_size++] = 0x10;
                command_state = 0;
            }
            if (value == 0x10) {
                command_state = 1;
            } else {
                reply[reply_size++] = value;
            }
        }
    }

    if (reply_offset < reply_size) {
        reply_offset += tud_printer_write(reply + reply_offset, reply_size - reply_offset);
        tud_printer_write_flush();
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
        printer_task();
    }
}
