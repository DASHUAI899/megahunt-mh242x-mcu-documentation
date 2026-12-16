/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __BOARD_H
#define __BOARD_H

#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "mh242x.h"
   
/** @addtogroup Utilities
  * @{
  */

/** @addtogroup Board
  * @{
  */
      
/** @addtogroup Board_LOW_LEVEL
  * @{
  */ 

/** @defgroup Board_LOW_LEVEL_Exported_Types
  * @{
  */
typedef enum 
{
  LED1 = 0,
  LED2 = 1,
  LED3 = 2,
  LED4 = 3
} Led_TypeDef;

typedef enum 
{  
  BUTTON_WAKEUP = 0,
  BUTTON_TAMPER = 1,
  BUTTON_KEY = 2,
  BUTTON_RIGHT = 3,
  BUTTON_LEFT = 4,
  BUTTON_UP = 5,
  BUTTON_DOWN = 6,
  BUTTON_SEL = 7
} Button_TypeDef;

typedef enum 
{  
  BUTTON_MODE_GPIO = 0,
  BUTTON_MODE_EXTI = 1
} ButtonMode_TypeDef;

typedef enum 
{ 
  JOY_NONE = 0,
  JOY_SEL = 1,
  JOY_DOWN = 2,
  JOY_LEFT = 3,
  JOY_RIGHT = 4,
  JOY_UP = 5
} JOYState_TypeDef
;

typedef enum 
{
  COM1 = 0,
  COM2 = 1
} COM_TypeDef;
/** @defgroup Board_LOW_LEVEL_Exported_Constants
  * @{
  */ 

/** 
  * @brief  Define for Board board  
  */ 
#if !defined (USE_Board)
 #define USE_Board
#endif

/** @addtogroup Board_LOW_LEVEL_LED
  * @{
  */
#define LEDn                             4

#define LED1_PIN                         GPIO_PIN_6
#define LED1_GPIO_PORT                   GPIOG
#define LED1_GPIO_CLK                    RCC_AHB1_GPIOG  
  
#define LED2_PIN                         GPIO_PIN_8
#define LED2_GPIO_PORT                   GPIOG
#define LED2_GPIO_CLK                    RCC_AHB1_GPIOG  
  
#define LED3_PIN                         GPIO_PIN_9
#define LED3_GPIO_PORT                   GPIOD
#define LED3_GPIO_CLK                    RCC_AHB1_GPIOD  
  
#define LED4_PIN                         GPIO_PIN_7
#define LED4_GPIO_PORT                   GPIOC
#define LED4_GPIO_CLK                    RCC_AHB1_GPIOC

/** @addtogroup Board_LOW_LEVEL_BUTTON
  * @{
  */  
#define BUTTONn                          3 /*!< Joystick pins are connected to 
                                                an IO Expander (accessible through 
                                                I2C1 interface) */

/**
 * @brief Wakeup push-button
 */
#define WAKEUP_BUTTON_PIN                GPIO_PIN_0
#define WAKEUP_BUTTON_GPIO_PORT          GPIOA
#define WAKEUP_BUTTON_GPIO_CLK           RCC_AHB1_GPIOA
#define WAKEUP_BUTTON_EXTI_LINE          EXTI_LINE_0
#define WAKEUP_BUTTON_EXTI_PORT_SOURCE   SYSCFG_EXTI_PORT_A
#define WAKEUP_BUTTON_EXTI_PIN_SOURCE    0U
#define WAKEUP_BUTTON_EXTI_IRQn          EXTI0_IRQn 

/**
 * @brief Tamper push-button
 */
#define TAMPER_BUTTON_PIN                GPIO_PIN_13
#define TAMPER_BUTTON_GPIO_PORT          GPIOC
#define TAMPER_BUTTON_GPIO_CLK           RCC_AHB1_GPIOC
#define TAMPER_BUTTON_EXTI_LINE          EXTI_LINE_13
#define TAMPER_BUTTON_EXTI_PORT_SOURCE   SYSCFG_EXTI_PORT_C
#define TAMPER_BUTTON_EXTI_PIN_SOURCE    13U
#define TAMPER_BUTTON_EXTI_IRQn          EXTI15_10_IRQn 

/**
 * @brief Key push-button
 */
#define KEY_BUTTON_PIN                   GPIO_PIN_15
#define KEY_BUTTON_GPIO_PORT             GPIOG
#define KEY_BUTTON_GPIO_CLK              RCC_AHB1_GPIOG
#define KEY_BUTTON_EXTI_LINE             EXTI_LINE_15
#define KEY_BUTTON_EXTI_PORT_SOURCE      SYSCFG_EXTI_PORT_G
#define KEY_BUTTON_EXTI_PIN_SOURCE       15U
#define KEY_BUTTON_EXTI_IRQn             EXTI15_10_IRQn
/** @addtogroup Board_LOW_LEVEL_COM
  * @{
  */
#define COMn                             1

/**
 * @brief Definition for COM port1, connected to USART3
 */ 
#define EVAL_COM1                        USART1
#define EVAL_COM1_CLK                    RCC_APB1_USART2
#define EVAL_COM1_TX_PIN                 GPIO_PIN_9
#define EVAL_COM1_TX_GPIO_PORT           GPIOA
#define EVAL_COM1_TX_GPIO_CLK            RCC_AHB1_GPIOA
#define EVAL_COM1_TX_SOURCE              GPIO_PIN_10
#define EVAL_COM1_TX_AF                  GPIO_AF7_USART1
#define EVAL_COM1_RX_PIN                 GPIO_PIN_10
#define EVAL_COM1_RX_GPIO_PORT           GPIOA
#define EVAL_COM1_RX_GPIO_CLK            RCC_AHB1_GPIOA
#define EVAL_COM1_RX_SOURCE              GPIO_PIN_11
#define EVAL_COM1_RX_AF                  GPIO_AF7_USART1
#define EVAL_COM1_IRQn                   USART1_IRQn

/** @addtogroup Board_LOW_LEVEL_SD_FLASH
  * @{
  */ 
/**
  * @brief  SD FLASH SDIO Interface
  */
#define SD_DETECT_PIN                    GPIO_PIN_13                 /* PH.13 */
#define SD_DETECT_GPIO_PORT              GPIOH                       /* GPIOH */
#define SD_DETECT_GPIO_CLK               RCC_AHB1_GPIOH
   
#define SDIO_FIFO_ADDRESS                ((uint32_t)0x40012C80)
/** 
  * @brief  SDIO Intialization Frequency (400KHz max)
  */
#define SDIO_INIT_CLK_DIV                ((uint8_t)0xFF)
/** 
  * @brief  SDIO Data Transfer Frequency (25MHz max) 
  */
#define SDIO_TRANSFER_CLK_DIV            ((uint8_t)0x2) 

#define SD_SDIO_DMA                   DMA2
#define SD_SDIO_DMA_CLK               RCC_AHB1_DMA2
 
#define SD_SDIO_DMA_STREAM3	          3
//#define SD_SDIO_DMA_STREAM6           6

#ifdef SD_SDIO_DMA_STREAM3
 #define SD_SDIO_DMA_STREAM            DMA2_Stream3
 #define SD_SDIO_DMA_CHANNEL           4U
 #define SD_SDIO_DMA_FLAG_FEIF         DMA_FLAG_FE
 #define SD_SDIO_DMA_FLAG_DMEIF        DMA_FLAG_DME
 #define SD_SDIO_DMA_FLAG_TEIF         DMA_FLAG_TE
 #define SD_SDIO_DMA_FLAG_HTIF         DMA_FLAG_HT
 #define SD_SDIO_DMA_FLAG_TCIF         DMA_FLAG_TC 
 #define SD_SDIO_DMA_IRQn              DMA2_Stream3_IRQn
 #define SD_SDIO_DMA_IRQHANDLER        DMA2_Stream3_IRQHandler 
#elif defined SD_SDIO_DMA_STREAM6
 #define SD_SDIO_DMA_STREAM            DMA2_Stream6
 #define SD_SDIO_DMA_CHANNEL           4U
 #define SD_SDIO_DMA_FLAG_FEIF         DMA_FLAG_FE
 #define SD_SDIO_DMA_FLAG_DMEIF        DMA_FLAG_DME
 #define SD_SDIO_DMA_FLAG_TEIF         DMA_FLAG_TE
 #define SD_SDIO_DMA_FLAG_HTIF         DMA_FLAG_HT
 #define SD_SDIO_DMA_FLAG_TCIF         DMA_FLAG_TC 
 #define SD_SDIO_DMA_IRQn              DMA2_Stream6_IRQn
 #define SD_SDIO_DMA_IRQHANDLER        DMA2_Stream6_IRQHandler
#endif /* SD_SDIO_DMA_STREAM3 */

/** @defgroup Board_LOW_LEVEL_Exported_Macros
  * @{
  */  
/** @defgroup Board_LOW_LEVEL_Exported_Functions
  * @{
  */
void SD_LowLevel_DeInit(void);
void SD_LowLevel_Init(void); 
void SD_LowLevel_DMA_TxConfig(uint32_t *BufferSRC, uint32_t BufferSize);
void SD_LowLevel_DMA_RxConfig(uint32_t *BufferDST, uint32_t BufferSize);
#ifdef __cplusplus
}
#endif

#endif /* __Board_H */
