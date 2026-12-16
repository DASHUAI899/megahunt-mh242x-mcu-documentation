/* tftpserver.c */

#include "tftpserver.h"
#include "tftputils.h" 
#include "ff.h"
#include "lwip/timeouts.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define TFTP_IDLE_TIMEOUT_MS 30000U

typedef struct
{
  struct udp_pcb *pcb;
  FIL file;
  u16_t block;
  UINT dataLen;
  char data[TFTP_DATA_LEN_MAX];
} TftpConnection;

static FATFS filesystem;
static TftpConnection *activeConnection;
static struct udp_pcb *serverPcb;

/* tftp_errorcode error strings */
char *tftp_errorcode_string[] = {
                                  "not defined",
                                  "file not found",
                                  "access violation",
                                  "disk full",
                                  "illegal operation",
                                  "unknown transfer id",
                                  "file already exists",
                                  "no such user",
                                };

static void recv_callback_tftp(void *arg, struct udp_pcb *upcb, struct pbuf *pkt_buf, const ip_addr_t *addr, u16_t port);


/**
  * @brief  sends a TFTP message
  * @param  upcb: pointer on a udp pcb
  * @param  to_ip: pointer on remote IP address
  * @param  to_port: pointer on remote port  
  * @param buf: pointer on buffer where to create the message  
  * @param err: error code of type tftp_errorcode
  * @retval error code
  */
err_t tftp_send_message(struct udp_pcb *upcb, const ip_addr_t *to_ip, unsigned short to_port, char *buf, unsigned short buflen)
{
  err_t err;
  struct pbuf *pkt_buf; /* Chain of pbuf's to be sent */

  /* PBUF_TRANSPORT - specifies the transport layer */
  pkt_buf = pbuf_alloc(PBUF_TRANSPORT, buflen, PBUF_RAM);

  if (!pkt_buf)      /*if the packet pbuf == NULL exit and end transmission */
    return ERR_MEM;

  err = pbuf_take(pkt_buf, buf, buflen);
  if (err == ERR_OK)
  {
    err = udp_sendto(upcb, pkt_buf, to_ip, to_port);
  }

  /* free the buffer pbuf */
  pbuf_free(pkt_buf);

  return err;
}


/**
  * @brief construct an error message into buf
  * @param buf: pointer on buffer where to create the message  
  * @param err: error code of type tftp_errorcode
  * @retval 
  */
int tftp_construct_error_message(char *buf, tftp_errorcode err)
{
  int errorlen;
  /* Set the opcode in the 2 first bytes */
  tftp_set_opcode(buf, TFTP_ERROR);
  /* Set the errorcode in the 2 second bytes  */
  tftp_set_errorcode(buf, err);
  /* Set the error message in the last bytes */
  tftp_set_errormsg(buf, tftp_errorcode_string[err]);
  /* Set the length of the error message  */
  errorlen = strlen(tftp_errorcode_string[err]);

  /* return message size */
  return 4 + errorlen + 1;
}


/**
  * @brief Sends a TFTP error message
  * @param  upcb: pointer on a udp pcb
  * @param  to: pointer on remote IP address
  * @param  to_port: pointer on remote port  
  * @param  err: tftp error code
  * @retval error value
  */
int tftp_send_error_message(struct udp_pcb *upcb, const ip_addr_t *to, int to_port, tftp_errorcode err)
{
  char buf[512];
  int error_len;

  /* construct error */
  error_len = tftp_construct_error_message(buf, err);
  /* send error message */
  return tftp_send_message(upcb, to, to_port, buf, error_len);
}


/**
  * @brief  Sends TFTP data packet
  * @param  upcb: pointer on a udp pcb
  * @param  to: pointer on remote IP address
  * @param  to_port: pointer on remote udp port
  * @param  block: block number
  * @param  buf: pointer on data buffer
  * @param  buflen: buffer length
  * @retval error value
  */
int tftp_send_data_packet(struct udp_pcb *upcb, const ip_addr_t *to, int to_port, unsigned short block,
                          char *buf, int buflen)
{
  char packet[TFTP_DATA_PKT_LEN_MAX]; /* (512+4) bytes */

  /* Set the opcode 3 in the 2 first bytes */
  tftp_set_opcode(packet, TFTP_DATA);
  /* Set the block numero in the 2 second bytes */
  tftp_set_block(packet, block);
  /* Set the data message in the n last bytes */
  tftp_set_data_message(packet, buf, buflen);
  /* Send DATA packet */
  return tftp_send_message(upcb, to, to_port, packet, buflen + 4);
}

/**
  * @brief  Sends TFTP ACK packet
  * @param  upcb: pointer on a udp pcb
  * @param  to: pointer on remote IP address
  * @param  to_port: pointer on remote udp port
  * @param  block: block number
  * @retval error value
  */
int tftp_send_ack_packet(struct udp_pcb *upcb, const ip_addr_t *to, int to_port, unsigned short block)
{

  /* create the maximum possible size packet that a TFTP ACK packet can be */
  char packet[TFTP_ACK_PKT_LEN];

  /* define the first two bytes of the packet */
  tftp_set_opcode(packet, TFTP_ACK);

  /* Specify the block number being ACK'd.
   * If we are ACK'ing a DATA pkt then the block number echoes that of the DATA pkt being ACK'd (duh)
   * If we are ACK'ing a WRQ pkt then the block number is always 0
   * RRQ packets are never sent ACK pkts by the server, instead the server sends DATA pkts to the
   * host which are, obviously, used as the "acknowledgement" */
  tftp_set_block(packet, block);

  return tftp_send_message(upcb, to, to_port, packet, TFTP_ACK_PKT_LEN);
}


static void tftp_idle_timeout(void *arg);

static void tftp_cleanup(TftpConnection *connection)
{
  sys_untimeout(tftp_idle_timeout, connection);
  f_close(&connection->file);
  f_mount(0, NULL);
  udp_remove(connection->pcb);
  activeConnection = NULL;
  mem_free(connection);
}

static void tftp_idle_timeout(void *arg)
{
  tftp_cleanup(arg);
}

static void tftp_refresh_timeout(TftpConnection *connection)
{
  sys_untimeout(tftp_idle_timeout, connection);
  sys_timeout(TFTP_IDLE_TIMEOUT_MS, tftp_idle_timeout, connection);
}

static void tftp_send_next_block(TftpConnection *connection, const ip_addr_t *addr, u16_t port)
{
  FRESULT status = f_read(&connection->file, connection->data, sizeof(connection->data),
                          &connection->dataLen);

  if (status != FR_OK)
  {
    tftp_send_error_message(connection->pcb, addr, port, TFTP_ERR_ACCESS_VIOLATION);
    tftp_cleanup(connection);
    return;
  }

  /* Send a zero-length DATA block if the file ends on a block boundary. */
  if (tftp_send_data_packet(connection->pcb, addr, port, connection->block,
                            connection->data, connection->dataLen) != ERR_OK)
  {
    tftp_cleanup(connection);
  }
}

static void rrq_recv_callback(void *arg, struct udp_pcb *upcb, struct pbuf *pkt_buf,
                              const ip_addr_t *addr, u16_t port)
{
  TftpConnection *connection = arg;
  char header[TFTP_ACK_PKT_LEN];
  bool correctAck = pkt_buf->tot_len == sizeof(header) &&
                    pbuf_copy_partial(pkt_buf, header, sizeof(header), 0) == sizeof(header) &&
                    header[0] == 0 && tftp_is_correct_ack(header, connection->block);
  LWIP_UNUSED_ARG(upcb);

  if (correctAck)
  {
    if (connection->dataLen < TFTP_DATA_LEN_MAX)
    {
      tftp_cleanup(connection);
    }
    else
    {
      connection->block++;
      tftp_refresh_timeout(connection);
      tftp_send_next_block(connection, addr, port);
    }
  }

  pbuf_free(pkt_buf);
}

static void wrq_recv_callback(void *arg, struct udp_pcb *upcb, struct pbuf *pkt_buf,
                              const ip_addr_t *addr, u16_t port)
{
  TftpConnection *connection = arg;
  char header[TFTP_DATA_PKT_HDR_LEN];
  u16_t block, dataLen;
  UINT written = 0;

  if (pkt_buf->tot_len < sizeof(header) || pkt_buf->tot_len > TFTP_DATA_PKT_LEN_MAX ||
      pbuf_copy_partial(pkt_buf, header, sizeof(header), 0) != sizeof(header) ||
      header[0] != 0 || tftp_decode_op(header) != TFTP_DATA)
  {
    pbuf_free(pkt_buf);
    return;
  }

  block = tftp_extract_block(header);
  dataLen = (u16_t)(pkt_buf->tot_len - sizeof(header));
  if (block != (u16_t)(connection->block + 1U))
  {
    /* An ACK may have been lost. Confirm the most recent accepted block. */
    if (block == connection->block)
    {
      tftp_send_ack_packet(upcb, addr, port, block);
    }
    pbuf_free(pkt_buf);
    return;
  }

  if (dataLen != 0 && (pbuf_copy_partial(pkt_buf, connection->data, dataLen, sizeof(header)) != dataLen ||
                       f_write(&connection->file, connection->data, dataLen, &written) != FR_OK ||
                       written != dataLen))
  {
    tftp_send_error_message(upcb, addr, port, TFTP_ERR_DISKFULL);
    pbuf_free(pkt_buf);
    tftp_cleanup(connection);
    return;
  }

  connection->block = block;
  tftp_send_ack_packet(upcb, addr, port, block);
  pbuf_free(pkt_buf);
  if (dataLen < TFTP_DATA_LEN_MAX)
  {
    tftp_cleanup(connection);
  }
  else
  {
    tftp_refresh_timeout(connection);
  }
}

static TftpConnection *tftp_open(struct udp_pcb *pcb, const ip_addr_t *addr, u16_t port,
                                 const char *name, BYTE mode, tftp_errorcode openError)
{
  TftpConnection *connection = mem_malloc(sizeof(*connection));
  if (connection == NULL)
  {
    tftp_send_error_message(pcb, addr, port, TFTP_ERR_NOTDEFINED);
  }
  else if (f_mount(0, &filesystem) == FR_OK && f_open(&connection->file, name, mode) == FR_OK)
  {
    connection->pcb = pcb;
    activeConnection = connection;
    tftp_refresh_timeout(connection);
    return connection;
  }
  else
  {
    tftp_send_error_message(pcb, addr, port, openError);
    mem_free(connection);
    f_mount(0, NULL);
  }

  udp_remove(pcb);
  return NULL;
}

int tftp_process_read(struct udp_pcb *upcb, const ip_addr_t *to, unsigned short to_port, char* FileName)
{
  TftpConnection *connection = tftp_open(upcb, to, to_port, FileName, FA_READ, TFTP_ERR_FILE_NOT_FOUND);
  if (connection == NULL)
  {
    return 0;
  }

  connection->block = 1;
  udp_recv(upcb, rrq_recv_callback, connection);
  tftp_send_next_block(connection, to, to_port);
  return 1;
}

int tftp_process_write(struct udp_pcb *upcb, const ip_addr_t *to, unsigned short to_port, char *FileName)
{
  TftpConnection *connection = tftp_open(upcb, to, to_port, FileName, FA_CREATE_ALWAYS | FA_WRITE,
                                         TFTP_ERR_ACCESS_VIOLATION);
  if (connection == NULL)
  {
    return 0;
  }

  connection->block = 0;
  udp_recv(upcb, wrq_recv_callback, connection);
  if (tftp_send_ack_packet(upcb, to, to_port, 0) != ERR_OK)
  {
    tftp_cleanup(connection);
  }
  return 0;
}

static void process_tftp_request(struct pbuf *pkt_buf, const ip_addr_t *addr, u16_t port)
{
  struct udp_pcb *upcb;
  char header[TFTP_OPCODE_LEN];
  char *filename;
  u16_t nameEnd;
  u16_t nameSize;
  tftp_opcode op;

  if (pbuf_copy_partial(pkt_buf, header, sizeof(header), 0) != sizeof(header) || header[0] != 0)
  {
    return;
  }
  op = tftp_decode_op(header);
  if (op != TFTP_RRQ && op != TFTP_WRQ)
  {
    tftp_send_error_message(serverPcb, addr, port, TFTP_ERR_ILLEGALOP);
    return;
  }
  if (activeConnection != NULL)
  {
    tftp_send_error_message(serverPcb, addr, port, TFTP_ERR_ACCESS_VIOLATION);
    return;
  }

  nameEnd = pbuf_memfind(pkt_buf, "", 1, TFTP_OPCODE_LEN);
  if (nameEnd == 0xffffU || nameEnd <= TFTP_OPCODE_LEN ||
      pbuf_memfind(pkt_buf, "", 1, (u16_t)(nameEnd + 1U)) == 0xffffU)
  {
    tftp_send_error_message(serverPcb, addr, port, TFTP_ERR_ILLEGALOP);
    return;
  }
  nameSize = (u16_t)(nameEnd - TFTP_OPCODE_LEN + 1U);

  upcb = udp_new();
  if (upcb == NULL)
  {
    tftp_send_error_message(serverPcb, addr, port, TFTP_ERR_NOTDEFINED);
    return;
  }

  /* Requests arrive on port 69. Use a dedicated local port for each transfer. */
  if (udp_bind(upcb, IP_ADDR_ANY, 0) != ERR_OK || udp_connect(upcb, addr, port) != ERR_OK)
  {
    udp_remove(upcb);
    tftp_send_error_message(serverPcb, addr, port, TFTP_ERR_NOTDEFINED);
    return;
  }

  filename = mem_malloc(nameSize);
  if (filename == NULL)
  {
    udp_remove(upcb);
    tftp_send_error_message(serverPcb, addr, port, TFTP_ERR_NOTDEFINED);
    return;
  }
  if (pbuf_copy_partial(pkt_buf, filename, nameSize, TFTP_OPCODE_LEN) != nameSize)
  {
    mem_free(filename);
    udp_remove(upcb);
    tftp_send_error_message(serverPcb, addr, port, TFTP_ERR_ILLEGALOP);
    return;
  }

  if (op == TFTP_RRQ)
  {
    tftp_process_read(upcb, addr, port, filename);
  }
  else
  {
    tftp_process_write(upcb, addr, port, filename);
  }
  mem_free(filename);
}

/**
  * @brief  tftp receive callback on port 69
  * @param  arg: pointer on argument passed to callback (not used here)
  * @param  upcb: pointer on udp pcb
  * @param  pkt_buf: pointer on received pbuf
  * @param  ip_addr: pointer on source IP address
  * @param  port: pointer on source udp port
  * @retval None
  */
static void recv_callback_tftp(void *arg, struct udp_pcb *upcb, struct pbuf *pkt_buf,
                               const ip_addr_t *addr, u16_t port)
{
  LWIP_UNUSED_ARG(arg);
  LWIP_UNUSED_ARG(upcb);
  /* process new connection request */
  process_tftp_request(pkt_buf, addr, port);

  /* free pbuf */
  pbuf_free(pkt_buf);
}



/**
  * @brief  Initializes the udp pcb for TFTP 
  * @param  None
  * @retval None
  */
void tftpd_init(void)
{
  err_t err;
  unsigned port = 69;

  /* create a new UDP PCB structure  */
  serverPcb = udp_new();
  if (serverPcb)
  {  
    /* Bind this PCB to port 69  */
    err = udp_bind(serverPcb, IP_ADDR_ANY, port);
    if (err == ERR_OK)
    {    
      /* TFTP server start  */
      udp_recv(serverPcb, recv_callback_tftp, NULL);
    }
    else
    {
      udp_remove(serverPcb);
      serverPcb = NULL;
      printf("can not bind pcb");
    }
  }
  else
  {
    printf("can not create new pcb");
  }
}
