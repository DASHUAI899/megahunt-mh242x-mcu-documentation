/* Includes ------------------------------------------------------------------*/
#include "lwip/opt.h"
#include "mh242x_eth.h"
#include "mh24xx_eth_bsp.h"
#include "eth_board.h"
#include "main.h"
#include "lwip/netif.h"
#include "netconf.h"
#include "lwip/dhcp.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
eth_cfg_t ETH_InitStructure;
__IO uint32_t  EthStatus = 0;
__IO uint8_t EthLinkStatus = 0;

/* Private function prototypes -----------------------------------------------*/
static void ETH_MACDMA_Config(void);

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  ETH_BSP_Config
  * @param  None
  * @retval None
  */
void ETH_BSP_Config(void)
{
  rcc_clocks_t RCC_Clocks;
	uint32_t reg_val = 0;

  /***************************************************************************
    NOTE: 
         When using Systick to manage the delay in Ethernet driver, the Systick
         must be configured before Ethernet initialization and, the interrupt 
         priority should be the highest one.
  *****************************************************************************/

  /* Configure Systick clock source as HCLK */
  systick_clock_source_set(SYSTICK_CLK_HCLK);

  /* SystTick configuration: an interrupt every 10ms */
  rcc_clocks_get(&RCC_Clocks);
	
  SysTick_Config(RCC_Clocks.hclk / 100);

  /* Set Systick interrupt priority to 0*/
  NVIC_SetPriority (SysTick_IRQn, 0);

  /* Configure the GPIO ports for ethernet pins */
  ethBoardConfigure(Delay);

  /* Configure the Ethernet MAC/DMA */
  ETH_MACDMA_Config();
	
	printf("\nPHY state: \n");		

	reg_val = eth_phy_read(PHY_ADDRESS, PHY_BSR);
	if(reg_val & PHY_LINKED_STATUS) {
		EthStatus |= ETH_LINK_FLAG;
		printf("\tLink status is up\n");	
		
		reg_val = eth_phy_read(PHY_ADDRESS, PHY_BSR);
		if(reg_val & PHY_AUTONEGO_COMPLETE_STATUS) {
			printf("\tAuto negotation si done\n");		
		}
		else {
			printf("\tAuto negotation si not done\n");		
		}
		
		reg_val = eth_phy_read(PHY_ADDRESS, PHY_SR);
		if(reg_val & PHY_SPEED_STATUS) {
			printf("\tSpeed is 100MBase\n");		
		}
		else {
			printf("\tSpeed is 10MBase\n");		
		}
		if(reg_val & PHY_DUPLEX_STATUS) {
			printf("\tMode is Full_duplex\n");		
		}
		else {
			printf("\tMode is Half_duplex\n");		
		}	
		
	}
	else {
		EthStatus &= ~ETH_LINK_FLAG;
		printf("\tLink status is down\n");		
	}
	
}

/**
  * @brief  Configures the Ethernet Interface
  * @param  None
  * @retval None
  */
static void ETH_MACDMA_Config(void)
{
  /* Enable ETHERNET clock  */
  rcc_ahb1_clock_enable(RCC_AHB1_ETHMAC | RCC_AHB1_ETHMACTX |
                        RCC_AHB1_ETHMACRX);

  /* Reset ETHERNET on AHB Bus */
  eth_deinit();

  /* Software reset */
  eth_software_reset();

  /* Wait for software reset */
  while (eth_software_reset_is_active());

  /* ETHERNET Configuration --------------------------------------------------*/
  /* Call ETH_StructInit if you don't like to configure all ETH_InitStructure parameter */
  eth_cfg_default(&ETH_InitStructure);

  /* Fill ETH_InitStructure parametrs */
  /*------------------------   MAC   -----------------------------------*/
  ETH_InitStructure.auto_negotiation = true;
  ETH_InitStructure.speed = ETH_SPEED_100M;
  ETH_InitStructure.duplex_mode = ETH_MODE_FULLDUPLEX;

  ETH_InitStructure.loopback = false;
  ETH_InitStructure.retry_transmission = false;
  ETH_InitStructure.auto_pad_crc_strip = false;

  ETH_InitStructure.broadcast_frames = true;
  ETH_InitStructure.promiscuous_mode = false;
  ETH_InitStructure.multicast_frames_filter = ETH_MULTICAST_FILTER_PERFECT;
  ETH_InitStructure.unicast_frames_filter = ETH_UNICAST_FILTER_PERFECT;
#ifdef CHECKSUM_BY_HARDWARE
  ETH_InitStructure.checksum_offload = true;
#endif

  /*------------------------   DMA   -----------------------------------*/  
  
  /* When we use the Checksum offload feature, we need to enable the Store and Forward mode: 
  the store and forward guarantee that a whole frame is stored in the FIFO, so the MAC can insert/verify the checksum, 
  if the checksum is OK the DMA can handle the frame otherwise the frame is dropped */
  ETH_InitStructure.drop_tcpip_checksum_err = true; 
  ETH_InitStructure.rx_store_forward = true;
  ETH_InitStructure.tx_store_forward = true;

  ETH_InitStructure.forward_error_frames = false;
  ETH_InitStructure.forward_undersized_frames = false;
  ETH_InitStructure.second_frame_operate = true;
  ETH_InitStructure.address_aligned_beats = true;
  ETH_InitStructure.fixed_burst = true;
  ETH_InitStructure.rx_dma_burst_len = ETH_DMABMR_RDP_32BEAT;
  ETH_InitStructure.tx_dma_burst_len = ETH_DMABMR_PBL_32BEAT;
  ETH_InitStructure.dma_arbitration = ETH_DMABMR_RTPR_2_1;

  /* Configure Ethernet */
  EthStatus = eth_init(&ETH_InitStructure, PHY_ADDRESS);
}
