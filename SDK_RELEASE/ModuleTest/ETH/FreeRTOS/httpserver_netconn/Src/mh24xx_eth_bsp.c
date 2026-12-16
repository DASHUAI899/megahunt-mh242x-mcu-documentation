#include "lwip/opt.h"
#include "mh242x_eth.h"
#include "mh24xx_eth_bsp.h"
#include "eth_board.h"
#include "main.h"

#define PHY_RESTART_AUTONEGOTIATION 0x0200U

bool ETH_BSP_Config(void)
{
  eth_cfg_t ETH_InitStructure;

  ethBoardConfigure(Delay);

  /* Enable ETHERNET clock  */
  rcc_ahb1_clock_enable(RCC_AHB1_ETHMAC | RCC_AHB1_ETHMACTX |
                         RCC_AHB1_ETHMACRX);

  /* Reset ETHERNET on AHB Bus */
  eth_deinit();

  /* Software reset */
  eth_software_reset();

  /* Wait for the MAC clock and software reset completion. */
  for (uint32_t elapsed = 0; eth_software_reset_is_active(); elapsed++)
  {
    if (elapsed == 100U)
    {
      return false;
    }
    Delay(1U);
  }

  /* ETHERNET Configuration --------------------------------------------------*/
  /* Call ETH_StructInit if you don't like to configure all ETH_InitStructure parameter */
  eth_cfg_default(&ETH_InitStructure);

  /* Configure the MAC even when the cable is disconnected. */
  /*------------------------   MAC   -----------------------------------*/
  ETH_InitStructure.auto_negotiation = false;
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

  if (eth_init(&ETH_InitStructure, PHY_ADDRESS) != ETH_SUCCESS ||
      eth_phy_write(PHY_ADDRESS, PHY_BCR, PHY_AUTONEGOTIATION | PHY_RESTART_AUTONEGOTIATION) != ETH_SUCCESS)
  {
    return false;
  }

  eth_dma_it_enable(ETH_DMA_IT_NIS | ETH_DMA_IT_R);
  nvic_irq_enable(ETH_IRQn, 12, 0);
  return true;
}

bool ethBoardPhyLinkReady(void)
{
  uint16_t status;
  const uint16_t ready = PHY_LINKED_STATUS | PHY_AUTONEGO_COMPLETE;

  /* Read twice because the LAN8720A link status bit latches low. */
  (void)eth_phy_read(PHY_ADDRESS, PHY_BSR);
  status = eth_phy_read(PHY_ADDRESS, PHY_BSR);
  return status != UINT16_MAX && (status & ready) == ready;
}

void ethBoardApplyPhyLink(void)
{
  uint16_t phyStatus = eth_phy_read(PHY_ADDRESS, PHY_SR);
  uint32_t macMode = 0;

  if ((phyStatus & PHY_SPEED_STATUS) != 0U)
  {
    macMode |= ETH_SPEED_100M;
  }
  if ((phyStatus & PHY_DUPLEX_STATUS) != 0U)
  {
    macMode |= ETH_MODE_FULLDUPLEX;
  }

  eth_stop();
  MH_REG_MOD(ETH->maccr, ETH_MACCR_FES | ETH_MACCR_DM, macMode);
  _eth_delay_(ETH_REG_WRITE_DELAY);
  eth_start();
}
