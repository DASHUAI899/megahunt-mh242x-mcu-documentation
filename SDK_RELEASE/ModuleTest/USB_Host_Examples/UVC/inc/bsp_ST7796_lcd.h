#ifndef      __BSP_ST7796_LCD_H
#define	      __BSP_ST7796_LCD_H

#include "mh242x.h"

#define      FSMC_Addr_ST7796_CMD         ( ( uint32_t ) 0x6C000000 )

#define      FSMC_Addr_ST7796_DATA        ( ( uint32_t ) 0x6C000002 )

#define      FSMC_Bank1_NORSRAMx           FSMC_BANK1_NORSRAM4

#define      ST7796_CS_CLK                RCC_AHB1_GPIOD
#define      ST7796_CS_PORT               GPIOD
#define      ST7796_CS_PIN                GPIO_PIN_7
#define		 ST7796_CS_PIN_SOURCE		  GPIO_PIN_7
#define		 ST7796_CS_PIN_GPIO_AF		  GPIO_AF18_FSMC

#define      ST7796_DC_CLK                RCC_AHB1_GPIOD
#define      ST7796_DC_PORT               GPIOD
#define      ST7796_DC_PIN                GPIO_PIN_6
#define		 ST7796_DC_PIN_SOURCE		  GPIO_PIN_6
#define		 ST7796_DC_PIN_GPIO_AF		  GPIO_AF18_FSMC

#define      ST7796_WR_CLK                RCC_AHB1_GPIOD
#define      ST7796_WR_PORT               GPIOD
#define      ST7796_WR_PIN                GPIO_PIN_5
#define		 ST7796_WR_PIN_SOURCE		  GPIO_PIN_5
#define		 ST7796_WR_PIN_GPIO_AF		  GPIO_AF18_FSMC

#define      ST7796_RD_CLK                RCC_AHB1_GPIOD
#define      ST7796_RD_PORT               GPIOD
#define      ST7796_RD_PIN                GPIO_PIN_4
#define		 ST7796_RD_PIN_SOURCE		  GPIO_PIN_4
#define		 ST7796_RD_PIN_GPIO_AF		  GPIO_AF12_FSMC

#define      ST7796_RST_CLK               RCC_AHB1_GPIOD
#define      ST7796_RST_PORT              GPIOD
#define      ST7796_RST_PIN               GPIO_PIN_14
#define		 ST7796_RST_PIN_SOURCE		  GPIO_PIN_14

#define      ST7796_BK_CLK                RCC_AHB1_GPIOH
#define      ST7796_BK_PORT               GPIOH
#define      ST7796_BK_PIN                GPIO_PIN_2
#define		 ST7796_BK_PIN_SOURCE		  GPIO_PIN_2

#define      ST7796_D0_CLK                RCC_AHB1_GPIOD
#define      ST7796_D0_PORT               GPIOD
#define      ST7796_D0_PIN                GPIO_PIN_3
#define		 ST7796_D0_PIN_SOURCE		  GPIO_PIN_3
#define		 ST7796_D0_PIN_GPIO_AF		  GPIO_AF18_FSMC

#define      ST7796_D1_CLK                RCC_AHB1_GPIOD
#define      ST7796_D1_PORT               GPIOD
#define      ST7796_D1_PIN                GPIO_PIN_2
#define		 ST7796_D1_PIN_SOURCE		  GPIO_PIN_2
#define		 ST7796_D1_PIN_GPIO_AF		  GPIO_AF18_FSMC

#define      ST7796_D2_CLK                RCC_AHB1_GPIOD
#define      ST7796_D2_PORT               GPIOD
#define      ST7796_D2_PIN                GPIO_PIN_1
#define		 ST7796_D2_PIN_SOURCE		  GPIO_PIN_1
#define		 ST7796_D2_PIN_GPIO_AF		  GPIO_AF18_FSMC

#define      ST7796_D3_CLK                RCC_AHB1_GPIOD
#define      ST7796_D3_PORT               GPIOD
#define      ST7796_D3_PIN                GPIO_PIN_0
#define		 ST7796_D3_PIN_SOURCE		  GPIO_PIN_0
#define		 ST7796_D3_PIN_GPIO_AF		  GPIO_AF18_FSMC

#define      ST7796_D4_CLK                RCC_AHB1_GPIOC
#define      ST7796_D4_PORT               GPIOC
#define      ST7796_D4_PIN                GPIO_PIN_12
#define		 ST7796_D4_PIN_SOURCE		  GPIO_PIN_12
#define		 ST7796_D4_PIN_GPIO_AF		  GPIO_AF18_FSMC

#define      ST7796_D5_CLK                RCC_AHB1_GPIOC
#define      ST7796_D5_PORT               GPIOC
#define      ST7796_D5_PIN                GPIO_PIN_11
#define		 ST7796_D5_PIN_SOURCE		  GPIO_PIN_11
#define		 ST7796_D5_PIN_GPIO_AF		  GPIO_AF18_FSMC

#define      ST7796_D6_CLK                RCC_AHB1_GPIOC
#define      ST7796_D6_PORT               GPIOC
#define      ST7796_D6_PIN                GPIO_PIN_10
#define		 ST7796_D6_PIN_SOURCE		  GPIO_PIN_10
#define		 ST7796_D6_PIN_GPIO_AF		  GPIO_AF18_FSMC

#define      ST7796_D7_CLK                RCC_AHB1_GPIOA
#define      ST7796_D7_PORT               GPIOA
#define      ST7796_D7_PIN                GPIO_PIN_15
#define		 ST7796_D7_PIN_SOURCE		  GPIO_PIN_15
#define		 ST7796_D7_PIN_GPIO_AF		  GPIO_AF18_FSMC

#define      ST7796_D8_CLK                RCC_AHB1_GPIOE
#define      ST7796_D8_PORT               GPIOE
#define      ST7796_D8_PIN                GPIO_PIN_11
#define		 ST7796_D8_PIN_SOURCE		  GPIO_PIN_11
#define		 ST7796_D8_PIN_GPIO_AF		  GPIO_AF12_FSMC

#define      ST7796_D9_CLK                RCC_AHB1_GPIOE
#define      ST7796_D9_PORT               GPIOE
#define      ST7796_D9_PIN                GPIO_PIN_12
#define		 ST7796_D9_PIN_SOURCE		  GPIO_PIN_12
#define		 ST7796_D9_PIN_GPIO_AF		  GPIO_AF12_FSMC

#define      ST7796_D10_CLK               RCC_AHB1_GPIOE
#define      ST7796_D10_PORT              GPIOE
#define      ST7796_D10_PIN               GPIO_PIN_13
#define		 ST7796_D10_PIN_SOURCE		  GPIO_PIN_13
#define		 ST7796_D10_PIN_GPIO_AF		  GPIO_AF12_FSMC

#define      ST7796_D11_CLK               RCC_AHB1_GPIOE
#define      ST7796_D11_PORT              GPIOE
#define      ST7796_D11_PIN               GPIO_PIN_14
#define		 ST7796_D11_PIN_SOURCE		  GPIO_PIN_14
#define		 ST7796_D11_PIN_GPIO_AF		  GPIO_AF12_FSMC

#define      ST7796_D12_CLK               RCC_AHB1_GPIOE
#define      ST7796_D12_PORT              GPIOE
#define      ST7796_D12_PIN               GPIO_PIN_15
#define		 ST7796_D12_PIN_SOURCE		  GPIO_PIN_15
#define		 ST7796_D12_PIN_GPIO_AF		  GPIO_AF12_FSMC

#define      ST7796_D13_CLK               RCC_AHB1_GPIOD
#define      ST7796_D13_PORT              GPIOD
#define      ST7796_D13_PIN               GPIO_PIN_8
#define		 ST7796_D13_PIN_SOURCE		  GPIO_PIN_8
#define		 ST7796_D13_PIN_GPIO_AF		  GPIO_AF12_FSMC

#define      ST7796_D14_CLK               RCC_AHB1_GPIOD
#define      ST7796_D14_PORT              GPIOD
#define      ST7796_D14_PIN               GPIO_PIN_9
#define		 ST7796_D14_PIN_SOURCE		  GPIO_PIN_9
#define		 ST7796_D14_PIN_GPIO_AF		  GPIO_AF12_FSMC

#define      ST7796_D15_CLK               RCC_AHB1_GPIOD
#define      ST7796_D15_PORT              GPIOD
#define      ST7796_D15_PIN               GPIO_PIN_10
#define		 ST7796_D15_PIN_SOURCE		  GPIO_PIN_10
#define		 ST7796_D15_PIN_GPIO_AF		  GPIO_AF12_FSMC

#define 			ST7796_LESS_PIXEL	  								320
#define 			ST7796_MORE_PIXEL	 								480

#define      WHITE		 		           0xFFFF
#define      BLACK                         0x0000
#define      GREY                          0xF7DE
#define      BLUE                          0x001F
#define      BLUE2                         0x051F
#define      RED                           0xF800
#define      MAGENTA                       0xF81F
#define      GREEN                         0x07E0
#define      CYAN                          0x7FFF
#define      YELLOW                        0xFFE0
#define      BRED                          0xF81F
#define      GRED                          0xFFE0
#define      GBLUE                         0x07FF

#define      CMD_SetCoordinateX		 		    0x2A
#define      CMD_SetCoordinateY		 		    0x2B
#define      CMD_SetPixel		 		        0x2C

void ST7796_Write_Cmd(uint16_t command);
void ST7796_Write_Data(uint16_t data);
void ST7796_Init(void);
void ST7796_NativeScan(void);
void ST7796_BackLed_Control(FunctionalState state);
void ST7796_Rst(void);
void ST7796_OpenWindow(uint16_t x, uint16_t y, uint16_t width, uint16_t height);
void ST7796_FillColor(uint32_t count, uint16_t color);
void ST7796_Clear(uint16_t x, uint16_t y, uint16_t width, uint16_t height);
void LCD_SetBackColor(uint16_t color);

#endif
