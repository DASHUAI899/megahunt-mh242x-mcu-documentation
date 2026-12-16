#include "main.h"
#include "netconf.h"
#include "ethernetif.h"
#include "lwip/init.h"
#include "lwip/sys.h"
#include "lwip/timeouts.h"
#include "lwip/dhcp.h"
#include <stdio.h>

struct netif gnetif;
extern __IO uint32_t EthStatus;
extern __IO uint32_t LocalTime;

#ifdef USE_DHCP
#define MAX_DHCP_TRIES 4U
static bool dhcpWaiting;
static uint32_t dhcpCheckTime;
#endif

static void setStaticAddress(void)
{
  ip4_addr_t address;
  ip4_addr_t netmask;
  ip4_addr_t gateway;

  IP4_ADDR(&address, IP_ADDR0, IP_ADDR1, IP_ADDR2, IP_ADDR3);
  IP4_ADDR(&netmask, NETMASK_ADDR0, NETMASK_ADDR1, NETMASK_ADDR2, NETMASK_ADDR3);
  IP4_ADDR(&gateway, GW_ADDR0, GW_ADDR1, GW_ADDR2, GW_ADDR3);
  netif_set_addr(&gnetif, &address, &netmask, &gateway);
  printf("Static IP address %s\n", ip4addr_ntoa(&address));
}

u32_t sys_now(void)
{
  return LocalTime;
}

void LwIP_Init(void)
{
  lwip_init();

  if (netif_add(&gnetif, IP4_ADDR_ANY, IP4_ADDR_ANY, IP4_ADDR_ANY,
                NULL, ethernetif_init, netif_input) == NULL)
  {
    printf("Network interface initialization failed\n");
    return;
  }

  netif_set_default(&gnetif);
  netif_set_up(&gnetif);

  if (EthStatus == (ETH_INIT_FLAG | ETH_LINK_FLAG))
  {
    netif_set_link_up(&gnetif);
  }
  else
  {
    printf("Network cable is not connected\n");
  }

#ifdef USE_DHCP
  dhcpWaiting = dhcp_start(&gnetif) == ERR_OK;
  if (dhcpWaiting)
  {
    dhcpCheckTime = sys_now();
    printf("Waiting for DHCP address\n");
    return;
  }
  printf("DHCP could not start\n");
#endif

  setStaticAddress();
}

void LwIP_Pkt_Handle(void)
{
  (void)ethernetif_input(&gnetif);
}

void LwIP_Periodic_Handle(uint32_t localtime)
{
  sys_check_timeouts();

#ifdef USE_DHCP
  if (dhcpWaiting && (localtime - dhcpCheckTime >= DHCP_FINE_TIMER_MSECS))
  {
    dhcpCheckTime = localtime;
    if (dhcp_supplied_address(&gnetif))
    {
      /* Leave DHCP running so lwIP can renew the lease. */
      dhcpWaiting = false;
      printf("DHCP IP address %s\n", ip4addr_ntoa(netif_ip4_addr(&gnetif)));
    }
    else if ((netif_dhcp_data(&gnetif) != NULL) &&
             (netif_dhcp_data(&gnetif)->tries > MAX_DHCP_TRIES))
    {
      dhcp_release_and_stop(&gnetif);
      dhcpWaiting = false;
      printf("DHCP timeout\n");
      setStaticAddress();
    }
  }
#else
  (void)localtime;
#endif
}

bool LwIP_HasAddress(void)
{
  return netif_is_up(&gnetif) && netif_is_link_up(&gnetif) &&
         !ip4_addr_isany(netif_ip4_addr(&gnetif));
}
