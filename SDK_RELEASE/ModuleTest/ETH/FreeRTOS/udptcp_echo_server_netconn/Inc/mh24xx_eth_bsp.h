/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __mh24xx_ETH_BSP_H
#define __mh24xx_ETH_BSP_H

#ifdef __cplusplus
 extern "C" {
#endif


/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
#define PHY_ADDRESS       0x00 


/* Exported macro ------------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */

bool ETH_BSP_Config(void);
bool ethBoardPhyLinkReady(void);
void ethBoardApplyPhyLink(void);

#ifdef __cplusplus
}
#endif

#endif /* __mh24xx_ETH_BSP_H */



