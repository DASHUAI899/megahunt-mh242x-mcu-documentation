/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MH24XX_ETH_BSP_H
#define __MH24XX_ETH_BSP_H

#ifdef __cplusplus
 extern "C" {
#endif

#include "netif.h"

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
#define PHY_ADDRESS       ((uint16_t) 0x00) /* Relative to your Board */

/* Ethernet Flags for EthStatus variable */   
#define ETH_INIT_FLAG           0x01 /* Ethernet Init Flag */
#define ETH_LINK_FLAG           0x10 /* Ethernet Link Flag */

/* Exported macro ------------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */
void  ETH_BSP_Config(void);

#ifdef __cplusplus
}
#endif

#endif /* __MH24xx_ETH_BSP_H */






