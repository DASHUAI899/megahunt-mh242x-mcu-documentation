#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/timeouts.h"
#include "ethernetif.h"
#include "main.h"
#include "netconf.h"

#include <stdio.h>

#define LINK_POLL_MS 250U
#define MAX_DHCP_TRIES 4U

typedef struct {
    sys_sem_t completion;
    err_t result;
} NetworkInit;

static struct netif networkInterface;

#ifdef USE_DHCP
static bool dhcpAcquiring;
static struct dhcp dhcpState;
#endif

static void setStaticAddress(struct netif *netif)
{
    ip4_addr_t address;
    ip4_addr_t mask;
    ip4_addr_t gateway;

    IP4_ADDR(&address, IP_ADDR0, IP_ADDR1, IP_ADDR2, IP_ADDR3);
    IP4_ADDR(&mask, NETMASK_ADDR0, NETMASK_ADDR1, NETMASK_ADDR2, NETMASK_ADDR3);
    IP4_ADDR(&gateway, GW_ADDR0, GW_ADDR1, GW_ADDR2, GW_ADDR3);
    netif_set_addr(netif, &address, &mask, &gateway);
    printf("Static IP address: %s\n", ip4addr_ntoa(netif_ip4_addr(netif)));
}

/* This callback and all DHCP operations run in the lwIP core thread. */
static void pollNetwork(void *context)
{
    struct netif *netif = context;
    bool linkReady = ethBoardPhyLinkReady();

    if (linkReady != (netif_is_link_up(netif) != 0)) {
        if (linkReady) {
            ethBoardApplyPhyLink();
            netif_set_link_up(netif);
#ifdef USE_DHCP
            netif_set_addr(netif, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4);
            dhcpAcquiring = dhcp_start(netif) == ERR_OK;
            if (!dhcpAcquiring) {
                printf("DHCP could not start\n");
                setStaticAddress(netif);
            }
#endif
            printf("Network cable connected\n");
        } else {
            netif_set_link_down(netif);
#ifdef USE_DHCP
            dhcp_stop(netif);
            dhcpAcquiring = false;
#endif
            printf("Network cable disconnected\n");
        }
    }

#ifdef USE_DHCP
    if (linkReady && dhcpAcquiring) {
        if (dhcp_supplied_address(netif)) {
            dhcpAcquiring = false;
            printf("DHCP IP address: %s\n", ip4addr_ntoa(netif_ip4_addr(netif)));
        } else if (dhcpState.tries > MAX_DHCP_TRIES) {
            dhcp_stop(netif);
            dhcpAcquiring = false;
            printf("DHCP timeout\n");
            setStaticAddress(netif);
        }
    }
#endif
    sys_timeout(LINK_POLL_MS, pollNetwork, netif);
}

static void initNetwork(void *context)
{
    NetworkInit *init = context;
    struct netif *netif = &networkInterface;

    if (netif_add(netif, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4,
                  NULL, ethernetif_init, tcpip_input) == NULL) {
        init->result = ERR_IF;
        sys_sem_signal(&init->completion);
        return;
    }

    netif_set_default(netif);
#ifdef USE_DHCP
    dhcp_set_struct(netif, &dhcpState);
#else
    setStaticAddress(netif);
#endif
    netif_set_up(netif);
    pollNetwork(netif);
    init->result = ERR_OK;
    sys_sem_signal(&init->completion);
}

err_t LwIP_Init(void)
{
    NetworkInit init;
    err_t result = sys_sem_new(&init.completion, 0);

    if (result != ERR_OK) {
        return result;
    }

    tcpip_init(initNetwork, &init);
    sys_sem_wait(&init.completion);
    result = init.result;
    sys_sem_free(&init.completion);
    return result;
}
