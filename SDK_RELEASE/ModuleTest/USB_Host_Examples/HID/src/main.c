#include "usb_bsp.h"
#include "mh242x.h"
#include "tusb.h"
#include <stdio.h>

#define UART_GPIO_CLOCKS RCC_AHB1_GPIOA
#define UART_TX_PORT             GPIOA
#define UART_TX_PIN              GPIO_PIN_1
#define UART_TX_AF               GPIO_AF8_UART4
#define UART_RX_PORT             GPIOA
#define UART_RX_PIN              GPIO_PIN_0
#define UART_RX_AF               GPIO_AF8_UART4
#define UART_SWAP_TX_RX  1

static void log_init(void)
{
    gpio_cfg_t gpio = {
        .speed = GPIO_SPEED_FAST,
        .mode = GPIO_MODE_AF,
        .otype = GPIO_OTYPE_PP,
        .pull = GPIO_PULL_UP,
    };

    const usart_cfg_t uart = {
        .baudrate = 115200,
        .word_len = USART_WORD_LEN_8B,
        .stop_bits = USART_STOP_BITS_1,
        .parity = USART_PARITY_NONE,
        .flow_ctrl = USART_FLOW_CTRL_NONE,
        .mode = USART_MODE_TX | USART_MODE_RX,
    };
    rcc_ahb1_clock_enable(UART_GPIO_CLOCKS);
    rcc_apb1_clock_enable(RCC_APB1_UART4);
    gpio.pins = UART_TX_PIN;
    gpio_af_set(UART_TX_PORT, UART_TX_PIN, UART_TX_AF);
    gpio_init(UART_TX_PORT, &gpio);

    gpio.pins = UART_RX_PIN;
    gpio_af_set(UART_RX_PORT, UART_RX_PIN, UART_RX_AF);
    gpio_init(UART_RX_PORT, &gpio);
    usart_init(UART4, &uart);
#if UART_SWAP_TX_RX
    usart_txrx_swap_enable(UART4);
#else
    usart_txrx_swap_disable(UART4);
#endif
    usart_enable(UART4);
}

int fputc(int ch, FILE *stream)
{
    (void)stream;
    if (ch == '\n') {
        while (!usart_flag_get(UART4, USART_FLAG_TXE)) {}
        usart_data_send(UART4, '\r');
    }
    while (!usart_flag_get(UART4, USART_FLAG_TXE)) {}
    usart_data_send(UART4, (uint8_t)ch);
    return ch;
}

static uint8_t previous_keys[CFG_TUH_HID][6];
static bool receive_pending[CFG_TUH_HID];
static uint8_t devices[CFG_TUH_HID];

void tuh_hid_mount_cb(uint8_t address, uint8_t index, const uint8_t *descriptor, uint16_t length)
{
    (void)descriptor;
    (void)length;
    if (index >= CFG_TUH_HID) {
        return;
    }
    if (tuh_hid_interface_protocol(address, index) != HID_ITF_PROTOCOL_NONE) {
        devices[index] = address;
        receive_pending[index] = true;
        memset(previous_keys[index], 0, sizeof(previous_keys[index]));
        puts("HID boot interface connected.");
    }
}

void tuh_hid_umount_cb(uint8_t address, uint8_t index)
{
    if (index < CFG_TUH_HID && devices[index] == address) {
        devices[index] = 0;
        receive_pending[index] = false;
        puts("HID disconnected.");
    }
}

static void keyboard_report(uint8_t index, const uint8_t *data)
{
    static const uint8_t ascii[128][2] = { HID_KEYCODE_TO_ASCII };
    const uint8_t *keys = data + 2;
    if (keys[0] == 1) {
        return;
    }
    const bool shift = (data[0] & (KEYBOARD_MODIFIER_LEFTSHIFT | KEYBOARD_MODIFIER_RIGHTSHIFT)) != 0;
    for (unsigned i = 0; i < 6; ++i) {
        if (keys[i] && keys[i] < TU_ARRAY_SIZE(ascii) &&
            !memchr(previous_keys[index], keys[i], sizeof(previous_keys[index]))) {
            const uint8_t character = ascii[keys[i]][shift];
            if (character) {
                putchar(character);
            }
        }
    }
    memcpy(previous_keys[index], keys, sizeof(previous_keys[index]));
}

void tuh_hid_report_received_cb(uint8_t address, uint8_t index, const uint8_t *data, uint16_t length)
{
    if (index >= CFG_TUH_HID || devices[index] != address) {
        return;
    }
    const uint8_t protocol = tuh_hid_interface_protocol(address, index);
    if (protocol == HID_ITF_PROTOCOL_KEYBOARD && length >= 8) {
        keyboard_report(index, data);
    } else if (protocol == HID_ITF_PROTOCOL_MOUSE && length >= 3) {
        printf("button=%u, x=%d, y=%d\n", data[0], (int8_t)data[1], (int8_t)data[2]);
    }
    receive_pending[index] = true;
}

static void hid_task(void)
{
    for (uint8_t i = 0; i < CFG_TUH_HID; ++i) {
        if (receive_pending[i] && tuh_hid_receive_report(devices[i], i)) {
            receive_pending[i] = false;
        }
    }
}

int main(void)
{
    const tusb_rhport_init_t usb = {
        .role = TUSB_ROLE_HOST,
        .speed = USB_HIGH_SPEED ? TUSB_SPEED_HIGH : TUSB_SPEED_FULL,
    };

    if (!usb_board_init() || !tusb_init(USB_RHPORT, &usb)) {
        while (1) {}
    }

    log_init();
    puts("USB Host HID");

    while (1) {
        tuh_task_ext(0, false);
        hid_task();
    }
}
