#ifndef USB_BSP_H
#define USB_BSP_H

#include <stdbool.h>

/* 0: PHY reset PF10, 1: PHY reset PE5. Each muxed IO defines PORT, PIN, and AF. */
#ifndef BOARD_USB_ULPI_PINMAP
#define BOARD_USB_ULPI_PINMAP 1
#endif

#if BOARD_USB_ULPI_PINMAP == 0
#define USB_ULPI_GPIO_CLOCKS (RCC_AHB1_GPIOB | RCC_AHB1_GPIOC | RCC_AHB1_GPIOE | RCC_AHB1_GPIOF | RCC_AHB1_GPIOH)
#define USB_ULPI_D0_PORT         GPIOH
#define USB_ULPI_D0_PIN          GPIO_PIN_4
#define USB_ULPI_D0_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D1_PORT         GPIOC
#define USB_ULPI_D1_PIN          GPIO_PIN_3
#define USB_ULPI_D1_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D2_PORT         GPIOC
#define USB_ULPI_D2_PIN          GPIO_PIN_2
#define USB_ULPI_D2_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D3_PORT         GPIOC
#define USB_ULPI_D3_PIN          GPIO_PIN_1
#define USB_ULPI_D3_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D4_PORT         GPIOC
#define USB_ULPI_D4_PIN          GPIO_PIN_0
#define USB_ULPI_D4_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D5_PORT         GPIOB
#define USB_ULPI_D5_PIN          GPIO_PIN_8
#define USB_ULPI_D5_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D6_PORT         GPIOB
#define USB_ULPI_D6_PIN          GPIO_PIN_9
#define USB_ULPI_D6_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D7_PORT         GPIOE
#define USB_ULPI_D7_PIN          GPIO_PIN_0
#define USB_ULPI_D7_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_CLK_PORT        GPIOE
#define USB_ULPI_CLK_PIN         GPIO_PIN_1
#define USB_ULPI_CLK_AF          GPIO_AF18_OTG_HS
#define USB_ULPI_STP_PORT        GPIOE
#define USB_ULPI_STP_PIN         GPIO_PIN_2
#define USB_ULPI_STP_AF          GPIO_AF18_OTG_HS
#define USB_ULPI_DIR_PORT        GPIOE
#define USB_ULPI_DIR_PIN         GPIO_PIN_3
#define USB_ULPI_DIR_AF          GPIO_AF18_OTG_HS
#define USB_ULPI_NXT_PORT        GPIOE
#define USB_ULPI_NXT_PIN         GPIO_PIN_4
#define USB_ULPI_NXT_AF          GPIO_AF18_OTG_HS
#define USB_ULPI_RESET_PORT      GPIOF
#define USB_ULPI_RESET_PIN       GPIO_PIN_10
#elif BOARD_USB_ULPI_PINMAP == 1
#define USB_ULPI_GPIO_CLOCKS (RCC_AHB1_GPIOB | RCC_AHB1_GPIOE)
#define USB_ULPI_D0_PORT         GPIOB
#define USB_ULPI_D0_PIN          GPIO_PIN_3
#define USB_ULPI_D0_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D1_PORT         GPIOB
#define USB_ULPI_D1_PIN          GPIO_PIN_4
#define USB_ULPI_D1_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D2_PORT         GPIOB
#define USB_ULPI_D2_PIN          GPIO_PIN_5
#define USB_ULPI_D2_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D3_PORT         GPIOB
#define USB_ULPI_D3_PIN          GPIO_PIN_6
#define USB_ULPI_D3_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D4_PORT         GPIOB
#define USB_ULPI_D4_PIN          GPIO_PIN_7
#define USB_ULPI_D4_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D5_PORT         GPIOB
#define USB_ULPI_D5_PIN          GPIO_PIN_8
#define USB_ULPI_D5_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D6_PORT         GPIOB
#define USB_ULPI_D6_PIN          GPIO_PIN_9
#define USB_ULPI_D6_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_D7_PORT         GPIOE
#define USB_ULPI_D7_PIN          GPIO_PIN_0
#define USB_ULPI_D7_AF           GPIO_AF18_OTG_HS
#define USB_ULPI_CLK_PORT        GPIOE
#define USB_ULPI_CLK_PIN         GPIO_PIN_1
#define USB_ULPI_CLK_AF          GPIO_AF18_OTG_HS
#define USB_ULPI_STP_PORT        GPIOE
#define USB_ULPI_STP_PIN         GPIO_PIN_2
#define USB_ULPI_STP_AF          GPIO_AF18_OTG_HS
#define USB_ULPI_DIR_PORT        GPIOE
#define USB_ULPI_DIR_PIN         GPIO_PIN_3
#define USB_ULPI_DIR_AF          GPIO_AF18_OTG_HS
#define USB_ULPI_NXT_PORT        GPIOE
#define USB_ULPI_NXT_PIN         GPIO_PIN_4
#define USB_ULPI_NXT_AF          GPIO_AF18_OTG_HS
#define USB_ULPI_RESET_PORT      GPIOE
#define USB_ULPI_RESET_PIN       GPIO_PIN_5
#else
#error BOARD_USB_ULPI_PINMAP must be 0 or 1
#endif

#define USB_FS_AUX_GPIO_CLOCKS RCC_AHB1_GPIOA
#define USB_FS_SOF_PORT          GPIOA
#define USB_FS_SOF_PIN           GPIO_PIN_8
#define USB_FS_SOF_AF            GPIO_AF10_OTG_FS
#define USB_FS_ID_PORT           GPIOA
#define USB_FS_ID_PIN            GPIO_PIN_10
#define USB_FS_ID_AF             GPIO_AF10_OTG_FS
#define USB_FS_VBUS_PORT         GPIOA
#define USB_FS_VBUS_PIN          GPIO_PIN_9

#define USB_HS_FS_AUX_GPIO_CLOCKS (RCC_AHB1_GPIOA | RCC_AHB1_GPIOB)
#define USB_HS_FS_SOF_PORT          GPIOA
#define USB_HS_FS_SOF_PIN           GPIO_PIN_4
#define USB_HS_FS_SOF_AF            GPIO_AF12_OTG_HS_FS
#define USB_HS_FS_ID_PORT           GPIOB
#define USB_HS_FS_ID_PIN            GPIO_PIN_12
#define USB_HS_FS_ID_AF             GPIO_AF12_OTG_HS_FS
#define USB_HS_FS_VBUS_PORT         GPIOB
#define USB_HS_FS_VBUS_PIN          GPIO_PIN_13

bool usb_board_init(void);
void usb_board_tick(void);

#endif
