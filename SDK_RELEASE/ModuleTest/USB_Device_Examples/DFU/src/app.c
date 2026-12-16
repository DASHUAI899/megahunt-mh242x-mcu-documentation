
#include "usb_bsp.h"
#include "mh242x.h"
#include "tusb.h"

#define DFU_BUTTON_GPIO_CLOCK RCC_AHB1_GPIOF
#define DFU_BUTTON_PORT          GPIOF
#define DFU_BUTTON_PIN           GPIO_PIN_0

#define APP_BASE 0x0800C000u
#define FLASH_END 0x08100000u
#define OTP_BASE 0x1FFF7800u
#define OTP_END (OTP_BASE + 528u)

static uint32_t address_pointer[] = { APP_BASE, OTP_BASE };

static bool valid_range(uint8_t alt, uint32_t address, uint32_t length)
{
    const uint32_t start = alt == 0 ? APP_BASE : OTP_BASE;
    const uint32_t end = alt == 0 ? FLASH_END : OTP_END;
    return alt < TU_ARRAY_SIZE(address_pointer) && address >= start &&
           address < end && length <= end - address;
}

static uint8_t erase_sector(uint32_t address)
{
    static const uint32_t sectors[] = {
        0x0800C000, 0x08010000, 0x08020000, 0x08040000, 0x08060000,
        0x08080000, 0x080A0000, 0x080C0000, 0x080E0000,
    };
    for (unsigned i = 0; i < TU_ARRAY_SIZE(sectors); ++i) {
        if (address == sectors[i]) {
            flash_unlock();
            const flash_status_t result =
                flash_sector_erase((flash_sector_t)((i + 3u) * 8u), FLASH_VOLTAGE_RANGE_3);
            flash_lock();
            return result == FLASH_STATUS_OK ? DFU_STATUS_OK : DFU_STATUS_ERR_ERASE;
        }
    }
    return DFU_STATUS_ERR_ADDRESS;
}

static uint8_t write_flash(uint32_t address, const uint8_t *data, uint16_t length)
{
    uint8_t status = DFU_STATUS_OK;
    flash_unlock();
    for (uint16_t i = 0; i < length; ++i) {
        if (flash_program_byte(address + i, data[i]) != FLASH_STATUS_OK) {
            status = DFU_STATUS_ERR_WRITE;
            break;
        }
    }
    flash_lock();
    return status;
}

uint32_t tud_dfu_get_timeout_cb(uint8_t alt, uint8_t state)
{
    (void)alt;
    return state == DFU_DNBUSY ? 100 : 0;
}

void tud_dfu_download_cb(uint8_t alt, uint16_t block, const uint8_t *data, uint16_t length)
{
    uint8_t status = DFU_STATUS_ERR_ADDRESS;
    if (alt < TU_ARRAY_SIZE(address_pointer)) {
        if (block == 0 && length == 5) {
            const uint32_t address = (uint32_t)data[1] | (uint32_t)data[2] << 8 |
                                     (uint32_t)data[3] << 16 | (uint32_t)data[4] << 24;
            if (valid_range(alt, address, 0)) {
                if (data[0] == 0x21) {
                    address_pointer[alt] = address;
                    status = DFU_STATUS_OK;
                } else if (data[0] == 0x41 && alt == 0) {
                    status = erase_sector(address);
                } else {
                    status = DFU_STATUS_ERR_STALLEDPKT;
                }
            }
        } else if (block >= 2) {
            const uint32_t address = address_pointer[alt] + (block - 2u) * CFG_TUD_DFU_XFER_BUFSIZE;
            if (valid_range(alt, address, length)) {
                status = write_flash(address, data, length);
            }
        }
    }
    tud_dfu_finish_flashing(status);
}

uint16_t tud_dfu_upload_cb(uint8_t alt, uint16_t block, uint8_t *data, uint16_t length)
{
    if (alt >= TU_ARRAY_SIZE(address_pointer)) {
        return 0;
    }
    if (block == 0) {
        static const uint8_t commands[] = { 0x00, 0x21, 0x41 };
        const uint16_t count = tu_min16(length, sizeof(commands));
        memcpy(data, commands, count);
        return count;
    }
    if (block < 2) {
        return 0;
    }
    const uint32_t address = address_pointer[alt] + (block - 2u) * CFG_TUD_DFU_XFER_BUFSIZE;
    if (!valid_range(alt, address, 0)) {
        return 0;
    }
    const uint16_t count = tu_min32(length, (alt == 0 ? FLASH_END : OTP_END) - address);
    memcpy(data, (const void *)address, count);
    return count;
}

void tud_dfu_manifest_cb(uint8_t alt)
{
    (void)alt;
    tud_dfu_finish_flashing(DFU_STATUS_OK);
}

void tud_dfu_detach_cb(void)
{
    NVIC_SystemReset();
}

static void start_user_app(void)
{
    const uint32_t *vectors = (const uint32_t *)APP_BASE;
    const uint32_t stack = vectors[0];
    const uint32_t reset = vectors[1];
    if (!gpio_pin_read(DFU_BUTTON_PORT, DFU_BUTTON_PIN) || stack <= 0x20000000u || stack > 0x20020000u ||
        (stack & 7u) || !(reset & 1u) || reset < APP_BASE || reset >= FLASH_END) {
        return;
    }
    SCB->VTOR = APP_BASE;
    __DSB();
    __ISB();
    __set_MSP(stack);
    ((void (*)(void))reset)();
    NVIC_SystemReset();
}

int main(void)
{
    gpio_cfg_t button = {
        .mode = GPIO_MODE_INPUT,
        .pull = GPIO_PULL_UP,
    };

    rcc_ahb1_clock_enable(DFU_BUTTON_GPIO_CLOCK);
    button.pins = DFU_BUTTON_PIN;
    gpio_init(DFU_BUTTON_PORT, &button);
    start_user_app();

    const tusb_rhport_init_t usb = {
        .role = TUSB_ROLE_DEVICE,
        .speed = USB_HIGH_SPEED ? TUSB_SPEED_HIGH : TUSB_SPEED_FULL,
    };
    if (!usb_board_init() || !tusb_init(USB_RHPORT, &usb)) {
        while (1) {}
    }
    while (1) {
        tud_task();
    }
}
