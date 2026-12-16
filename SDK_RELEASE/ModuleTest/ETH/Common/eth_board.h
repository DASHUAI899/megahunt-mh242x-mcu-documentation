#ifndef ETH_BOARD_H
#define ETH_BOARD_H

#include <stdint.h>

#define ETH_BOARD_LQFP64  64
#define ETH_BOARD_LQFP100 100
#define ETH_BOARD_LQFP144 144

#ifndef ETH_BOARD
#define ETH_BOARD ETH_BOARD_LQFP64
#endif

#if (ETH_BOARD != ETH_BOARD_LQFP64) && (ETH_BOARD != ETH_BOARD_LQFP100) && \
    (ETH_BOARD != ETH_BOARD_LQFP144)
#error Invalid ETH_BOARD selection
#endif

/* Only the LQFP144 HDK has MCU-controlled user LEDs. */
#define ETH_BOARD_HAS_USER_LEDS (ETH_BOARD == ETH_BOARD_LQFP144)

#if ETH_BOARD_HAS_USER_LEDS
#define ETH_BOARD_LED_PORT GPIOB
#define ETH_BOARD_LED1_PIN  GPIO_PIN_0
#define ETH_BOARD_LED2_PIN  GPIO_PIN_2

void ethBoardLedInit(void);
#endif

void ethBoardConfigure(void (*delay)(uint32_t));

#endif /* ETH_BOARD_H */
