/* GT911 register protocol referenced from Game2048 SYSTEM/GT911 (EYA-DISPLAY,
 * V2.0, 2022-04-28). GPIO and transport rewritten for MH242x LQFP100.
 * J14/J17: SDA pin1=PC9, SCL pin2=PA8, INT pin3=PC6, RST pin4=PC7.
 * Poll reports; INT is used only for the reset/address selection sequence. */
#include "touch.h"
#include <string.h>

static uint8_t address = 0x14;
static uint16_t rawWidth, rawHeight;
static uint32_t cyclesPerUs;
#define SDA(v) gpio_pin_write(GPIOC, GPIO_PIN_9, (v) ? true : false)
#define SCL(v) gpio_pin_write(GPIOA, GPIO_PIN_8, (v) ? true : false)
#define READ_SDA() gpio_pin_read(GPIOC, GPIO_PIN_9)

/* The legacy Delay_Us reprograms SysTick. DWT keeps the 1ms UI tick intact. */
static void wait_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = us * cyclesPerUs;
    while ((uint32_t)(DWT->CYCCNT - start) < cycles) {}
}

static int clock_high(void)
{
    uint16_t timeout = 200;
    SCL(1);
    while (!gpio_pin_read(GPIOA, GPIO_PIN_8)) {
        if (--timeout == 0) return 0;
        wait_us(1);
    }
    wait_us(5);
    return 1;
}

static void stop(void)
{
    SCL(0); SDA(0); wait_us(5);
    (void)clock_high(); SDA(1); wait_us(5);
}

static int start(void)
{
    SDA(1); wait_us(5);
    if (!clock_high() || !READ_SDA()) return 0;
    SDA(0); wait_us(5); SCL(0); wait_us(5);
    return 1;
}

static int send(uint8_t value)
{
    uint8_t i, ack;
    for (i = 0; i < 8; ++i) {
        SDA(value & 0x80); value <<= 1; wait_us(5);
        if (!clock_high()) return 0;
        SCL(0); wait_us(5);
    }
    SDA(1); wait_us(5);
    if (!clock_high()) return 0;
    ack = !READ_SDA(); SCL(0); wait_us(5);
    return ack;
}

static int receive(uint8_t *value, uint8_t ack)
{
    uint8_t i, data = 0;
    SDA(1);
    for (i = 0; i < 8; ++i) {
        wait_us(5);
        if (!clock_high()) return 0;
        data = (uint8_t)((data << 1) | READ_SDA());
        SCL(0); wait_us(5);
    }
    SDA(!ack); wait_us(5);
    if (!clock_high()) return 0;
    SCL(0); SDA(1); wait_us(5);
    *value = data;
    return 1;
}

static int read_reg(uint16_t reg, uint8_t *data, uint8_t count)
{
    uint8_t i;
    int ok = start() && send(address << 1) && send(reg >> 8)
        && send((uint8_t)reg) && start() && send((address << 1) | 1);
    for (i = 0; ok && i < count; ++i)
        ok = receive(&data[i], i + 1 < count);
    stop();
    return ok;
}

static int write_byte(uint16_t reg, uint8_t value)
{
    int ok = start() && send(address << 1) && send(reg >> 8)
        && send((uint8_t)reg) && send(value);
    stop();
    return ok;
}

static void reset_controller(uint8_t high)
{
    gpio_cfg_t gpio;
    gpio_cfg_default(&gpio);
    gpio.pins = GPIO_PIN_6 | GPIO_PIN_7;
    gpio.mode = GPIO_MODE_OUTPUT;
    gpio.otype = GPIO_OTYPE_PP;
    gpio.speed = GPIO_SPEED_FAST;
    gpio_pin_reset(GPIOC, GPIO_PIN_6 | GPIO_PIN_7);
    gpio_init(GPIOC, &gpio);
    wait_us(20000);
    gpio_pin_write(GPIOC, GPIO_PIN_6, high ? true : false);
    wait_us(2000);
    gpio_pin_set(GPIOC, GPIO_PIN_7);
    wait_us(10000);
    gpio_pin_reset(GPIOC, GPIO_PIN_6);
    wait_us(50000);
    gpio.pins = GPIO_PIN_6;
    gpio.mode = GPIO_MODE_INPUT;
    gpio.pull = GPIO_PULL_NONE;
    gpio_init(GPIOC, &gpio);
    wait_us(100000);
}

int Touch_Init(void)
{
    gpio_cfg_t gpio;
    rcc_clocks_t clocks;
    uint8_t pid[4], size[4], attempt;
    rcc_clocks_get(&clocks);
    cyclesPerUs = clocks.hclk / 1000000U;
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    rcc_ahb1_clock_enable(RCC_AHB1_GPIOA | RCC_AHB1_GPIOC);
    gpio_cfg_default(&gpio);
    gpio.mode = GPIO_MODE_OUTPUT;
    gpio.otype = GPIO_OTYPE_OD;
    gpio.pull = GPIO_PULL_UP;
    gpio.speed = GPIO_SPEED_FAST;
    SDA(1); SCL(1);
    gpio.pins = GPIO_PIN_8; gpio_init(GPIOA, &gpio);
    gpio.pins = GPIO_PIN_9; gpio_init(GPIOC, &gpio);
    rawWidth = rawHeight = 0;
    for (attempt = 0; attempt < 2; ++attempt) {
        address = attempt ? 0x5D : 0x14;
        reset_controller(attempt == 0);
        if (!read_reg(0x8140, pid, 4) || memcmp(pid, "911", 3)) continue;
        /* Retain the module's factory configuration; read its native range. */
        if (!read_reg(0x8048, size, 4)) continue;
        rawWidth = size[0] | ((uint16_t)size[1] << 8);
        rawHeight = size[2] | ((uint16_t)size[3] << 8);
        if (rawWidth < 2 || rawHeight < 2 || rawWidth > 4096 || rawHeight > 4096)
            continue;
        if (write_byte(0x814E, 0)) return 1;
    }
    return 0;
}

int Touch_Read(TouchPoint *point)
{
    uint8_t status, data[40], count, i, selected = 0;
    uint16_t x, y, width, height;
    TouchPoint next;
    if (!read_reg(0x814E, &status, 1)) return -1;
    if (!(status & 0x80)) return 0;
    count = status & 15;
    if (count > 5) { (void)write_byte(0x814E, 0); return -1; }
    next = *point;
    next.count = count; next.down = (count != 0);
    if (count) {
        if (!read_reg(0x814F, data, count * 8)) return -1;
        /* Keep tracking the same finger if the report order changes. */
        if (point->down)
            for (i = 0; i < count; ++i)
                if (data[i * 8] == point->id) { selected = i; break; }
        i = selected * 8;
        next.id = data[i];
        next.raw_x = x = data[i + 1] | ((uint16_t)data[i + 2] << 8);
        next.raw_y = y = data[i + 3] | ((uint16_t)data[i + 4] << 8);
        if (x >= rawWidth || y >= rawHeight) {
            (void)write_byte(0x814E, 0); return -1;
        }
        width = rawWidth; height = rawHeight;
#if TOUCH_SWAP_XY
        x = next.raw_y; y = next.raw_x;
        width = rawHeight; height = rawWidth;
#endif
        x = (uint16_t)((uint32_t)x * 479U / (width - 1));
        y = (uint16_t)((uint32_t)y * 319U / (height - 1));
#if TOUCH_FLIP_X
        x = 479 - x;
#endif
#if TOUCH_FLIP_Y
        y = 319 - y;
#endif
        next.x = x; next.y = y;
    }
    if (!write_byte(0x814E, 0)) return -1;
    *point = next;
    return 1;
}

uint8_t Touch_Address(void) { return address; }
uint16_t Touch_RawWidth(void) { return rawWidth; }
uint16_t Touch_RawHeight(void) { return rawHeight; }
