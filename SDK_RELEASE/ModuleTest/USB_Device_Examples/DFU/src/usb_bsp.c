#include "usb_bsp.h"
#include "mh242x.h"
#include "tusb.h"
#include "device/dcd.h"

static volatile uint32_t ticks;

void usb_board_tick(void)
{
    ++ticks;
}

uint32_t tusb_time_millis_api(void)
{
    return ticks;
}

static bool wait_flag(rcc_flag_t flag, bool value)
{
    for (uint32_t timeout = 3000000; rcc_flag_get(flag) != value; --timeout) {
        if (timeout == 0) {
            return false;
        }
    }
    return true;
}

static bool clock_init(void)
{
    const rcc_pll_cfg_t pll = { RCC_PLL_SRC_HSE, 25, 480, 2, 10 };

    rcc_deinit();
    rcc_hse_enable();
    if (!wait_flag(RCC_FLAG_HSERDY, true)) {
        return false;
    }
    flash_latency_set(FLASH_ACR_LATENCY_7WS);
    rcc_hclk_prescaler_set(RCC_HCLK_DIV1);
    rcc_pclk1_prescaler_set(RCC_PCLK_DIV2);
    rcc_pclk2_prescaler_set(RCC_PCLK_DIV1);
    if (rcc_pll_config(&pll) != MH_OK) {
        return false;
    }
    rcc_pll_enable();
    if (!wait_flag(RCC_FLAG_PLLRDY, true)) {
        return false;
    }
    rcc_sysclk_source_set(RCC_SYSCLK_SRC_PLL);
    for (uint32_t timeout = 3000000; rcc_sysclk_source_get() != RCC_SYSCLK_SRC_PLL; --timeout) {
        if (timeout == 0) {
            return false;
        }
    }
    SystemCoreClockUpdate();
    return SystemCoreClock == 240000000u;
}

bool usb_board_init(void)
{
    if (!clock_init() || SysTick_Config(SystemCoreClock / 1000u) != 0) {
        return false;
    }

    gpio_cfg_t pins = {
        .speed = GPIO_SPEED_HIGH,
        .mode = GPIO_MODE_AF,
        .otype = GPIO_OTYPE_PP,
    };

#if USB_HIGH_SPEED
    rcc_ahb1_clock_enable(USB_ULPI_GPIO_CLOCKS);
    pins.pull = GPIO_PULL_NONE;

    pins.pins = USB_ULPI_D0_PIN;
    gpio_af_set(USB_ULPI_D0_PORT, USB_ULPI_D0_PIN, USB_ULPI_D0_AF);
    gpio_init(USB_ULPI_D0_PORT, &pins);

    pins.pins = USB_ULPI_D1_PIN;
    gpio_af_set(USB_ULPI_D1_PORT, USB_ULPI_D1_PIN, USB_ULPI_D1_AF);
    gpio_init(USB_ULPI_D1_PORT, &pins);

    pins.pins = USB_ULPI_D2_PIN;
    gpio_af_set(USB_ULPI_D2_PORT, USB_ULPI_D2_PIN, USB_ULPI_D2_AF);
    gpio_init(USB_ULPI_D2_PORT, &pins);

    pins.pins = USB_ULPI_D3_PIN;
    gpio_af_set(USB_ULPI_D3_PORT, USB_ULPI_D3_PIN, USB_ULPI_D3_AF);
    gpio_init(USB_ULPI_D3_PORT, &pins);

    pins.pins = USB_ULPI_D4_PIN;
    gpio_af_set(USB_ULPI_D4_PORT, USB_ULPI_D4_PIN, USB_ULPI_D4_AF);
    gpio_init(USB_ULPI_D4_PORT, &pins);

    pins.pins = USB_ULPI_D5_PIN;
    gpio_af_set(USB_ULPI_D5_PORT, USB_ULPI_D5_PIN, USB_ULPI_D5_AF);
    gpio_init(USB_ULPI_D5_PORT, &pins);

    pins.pins = USB_ULPI_D6_PIN;
    gpio_af_set(USB_ULPI_D6_PORT, USB_ULPI_D6_PIN, USB_ULPI_D6_AF);
    gpio_init(USB_ULPI_D6_PORT, &pins);

    pins.pins = USB_ULPI_D7_PIN;
    gpio_af_set(USB_ULPI_D7_PORT, USB_ULPI_D7_PIN, USB_ULPI_D7_AF);
    gpio_init(USB_ULPI_D7_PORT, &pins);

    pins.pins = USB_ULPI_CLK_PIN;
    gpio_af_set(USB_ULPI_CLK_PORT, USB_ULPI_CLK_PIN, USB_ULPI_CLK_AF);
    gpio_init(USB_ULPI_CLK_PORT, &pins);

    pins.pins = USB_ULPI_STP_PIN;
    gpio_af_set(USB_ULPI_STP_PORT, USB_ULPI_STP_PIN, USB_ULPI_STP_AF);
    gpio_init(USB_ULPI_STP_PORT, &pins);

    pins.pins = USB_ULPI_DIR_PIN;
    gpio_af_set(USB_ULPI_DIR_PORT, USB_ULPI_DIR_PIN, USB_ULPI_DIR_AF);
    gpio_init(USB_ULPI_DIR_PORT, &pins);

    pins.pins = USB_ULPI_NXT_PIN;
    gpio_af_set(USB_ULPI_NXT_PORT, USB_ULPI_NXT_PIN, USB_ULPI_NXT_AF);
    gpio_init(USB_ULPI_NXT_PORT, &pins);

    rcc_ahb1_clock_enable(RCC_AHB1_OTGHS | RCC_AHB1_OTGHSULPI);
    pins.mode = GPIO_MODE_OUTPUT;
    pins.pins = USB_ULPI_RESET_PIN;
    gpio_init(USB_ULPI_RESET_PORT, &pins);
    gpio_pin_set(USB_ULPI_RESET_PORT, USB_ULPI_RESET_PIN);
    tusb_time_delay_ms_api(10);
    gpio_pin_reset(USB_ULPI_RESET_PORT, USB_ULPI_RESET_PIN);
    tusb_time_delay_ms_api(10);
    const IRQn_Type usb_irq = OTG_HS_IRQn;
#elif USB_RHPORT == 1
    rcc_ahb1_clock_enable(RCC_AHB1_GPIOB | USB_HS_FS_AUX_GPIO_CLOCKS);
    pins.pull = GPIO_PULL_UP;

    pins.pins = USB_HS_FS_SOF_PIN;
    gpio_af_set(USB_HS_FS_SOF_PORT, USB_HS_FS_SOF_PIN, USB_HS_FS_SOF_AF);
    gpio_init(USB_HS_FS_SOF_PORT, &pins);

    pins.pins = USB_HS_FS_ID_PIN;
    gpio_af_set(USB_HS_FS_ID_PORT, USB_HS_FS_ID_PIN, USB_HS_FS_ID_AF);
    gpio_init(USB_HS_FS_ID_PORT, &pins);

    pins.pins = GPIO_PIN_14 | GPIO_PIN_15;
    gpio_af_set(GPIOB, GPIO_PIN_14 | GPIO_PIN_15, GPIO_AF12_OTG_HS_FS);
    gpio_init(GPIOB, &pins);

    pins.mode = GPIO_MODE_INPUT;
    pins.pull = GPIO_PULL_UP;
    pins.pins = USB_HS_FS_VBUS_PIN;
    gpio_init(USB_HS_FS_VBUS_PORT, &pins);
    rcc_ahb1_clock_disable(RCC_AHB1_OTGHSULPI);
    rcc_ahb1_clock_enable(RCC_AHB1_OTGHS);
    const IRQn_Type usb_irq = OTG_HS_IRQn;
#else
    rcc_ahb1_clock_enable(RCC_AHB1_GPIOA | USB_FS_AUX_GPIO_CLOCKS);
    pins.pull = GPIO_PULL_UP;

    pins.pins = USB_FS_SOF_PIN;
    gpio_af_set(USB_FS_SOF_PORT, USB_FS_SOF_PIN, USB_FS_SOF_AF);
    gpio_init(USB_FS_SOF_PORT, &pins);

    pins.pins = USB_FS_ID_PIN;
    gpio_af_set(USB_FS_ID_PORT, USB_FS_ID_PIN, USB_FS_ID_AF);
    gpio_init(USB_FS_ID_PORT, &pins);

    pins.pins = GPIO_PIN_11 | GPIO_PIN_12;
    gpio_af_set(GPIOA, GPIO_PIN_11 | GPIO_PIN_12, GPIO_AF10_OTG_FS);
    gpio_init(GPIOA, &pins);

    pins.mode = GPIO_MODE_INPUT;
    pins.pull = GPIO_PULL_UP;
    pins.pins = USB_FS_VBUS_PIN;
    gpio_init(USB_FS_VBUS_PORT, &pins);
    rcc_apb2_clock_enable(RCC_APB2_SYSCFG);
    rcc_ahb2_clock_enable(RCC_AHB2_OTGFS);
    const IRQn_Type usb_irq = OTG_FS_IRQn;
#endif

    dcd_disconnect(USB_RHPORT);
    tusb_time_delay_ms_api(20);
    NVIC_ClearPendingIRQ(usb_irq);
    NVIC_SetPriority(usb_irq, 5);
    return true;
}
