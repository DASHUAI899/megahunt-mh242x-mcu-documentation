#ifndef MH242X_LWIP_FREERTOS_ETHERNETIF_H
#define MH242X_LWIP_FREERTOS_ETHERNETIF_H

#include "lwip/netif.h"

err_t ethernetif_init(struct netif *netif);
void ethernetif_rx_notify_from_isr(void);

#endif
