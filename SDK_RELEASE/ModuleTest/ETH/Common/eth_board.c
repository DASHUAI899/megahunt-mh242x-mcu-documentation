#include "eth_board.h"
#include "mh242x_gpio.h"
#include "mh242x_rcc.h"
#include "mh242x_syscfg.h"

typedef struct {
    gpio_reg_t *port;
    uint32_t pins;
    uint8_t af;
} EthBoardPinGroup;

#if ETH_BOARD == ETH_BOARD_LQFP64
#define ETH_GPIO_CLOCKS (RCC_AHB1_GPIOA | RCC_AHB1_GPIOB | RCC_AHB1_GPIOC | RCC_AHB1_GPIOD)
#define ETH_PHY_RESET_PORT GPIOD
#define ETH_PHY_RESET_PIN  GPIO_PIN_2

static const EthBoardPinGroup ethPinGroups[] = {
    {GPIOA, GPIO_PIN_15, 19U},
    {GPIOB, GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5, 23U},
    {GPIOB, GPIO_PIN_6 | GPIO_PIN_7, 19U},
    {GPIOC, GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12, 19U},
};
#elif ETH_BOARD == ETH_BOARD_LQFP100
#define ETH_GPIO_CLOCKS (RCC_AHB1_GPIOA | RCC_AHB1_GPIOC | RCC_AHB1_GPIOH)
#define ETH_PHY_RESET_PORT GPIOC
#define ETH_PHY_RESET_PIN  GPIO_PIN_0

static const EthBoardPinGroup ethPinGroups[] = {
    {GPIOA, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4, 22U},
    {GPIOC, GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3, 22U},
    {GPIOH, GPIO_PIN_4, 22U},
};
#else
#define ETH_GPIO_CLOCKS (RCC_AHB1_GPIOB | RCC_AHB1_GPIOE | RCC_AHB1_GPIOG)
#define ETH_PHY_RESET_PORT GPIOG
#define ETH_PHY_RESET_PIN  GPIO_PIN_8

static const EthBoardPinGroup ethPinGroups[] = {
    {GPIOB, GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9, 19U},
    {GPIOE, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4, 19U},
};
#endif

void ethBoardConfigure(void (*delay)(uint32_t))
{
    gpio_cfg_t gpio;
    uint32_t i;

    rcc_ahb1_clock_enable(ETH_GPIO_CLOCKS);
    rcc_apb2_clock_enable(RCC_APB2_SYSCFG);
    syscfg_eth_media_interface_set(true);

    gpio_cfg_default(&gpio);
    gpio.mode = GPIO_MODE_AF;
    gpio.speed = GPIO_SPEED_HIGH;
    for (i = 0U; i < sizeof(ethPinGroups) / sizeof(ethPinGroups[0]); i++) {
        const EthBoardPinGroup *group = &ethPinGroups[i];

        gpio.pins = group->pins;
        gpio_af_set(group->port, group->pins, group->af);
        gpio_init(group->port, &gpio);
    }

    gpio.pins = ETH_PHY_RESET_PIN;
    gpio.mode = GPIO_MODE_OUTPUT;
    gpio_pin_reset(ETH_PHY_RESET_PORT, ETH_PHY_RESET_PIN);
    gpio_init(ETH_PHY_RESET_PORT, &gpio);

    /* Existing Delay() uses a 1 ms or 10 ms tick. Allow REF_CLK to settle before MAC reset. */
    delay(20U);
    gpio_pin_set(ETH_PHY_RESET_PORT, ETH_PHY_RESET_PIN);
    delay(20U);
}

#if ETH_BOARD_HAS_USER_LEDS
void ethBoardLedInit(void)
{
    gpio_cfg_t gpio;

    rcc_ahb1_clock_enable(RCC_AHB1_GPIOB);
    gpio_cfg_default(&gpio);
    gpio.pins = ETH_BOARD_LED1_PIN | ETH_BOARD_LED2_PIN;
    gpio.mode = GPIO_MODE_OUTPUT;
    gpio_pin_set(ETH_BOARD_LED_PORT, gpio.pins);
    gpio_init(ETH_BOARD_LED_PORT, &gpio);
}
#endif
