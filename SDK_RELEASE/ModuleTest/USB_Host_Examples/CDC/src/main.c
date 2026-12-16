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

#define BUTTON_GPIO_CLOCKS RCC_AHB1_GPIOA
#define K2_PORT                  GPIOA
#define K2_PIN                   GPIO_PIN_2
#define K4_PORT                  GPIOA
#define K4_PIN                   GPIO_PIN_4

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

enum { KEY_K2 = 1u << 0, KEY_K4 = 1u << 1 };

static void buttons_init(void)
{
    gpio_cfg_t gpio = {
        .speed = GPIO_SPEED_FAST,
        .mode = GPIO_MODE_INPUT,
        .otype = GPIO_OTYPE_PP,
        .pull = GPIO_PULL_UP,
    };

    rcc_ahb1_clock_enable(BUTTON_GPIO_CLOCKS);
    gpio.pins = K2_PIN;
    gpio_init(K2_PORT, &gpio);
    gpio.pins = K4_PIN;
    gpio_init(K4_PORT, &gpio);
}

static uint16_t buttons_pressed(void)
{
    static uint16_t previous;
    static uint32_t sampled_at;
    const uint32_t now = tusb_time_millis_api();
    if (now - sampled_at < 25) {
        return 0;
    }
    sampled_at = now;
    const uint16_t pressed =
        (gpio_pin_read(K2_PORT, K2_PIN) ? 0 : KEY_K2) |
        (gpio_pin_read(K4_PORT, K4_PIN) ? 0 : KEY_K4);
    const uint16_t changed = pressed & ~previous;
    previous = pressed;
    return changed;
}

static uint8_t cdc_index = TUSB_INDEX_INVALID_8;
static bool receive;
static bool line_state_pending;

void tuh_cdc_mount_cb(uint8_t index)
{
    cdc_index = index;
    receive = false;
    line_state_pending = true;
    puts("CDC connected. K2_PORT, K2_PIN sends data, K4_PORT, K4_PIN toggles reception.");
}

void tuh_cdc_umount_cb(uint8_t index)
{
    if (index == cdc_index) {
        cdc_index = TUSB_INDEX_INVALID_8;
        puts("CDC disconnected.");
    }
}

static void cdc_task(void)
{
    static const char message[] = "usb host cdc driver demo! ";
    const uint16_t keys = buttons_pressed();
    if (cdc_index == TUSB_INDEX_INVALID_8) {
        return;
    }

    if (keys & KEY_K4) {
        receive = !receive;
        line_state_pending = true;
        puts(receive ? "CDC reception on." : "CDC reception off.");
    }
    if (line_state_pending &&
        tuh_cdc_set_control_line_state(cdc_index, receive ? 3 : 0, NULL, 0)) {
        line_state_pending = false;
    }
    if ((keys & KEY_K2) && tuh_cdc_write_available(cdc_index) >= sizeof(message) - 1) {
        tuh_cdc_write(cdc_index, message, sizeof(message) - 1);
        tuh_cdc_write_flush(cdc_index);
    }
    if (tuh_cdc_read_available(cdc_index)) {
        uint8_t data[64];
        const uint32_t length = tuh_cdc_read(cdc_index, data, sizeof(data));
        if (receive) {
            for (uint32_t i = 0; i < length; ++i) {
                putchar(data[i]);
            }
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
    buttons_init();
    puts("USB Host CDC");

    while (1) {
        tuh_task_ext(0, false);
        cdc_task();
    }
}
