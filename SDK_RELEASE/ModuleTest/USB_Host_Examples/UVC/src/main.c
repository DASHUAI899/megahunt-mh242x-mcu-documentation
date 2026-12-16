#include "usb_bsp.h"
#include "mh242x.h"
#include "tusb.h"
#include <stdio.h>

#include "uvc_host.h"
#include "usbh_usr.h"
#include "camera_lcd.h"

#define BUTTON_PORT GPIOC
#define BUTTON_PIN GPIO_PIN_13
#define BUTTON_CLOCK RCC_AHB1_GPIOC
#if USB_RHPORT == 1
#define LOG_PORT USART1
#define UART_TX_PORT GPIOA
#define UART_TX_PIN GPIO_PIN_9
#define UART_TX_AF GPIO_AF7_USART1
#define UART_RX_PORT GPIOA
#define UART_RX_PIN GPIO_PIN_10
#define UART_RX_AF GPIO_AF7_USART1
#else
#define LOG_PORT UART4
#define UART_TX_PORT             GPIOA
#define UART_TX_PIN              GPIO_PIN_1
#define UART_TX_AF               GPIO_AF8_UART4
#define UART_RX_PORT             GPIOA
#define UART_RX_PIN              GPIO_PIN_0
#define UART_RX_AF               GPIO_AF8_UART4
#endif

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
    rcc_ahb1_clock_enable(RCC_AHB1_GPIOA);
#if USB_RHPORT == 1
    rcc_apb2_clock_enable(RCC_APB2_USART1);
#else
    rcc_apb1_clock_enable(RCC_APB1_UART4);
#endif
    gpio.pins = UART_TX_PIN;
    gpio_af_set(UART_TX_PORT, UART_TX_PIN, UART_TX_AF);
    gpio_init(UART_TX_PORT, &gpio);

    gpio.pins = UART_RX_PIN;
    gpio_af_set(UART_RX_PORT, UART_RX_PIN, UART_RX_AF);
    gpio_init(UART_RX_PORT, &gpio);
    usart_init(LOG_PORT, &uart);
#if USB_RHPORT == 0
    usart_txrx_swap_enable(LOG_PORT);
#endif
    usart_enable(LOG_PORT);
}

static char log_buffer[256];
static uint8_t head, tail;

int fputc(int ch, FILE *stream)
{
    (void)stream;
    if ((uint8_t)(head + 1) != tail) log_buffer[head++] = (char)ch;
    return ch;
}

static void Camera_Button_Init(void)
{
    gpio_cfg_t gpio;
    rcc_ahb1_clock_enable(BUTTON_CLOCK);
    gpio.pins = BUTTON_PIN;
    gpio.mode = GPIO_MODE_INPUT;
    gpio.speed = GPIO_SPEED_LOW;
    gpio.otype = GPIO_OTYPE_PP;
    gpio.pull = GPIO_PULL_DOWN;
    gpio_init(BUTTON_PORT, &gpio);
}

static void Camera_Button_Process(void)
{
    static uint8_t last_level = 0;
    static uint8_t stable_level = 0;
    static uint32_t changed_at = 0;
    uint32_t now = tusb_time_millis_api();
    uint8_t level = gpio_pin_read(BUTTON_PORT, BUTTON_PIN);

    if (level != last_level) {
        last_level = level;
        changed_at = now;
    }
    if (level != stable_level && (uint32_t)(now - changed_at) >= 20U) {
        stable_level = level;
        if (stable_level)
            uvc_switch_resolution();
    }
}

int main(void)
{
    const tusb_rhport_init_t usb = {
        .role = TUSB_ROLE_HOST,
        .speed = USB_HIGH_SPEED ? TUSB_SPEED_HIGH : TUSB_SPEED_FULL,
    };

    if (!usb_board_init()) {
        while (1) {}
    }
    log_init();
    Camera_Button_Init();
#if UVC_DISPLAY
    if (UVC_FrameBuffer_Init()) {
        Camera_LCD_Init();
    } else {
        puts("PSRAM test failed, capture only.");
    }
#endif
    if (!tusb_init(USB_RHPORT, &usb)) {
        while (1) {}
    }
    puts("USB Host UVC");
    while (1) {
        tuh_task_ext(0, false);
        Camera_Button_Process();
        uvc_task();
#if UVC_DISPLAY
        UVC_FrameBuffer_Process();
        Camera_LCD_Process();
#endif
        if (tail != head && usart_flag_get(LOG_PORT, USART_FLAG_TXE)) {
            usart_data_send(LOG_PORT, (uint8_t)log_buffer[tail++]);
        }
    }
}
