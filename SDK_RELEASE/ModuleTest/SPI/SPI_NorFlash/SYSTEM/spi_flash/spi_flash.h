/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __SPI_FLASH_H
#define __SPI_FLASH_H

#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "bsp_delay.h"
#include "bsp_log.h"
#include "mh242x.h"

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/

/* M25P SPI Flash supported commands */  
#define sFLASH_CMD_WRITE          0x02  /* Write to Memory instruction */
#define sFLASH_CMD_WRSR           0x01  /* Write Status Register instruction */
#define sFLASH_CMD_WREN           0x06  /* Write enable instruction */
#define sFLASH_CMD_READ           0x03  /* Read from Memory instruction */
#define sFLASH_CMD_RDSR           0x05  /* Read Status Register instruction  */
#define sFLASH_CMD_RDID           0x9F  /* Read identification */
#define sFLASH_CMD_SE             0xD8  /* Sector Erase instruction */
#define sFLASH_CMD_BE             0xC7  /* Bulk Erase instruction */

#define sFLASH_WIP_FLAG           0x01  /* Write In Progress (WIP) flag */

#define sFLASH_DUMMY_BYTE         0xA5
#define sFLASH_SPI_PAGESIZE       0x100

//#define sFLASH_W25Q128_ID         0xEF4018
#define sFLASH_NOR_ID		0x5E4018//0x5E8018

#define BOARD_LQFP64	1
//#define BOARD_LQFP100	1

#if BOARD_LQFP64
/* M25P FLASH SPI Interface pins  */  
#define sFLASH_SPI                           SPI3
#define sFLASH_SPI_CLK                       RCC_APB1_SPI3
#define sFLASH_SPI_CLK_INIT                  RCC_APB1PeriphClockCmd

#define sFLASH_SPI_SCK_PIN                   GPIO_PIN_3
#define sFLASH_SPI_SCK_GPIO_PORT             GPIOA
#define sFLASH_SPI_SCK_GPIO_CLK              RCC_AHB1_GPIOA
#define sFLASH_SPI_SCK_SOURCE                GPIO_PIN_3
#define sFLASH_SPI_SCK_AF                    GPIO_AF23_SPI3

#define sFLASH_SPI_MISO_PIN                  GPIO_PIN_4
#define sFLASH_SPI_MISO_GPIO_PORT            GPIOA
#define sFLASH_SPI_MISO_GPIO_CLK             RCC_AHB1_GPIOA
#define sFLASH_SPI_MISO_SOURCE               GPIO_PIN_4
#define sFLASH_SPI_MISO_AF                   GPIO_AF23_SPI3

#define sFLASH_SPI_MOSI_PIN                  GPIO_PIN_0
#define sFLASH_SPI_MOSI_GPIO_PORT            GPIOB
#define sFLASH_SPI_MOSI_GPIO_CLK             RCC_AHB1_GPIOB
#define sFLASH_SPI_MOSI_SOURCE               GPIO_PIN_0
#define sFLASH_SPI_MOSI_AF                   GPIO_AF17_SPI3

#define sFLASH_CS_PIN                        GPIO_PIN_2
#define sFLASH_CS_GPIO_PORT                  GPIOA
#define sFLASH_CS_GPIO_CLK                   RCC_AHB1_GPIOA
#endif

#if BOARD_LQFP100
#define sFLASH_SPI                           SPI2
#define sFLASH_SPI_CLK                       RCC_APB1_SPI2
#define sFLASH_SPI_CLK_INIT                  RCC_APB1PeriphClockCmd

#define sFLASH_SPI_SCK_PIN                   GPIO_PIN_13
#define sFLASH_SPI_SCK_GPIO_PORT             GPIOB
#define sFLASH_SPI_SCK_GPIO_CLK              RCC_AHB1_GPIOB
#define sFLASH_SPI_SCK_SOURCE                GPIO_PIN_13
#define sFLASH_SPI_SCK_AF                    GPIO_AF5_SPI2

#define sFLASH_SPI_MISO_PIN                  GPIO_PIN_14
#define sFLASH_SPI_MISO_GPIO_PORT            GPIOB
#define sFLASH_SPI_MISO_GPIO_CLK             RCC_AHB1_GPIOB
#define sFLASH_SPI_MISO_SOURCE               GPIO_PIN_14
#define sFLASH_SPI_MISO_AF                   GPIO_AF5_SPI2

#define sFLASH_SPI_MOSI_PIN                  GPIO_PIN_15
#define sFLASH_SPI_MOSI_GPIO_PORT            GPIOB
#define sFLASH_SPI_MOSI_GPIO_CLK             RCC_AHB1_GPIOB
#define sFLASH_SPI_MOSI_SOURCE               GPIO_PIN_15
#define sFLASH_SPI_MOSI_AF                   GPIO_AF5_SPI2

#define sFLASH_CS_PIN                        GPIO_PIN_12
#define sFLASH_CS_GPIO_PORT                  GPIOB
#define sFLASH_CS_GPIO_CLK                   RCC_AHB1_GPIOB
#endif

/* Exported macro ------------------------------------------------------------*/
/* Select sFLASH: Chip Select pin low */
#define sFLASH_CS_LOW()       gpio_pin_reset(sFLASH_CS_GPIO_PORT, sFLASH_CS_PIN)
/* Deselect sFLASH: Chip Select pin high */
#define sFLASH_CS_HIGH()      gpio_pin_set(sFLASH_CS_GPIO_PORT, sFLASH_CS_PIN)   

/* Exported functions ------------------------------------------------------- */

/* High layer functions  */
void sFLASH_DeInit(void);
void sFLASH_Init(void);
void sFLASH_EraseSector(uint32_t SectorAddr);
void sFLASH_EraseBulk(void);
void sFLASH_WritePage(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite);
void sFLASH_WriteBuffer(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite);
void sFLASH_ReadBuffer(uint8_t* pBuffer, uint32_t ReadAddr, uint16_t NumByteToRead);
uint32_t sFLASH_ReadID(void);
uint32_t SPI_FLASH_ReadDeviceID(void);
void sFLASH_StartReadSequence(uint32_t ReadAddr);

/* Low layer functions */
uint8_t sFLASH_ReadByte(void);
uint8_t sFLASH_SendByte(uint8_t byte);
uint16_t sFLASH_SendHalfWord(uint16_t HalfWord);
void sFLASH_WriteEnable(void);
void sFLASH_WaitForWriteEnd(void);

#ifdef __cplusplus
}
#endif

#endif /* __SPI_FLASH_H */


