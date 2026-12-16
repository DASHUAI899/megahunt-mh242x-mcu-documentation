/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "lwip/pbuf.h"
#include "lwip/udp.h"
#include "lwip/tcp.h"
#include <string.h>
#include <stdio.h>

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
void udp_receive_callback(void *arg, struct udp_pcb *upcb, struct pbuf *p, const ip_addr_t *addr, u16_t port);

u8_t   data[100];
__IO uint32_t message_count = 0;


/* Private functions ---------------------------------------------------------*/
  struct udp_pcb *upcb;
/**
  * @brief  Connect to UDP echo server
  * @param  None
  * @retval None
  */
void udp_echoclient_connect(void)
{
  ip_addr_t DestIPaddr;
  err_t err;
       
  /* Create a new UDP control block  */
  upcb = udp_new();
  
  if (upcb!=NULL)
  {
    /*assign destination IP address */
    IP4_ADDR( &DestIPaddr, DEST_IP_ADDR0, DEST_IP_ADDR1, DEST_IP_ADDR2, DEST_IP_ADDR3 );
  
    /* configure destination IP address and port */
    err= udp_connect(upcb, &DestIPaddr, UDP_SERVER_PORT);
    
    if (err == ERR_OK)
    {	
       /* Set a receive callback for the upcb */
       udp_recv(upcb, udp_receive_callback, NULL);
    }
    else
    {
      /* free the UDP connection, so we can accept new clients */
      udp_remove(upcb);
      upcb = NULL;
       printf("\n\r can not connect udp pcb");
    }
  }
  else
  {
     printf("\n\r can not create udp pcb");
  } 
}


/**
  * @brief This function is called when an UDP datagrm has been received on the port UDP_PORT.
  * @param arg user supplied argument (udp_pcb.recv_arg)
  * @param pcb the udp_pcb which received data
  * @param p the packet buffer that was received
  * @param addr the remote IP address from which the packet was received
  * @param port the remote port from which the packet was received
  * @retval None
  */
void udp_receive_callback(void *arg, struct udp_pcb *upcb, struct pbuf *p, const ip_addr_t *addr, u16_t port)
{
	/* send udp data */
  udp_send(upcb, p); 

  /* Free receive pbuf */
  pbuf_free(p);
}

void udp_send_string(void)
{
	struct pbuf *p_send;

    if (upcb == NULL) {
        return;
    }

    sprintf((char*)data, "Hello World!");
	p_send = pbuf_alloc(PBUF_TRANSPORT, strlen((char*)data), PBUF_POOL);
	
	if(p_send != NULL) {
		pbuf_take(p_send, (char*)data, strlen((char*)data));
		udp_send(upcb, p_send); 
		pbuf_free(p_send);
	}
}

