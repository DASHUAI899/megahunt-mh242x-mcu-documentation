#include "tusb.h"

enum { ITF_HID, ITF_MSC, ITF_COUNT, CONFIG_LEN = TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN + TUD_MSC_DESC_LEN };

static const uint8_t report_desc[] = {
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x09, 0x01, 0xA1, 0x00, 0x05, 0x09,
    0x19, 0x01, 0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x95, 0x03, 0x75, 0x01,
    0x81, 0x02, 0x95, 0x01, 0x75, 0x05, 0x81, 0x01, 0x05, 0x01, 0x09, 0x30,
    0x09, 0x31, 0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x03,
    0x81, 0x06, 0xC0, 0x09, 0x3c, 0x05, 0xff, 0x09, 0x01, 0x15, 0x00, 0x25,
    0x01, 0x75, 0x01, 0x95, 0x02, 0xb1, 0x22, 0x75, 0x06, 0x95, 0x01, 0xb1,
    0x01, 0xc0,
};
static const tusb_desc_device_t device_desc = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = 0,
    .bDeviceSubClass = 0,
    .bDeviceProtocol = 0,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0x0483,
    .idProduct = 0x3257,
    .bcdDevice = 0x0100,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};

#define USB_CONFIG(packet_size, interval) \
    TUD_CONFIG_DESCRIPTOR(1, ITF_COUNT, 0, CONFIG_LEN, TUSB_DESC_CONFIG_ATT_SELF_POWERED, 100), \
    TUD_HID_DESCRIPTOR(ITF_HID, 0, HID_ITF_PROTOCOL_MOUSE, sizeof(report_desc), 0x81, 4, interval), \
    TUD_MSC_DESCRIPTOR(ITF_MSC, 0, 0x02, 0x82, packet_size)

static const uint8_t fs_config[] = { USB_CONFIG(64, 10) };
#if USB_HIGH_SPEED
static const uint8_t hs_config[] = { USB_CONFIG(512, 7) };
#endif

uint8_t const *tud_descriptor_device_cb(void)
{
    return (const uint8_t *)&device_desc;
}

uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
    if (index != 0) {
        return NULL;
    }
#if USB_HIGH_SPEED
    if (tud_speed_get() == TUSB_SPEED_HIGH) {
        return hs_config;
    }
#endif
    return fs_config;
}

#if USB_HIGH_SPEED
uint8_t const *tud_descriptor_device_qualifier_cb(void)
{
    static const tusb_desc_device_qualifier_t qualifier = {
        .bLength = sizeof(tusb_desc_device_qualifier_t),
        .bDescriptorType = TUSB_DESC_DEVICE_QUALIFIER,
        .bcdUSB = 0x0200,
        .bDeviceClass = 0,
        .bDeviceSubClass = 0,
        .bDeviceProtocol = 0,
        .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
        .bNumConfigurations = 1,
    };
    return (const uint8_t *)&qualifier;
}

uint8_t const *tud_descriptor_other_speed_configuration_cb(uint8_t index)
{
    static uint8_t other_speed[CONFIG_LEN];
    if (index != 0) {
        return NULL;
    }
    const uint8_t *config = tud_speed_get() == TUSB_SPEED_HIGH ? fs_config : hs_config;
    memcpy(other_speed, config, sizeof(other_speed));
    other_speed[1] = TUSB_DESC_OTHER_SPEED_CONFIG;
    return other_speed;
}
#endif

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    static const char *const strings[] = { NULL, "MegaHunt", "Composite in FS Mode", NULL };
    static const char hex[] = "0123456789ABCDEF";
    static uint16_t desc[32];
    size_t count = 0;
    (void)langid;

    if (index == 0) {
        desc[1] = 0x0409;
        count = 1;
    } else if (index == device_desc.iSerialNumber) {
        const volatile uint32_t *uid = (const volatile uint32_t *)0x1FFF7A10u;
        const uint32_t first = uid[0] + uid[2];
        const uint32_t second = uid[1];
        for (unsigned i = 0; i < 8; ++i) {
            desc[++count] = hex[(first >> (28 - 4 * i)) & 0x0f];
        }
        for (unsigned i = 0; i < 4; ++i) {
            desc[++count] = hex[(second >> (28 - 4 * i)) & 0x0f];
        }
    } else {
        if (index >= TU_ARRAY_SIZE(strings)) {
            return NULL;
        }
        const char *text = strings[index];
#if USB_HIGH_SPEED
        if (index == 2 && tud_speed_get() == TUSB_SPEED_HIGH) {
            text = "Composite in HS Mode";
        }
#endif
        while (*text && count < TU_ARRAY_SIZE(desc) - 1) {
            desc[++count] = (uint8_t)*text++;
        }
    }
    desc[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * count + 2));
    return desc;
}

uint8_t const *tud_hid_descriptor_report_cb(uint8_t instance)
{
    return instance == 0 ? report_desc : NULL;
}
