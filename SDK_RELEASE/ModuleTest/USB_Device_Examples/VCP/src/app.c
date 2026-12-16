#include "usb_bsp.h"
#include "mh242x.h"
#include "tusb.h"

#define UART_GPIO_CLOCKS RCC_AHB1_GPIOA
#define UART_TX_PORT             GPIOA
#define UART_TX_PIN              GPIO_PIN_1
#define UART_TX_AF               GPIO_AF8_UART4
#define UART_RX_PORT             GPIOA
#define UART_RX_PIN              GPIO_PIN_0
#define UART_RX_AF               GPIO_AF8_UART4
#define UART_SWAP_TX_RX  1

static volatile uint16_t uart_rx_write;
static volatile uint16_t uart_rx_read;
static uint8_t uart_rx[512];

static void uart_configure(uint32_t baud, uint8_t stop_bits, uint8_t parity, uint8_t bits)
{
    static const usart_stop_bits_t stops[] = {
        USART_STOP_BITS_1, USART_STOP_BITS_1_5, USART_STOP_BITS_2,
    };
    static const usart_parity_t parities[] = {
        USART_PARITY_NONE, USART_PARITY_ODD, USART_PARITY_EVEN,
    };
    if (baud == 0 || stop_bits >= TU_ARRAY_SIZE(stops) || parity >= TU_ARRAY_SIZE(parities) ||
        (bits != 8 && (bits != 7 || parity == 0))) {
        return;
    }

    const usart_cfg_t uart = {
        .baudrate = baud,
        .word_len = (bits == 8 && parity != 0) ? USART_WORD_LEN_9B : USART_WORD_LEN_8B,
        .stop_bits = stops[stop_bits],
        .parity = parities[parity],
        .flow_ctrl = USART_FLOW_CTRL_NONE,
        .mode = USART_MODE_RX | USART_MODE_TX,
    };
    NVIC_DisableIRQ(UART4_IRQn);
    usart_disable(UART4);
    usart_init(UART4, &uart);
#if UART_SWAP_TX_RX
    usart_txrx_swap_enable(UART4);
#else
    usart_txrx_swap_disable(UART4);
#endif
    usart_enable(UART4);
    usart_it_enable(UART4, USART_IT_RXNE);
    NVIC_EnableIRQ(UART4_IRQn);
}

static void uart_init(void)
{
    gpio_cfg_t gpio = {
        .speed = GPIO_SPEED_HIGH,
        .mode = GPIO_MODE_AF,
        .otype = GPIO_OTYPE_PP,
        .pull = GPIO_PULL_NONE,
    };

    rcc_ahb1_clock_enable(UART_GPIO_CLOCKS);
    rcc_apb1_clock_enable(RCC_APB1_UART4);
    gpio.pins = UART_TX_PIN;
    gpio_af_set(UART_TX_PORT, UART_TX_PIN, UART_TX_AF);
    gpio_init(UART_TX_PORT, &gpio);

    gpio.pins = UART_RX_PIN;
    gpio_af_set(UART_RX_PORT, UART_RX_PIN, UART_RX_AF);
    gpio_init(UART_RX_PORT, &gpio);
    NVIC_SetPriority(UART4_IRQn, 6);
    uart_configure(115200, 0, 0, 8);
}

void UART4_IRQHandler(void)
{
    if (usart_flag_get(UART4, USART_FLAG_RXNE)) {
        const uint8_t data = (uint8_t)usart_data_recv(UART4);
        const uint16_t next = (uart_rx_write + 1u) % sizeof(uart_rx);
        if (next != uart_rx_read) {
            uart_rx[uart_rx_write] = data;
            uart_rx_write = next;
        }
    }
    if (usart_flag_get(UART4, USART_FLAG_ORE)) {
        (void)usart_data_recv(UART4);
    }
}

void tud_cdc_line_coding_cb(uint8_t itf, const cdc_line_coding_t *coding)
{
    (void)itf;
    uart_configure(coding->bit_rate, coding->stop_bits, coding->parity, coding->data_bits);
}

static void bridge_task(void)
{
    if (!tud_mounted()) {
        uart_rx_read = uart_rx_write;
        return;
    }

    while (tud_cdc_available() && usart_flag_get(UART4, USART_FLAG_TXE)) {
        const int32_t data = tud_cdc_read_char();
        if (data < 0) {
            break;
        }
        usart_data_send(UART4, (uint8_t)data);
    }
    const uint16_t write = uart_rx_write;
    const uint16_t read = uart_rx_read;
    const uint16_t count = (write >= read) ? (write - read) : (sizeof(uart_rx) - read);
    if (count) {
        uart_rx_read = (read + tud_cdc_write(uart_rx + read, count)) %
                       sizeof(uart_rx);
        tud_cdc_write_flush();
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

    uart_init();

    while (1) {
        tud_task();
        bridge_task();
    }
}
