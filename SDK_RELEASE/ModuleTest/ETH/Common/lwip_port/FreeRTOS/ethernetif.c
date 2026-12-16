/*
* Copyright (c) 2001-2004 Swedish Institute of Computer Science.
* All rights reserved.
*
* Redistribution and use in source and binary forms, with or without modification,
* are permitted provided that the following conditions are met:
*
* 1. Redistributions of source code must retain the above copyright notice,
*    this list of conditions and the following disclaimer.
* 2. Redistributions in binary form must reproduce the above copyright notice,
*    this list of conditions and the following disclaimer in the documentation
*    and/or other materials provided with the distribution.
* 3. The name of the author may not be used to endorse or promote products
*    derived from this software without specific prior written permission.
*
* THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED
* WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
* MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
* SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
* EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT
* OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
* INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
* CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
* IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
* OF SUCH DAMAGE.
*
* This file is part of the lwIP TCP/IP stack.
*
* Author: Adam Dunkels <adam@sics.se>
*
*/

#include "lwip/opt.h"
#include "lwip/etharp.h"
#include "lwip/pbuf.h"
#include "lwip/prot/ethernet.h"
#include "lwip/sys.h"
#include "ethernetif.h"
#include "main.h"
#include "mh242x_eth.h"

#include <string.h>

#define ETH_RX_STACK_WORDS 350
#define ETH_RX_THREAD_PRIO (TCPIP_THREAD_PRIO - 1)

/* Descriptors and frame buffers must be in DMA-accessible system SRAM. */
#if defined(__CC_ARM)
#define ETH_ALIGN4 __align(4)
#elif defined(__GNUC__)
#define ETH_ALIGN4 __attribute__((aligned(4)))
#else
#define ETH_ALIGN4
#endif

ETH_ALIGN4 static eth_dma_desc_t rxDesc[ETH_RXBUFNB];
ETH_ALIGN4 static eth_dma_desc_t txDesc[ETH_TXBUFNB];
ETH_ALIGN4 static uint8_t rxBuffer[ETH_RXBUFNB][ETH_RX_BUF_SIZE];
ETH_ALIGN4 static uint8_t txBuffer[ETH_TXBUFNB][ETH_TX_BUF_SIZE];

static sys_sem_t rxSemaphore;

static err_t lowLevelOutput(struct netif *netif, struct pbuf *packet)
{
    __IO eth_dma_desc_t *desc = g_eth_dma_tx_desc;
    uint16_t length = packet->tot_len;

    LWIP_UNUSED_ARG(netif);
    if (length > ETH_TX_BUF_SIZE) {
        return ERR_BUF;
    }
    if ((desc->status & ETH_DMATXDESC_OWN) != 0U) {
        return ERR_MEM;
    }
    if (pbuf_copy_partial(packet, (void *)desc->buf1_addr, length, 0) != length) {
        return ERR_BUF;
    }

    __DMB();
    return eth_tx_desc_prepare(length) == ETH_SUCCESS ? ERR_OK : ERR_IF;
}

/* Return true for a complete frame even when its packet has to be dropped. */
static bool lowLevelInput(struct pbuf **packet)
{
    eth_frame_t frame = eth_rx_frame_it_get();
    uint32_t segments = g_eth_rx_frame_info.seg_count;
    __IO eth_dma_desc_t *desc;
    uint32_t i;

    *packet = NULL;
    if (frame.descriptor == NULL) {
        return false;
    }

    if (frame.length >= SIZEOF_ETH_HDR && frame.length <= segments * ETH_RX_BUF_SIZE &&
        frame.length <= UINT16_MAX && g_eth_rx_frame_info.ls_rx_desc != NULL &&
        (g_eth_rx_frame_info.ls_rx_desc->status & ETH_DMARXDESC_ES) == 0U) {
        *packet = pbuf_alloc(PBUF_RAW, (uint16_t)frame.length, PBUF_POOL);
        if (*packet != NULL) {
            uint16_t offset = 0;
            uint16_t remaining = (uint16_t)frame.length;

            desc = frame.descriptor;
            for (i = 0; i < segments && remaining > 0; i++) {
                uint16_t bytes = (remaining > ETH_RX_BUF_SIZE) ? ETH_RX_BUF_SIZE : remaining;

                if (pbuf_take_at(*packet, (const void *)desc->buf1_addr, bytes, offset) != ERR_OK) {
                    pbuf_free(*packet);
                    *packet = NULL;
                    break;
                }
                offset += bytes;
                remaining -= bytes;
                desc = (eth_dma_desc_t *)desc->buf2_next_desc_addr;
            }
        }
    }

    desc = frame.descriptor;
    __DMB();
    for (i = 0; i < segments; i++) {
        desc->status = ETH_DMARXDESC_OWN;
        desc = (eth_dma_desc_t *)desc->buf2_next_desc_addr;
    }
    g_eth_rx_frame_info.seg_count = 0;
    if ((ETH->dmasr & ETH_DMASR_RBUS) != 0U) {
        ETH->dmasr = ETH_DMASR_RBUS;
        ETH->dmarpdr = 0;
    }
    return true;
}

static void ethernetRxTask(void *arg)
{
    struct netif *netif = arg;
    struct pbuf *packet;

    for (;;) {
        sys_sem_wait(&rxSemaphore);
        while (lowLevelInput(&packet)) {
            if (packet != NULL && netif->input(packet, netif) != ERR_OK) {
                pbuf_free(packet);
            }
        }
    }
}

void ethernetif_rx_notify_from_isr(void)
{
    portBASE_TYPE wake = pdFALSE;

    if (rxSemaphore != NULL) {
        xSemaphoreGiveFromISR(rxSemaphore, &wake);
        portEND_SWITCHING_ISR(wake);
    }
}

err_t ethernetif_init(struct netif *netif)
{
    static const uint8_t mac[] = {MAC_ADDR0, MAC_ADDR1, MAC_ADDR2,
                                  MAC_ADDR3, MAC_ADDR4, MAC_ADDR5};
    uint32_t i;
    err_t err;

    err = sys_sem_new(&rxSemaphore, 0);
    if (err != ERR_OK) {
        return err;
    }

    netif->name[0] = 'm';
    netif->name[1] = 'h';
#if LWIP_NETIF_HOSTNAME
    netif->hostname = "lwip";
#endif
    netif->output = etharp_output;
    netif->linkoutput = lowLevelOutput;
    netif->hwaddr_len = ETH_HWADDR_LEN;
    memcpy(netif->hwaddr, mac, sizeof(mac));
    netif->mtu = 1500;
    netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_ETHERNET;

    eth_mac_addr_set(ETH_MAC_ADDR0, netif->hwaddr);
    eth_dma_tx_desc_chain_init(txDesc, &txBuffer[0][0], ETH_TXBUFNB);
    eth_dma_rx_desc_chain_init(rxDesc, &rxBuffer[0][0], ETH_RXBUFNB);
    for (i = 0; i < ETH_RXBUFNB; i++) {
        eth_dma_rx_desc_it_enable(&rxDesc[i]);
    }
#ifdef CHECKSUM_BY_HARDWARE
    for (i = 0; i < ETH_TXBUFNB; i++) {
        eth_dma_tx_desc_checksum_set(&txDesc[i], ETH_DMATXDESC_CIC_FULL);
    }
#endif

    if (xTaskCreate(ethernetRxTask, (const signed portCHAR *)"Eth_if", ETH_RX_STACK_WORDS,
                    netif, ETH_RX_THREAD_PRIO, NULL) != pdPASS) {
        sys_sem_free(&rxSemaphore);
        return ERR_MEM;
    }
    eth_start();
    return ERR_OK;
}
