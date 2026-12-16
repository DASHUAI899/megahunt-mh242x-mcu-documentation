/* Includes ------------------------------------------------------------------*/
#include "mh242x_eth.h"
#include "netconf.h"
#include "main.h"
#include "lwip/tcp.h"
#include <stdio.h>

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
#define SYSTEMTICK_PERIOD_MS  10

/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
__IO uint32_t LocalTime = 0; /* this variable is used to create a time reference incremented by 10ms */
uint32_t timingdelay;

/* Private function prototypes -----------------------------------------------*/
void RCC_ClkConfiguration(void);
void UART_Configuration(uint32_t bound);

extern void udp_echoclient_connect(void);
extern void udp_send_string(void);
/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Main program.
  * @param  None
  * @retval None
  */
int main(void)
{
	rcc_clocks_t clocks;
    bool clientStarted = false;
    bool initialMessageSent = false;
    uint32_t connectedAt = 0U;
	
	nvic_priority_group_set(NVIC_PRIO_GROUP_4);
	RCC_ClkConfiguration();
	SystemCoreClockUpdate();
	UART_Configuration(115200);

	rcc_clocks_get(&clocks);
	printf("\nSYSCLK: %3.1fMhz, HCLK: %3.1fMhz, PCLK1: %3.1fMhz, PCLK2: %3.1fMhz\n", \
	(float)clocks.sysclk/1000000, (float)clocks.hclk/1000000, \
	(float)clocks.pclk1/1000000, (float)clocks.pclk2 / 1000000);

	/* Configure ethernet (GPIOs, clocks, MAC, DMA) */
	ETH_BSP_Config();

	/* Initilaize the LwIP stack */
	LwIP_Init();

  /* Infinite loop */
  while (1)
  {  
    /* check if any packet received */
    if (eth_frame_received_check())
    { 
      /* process received ethernet packet */
      LwIP_Pkt_Handle();
    }
    /* handle periodic timers for LwIP */
    LwIP_Periodic_Handle(LocalTime);
    if (!clientStarted && LwIP_HasAddress())
    {
      udp_echoclient_connect();
      connectedAt = LocalTime;
      clientStarted = true;
    }
    if (clientStarted && !initialMessageSent && (LocalTime - connectedAt >= 500U))
    {
      udp_send_string();
      initialMessageSent = true;
    }
  }
}

void RCC_ClkConfiguration(void)
{
	rcc_deinit();

	rcc_hse_enable();
	rcc_flag_wait(RCC_FLAG_HSERDY, true);
	
	rcc_pll_disable();
	rcc_flag_wait(RCC_FLAG_PLLRDY, false);
	
	FLASH->acr = FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_LATENCY_7WS;

	rcc_pll_cfg_t pll = {RCC_PLL_SRC_HSE, 25, 480U, 2U, 10U};
	rcc_pll_config(&pll);

	rcc_pll_enable();
	rcc_flag_wait(RCC_FLAG_PLLRDY, true);

	rcc_hclk_prescaler_set(RCC_HCLK_DIV1);
	rcc_pclk1_prescaler_set(RCC_PCLK_DIV2);
	rcc_pclk2_prescaler_set(RCC_PCLK_DIV1);

	rcc_sysclk_source_set(RCC_SYSCLK_SRC_PLL);
	while (rcc_sysclk_source_get() != RCC_SYSCLK_SRC_PLL)
	{
	}
	
	rcc_lsi_enable();
	rcc_flag_wait(RCC_FLAG_LSIRDY, true);
	rcc_hsi_enable();
	rcc_flag_wait(RCC_FLAG_HSIRDY, true);
}

void UART_Configuration(uint32_t bound)
{
	gpio_cfg_t GPIO_InitStructure = {0};
	usart_cfg_t USART_InitStructure = {0};

	rcc_apb2_clock_enable(RCC_APB2_USART1);
	rcc_ahb1_clock_enable(RCC_AHB1_GPIOA);

	gpio_af_set(GPIOA,GPIO_PIN_9,GPIO_AF7_USART1);
	gpio_af_set(GPIOA,GPIO_PIN_10,GPIO_AF7_USART1);
	
	GPIO_InitStructure.pins = GPIO_PIN_9|GPIO_PIN_10; 
	GPIO_InitStructure.speed = GPIO_SPEED_FAST;
	GPIO_InitStructure.mode = GPIO_MODE_AF;
	GPIO_InitStructure.otype = GPIO_OTYPE_PP;
	GPIO_InitStructure.pull = GPIO_PULL_UP;	
	gpio_init(GPIOA, &GPIO_InitStructure);
	
	USART_InitStructure.baudrate = bound;
	USART_InitStructure.word_len = USART_WORD_LEN_8B;
	USART_InitStructure.stop_bits = USART_STOP_BITS_1;
	USART_InitStructure.parity = USART_PARITY_NONE;
	USART_InitStructure.flow_ctrl = USART_FLOW_CTRL_NONE;
	USART_InitStructure.mode = USART_MODE_RX | USART_MODE_TX;
	usart_init(USART1, &USART_InitStructure);
	/* USART1 uses the PA9/PA10 standard pinout, no TX/RX swap needed */
	
	usart_enable(USART1);
}

/**
  * @brief  Inserts a delay time.
  * @param  nCount: number of 10ms periods to wait for.
  * @retval None
  */
void Delay(uint32_t nCount)
{
  /* Capture the current local time */
  timingdelay = LocalTime + nCount;

  /* wait until the desired delay finish */
  while(timingdelay > LocalTime)
  {
  }
}

/**
  * @brief  Updates the system local time
  * @param  None
  * @retval None
  */
void Time_Update(void)
{
  LocalTime += SYSTEMTICK_PERIOD_MS;
}

int SER_PutChar (int ch)
{
	while(!usart_flag_get(USART1,USART_FLAG_TC));
	usart_data_send(USART1, (uint8_t) ch);

	return ch;
}

int fputc(int c, FILE *f)
{
	if (c == '\n')
	{
		SER_PutChar('\r');
	}
	return (SER_PutChar(c));
}

#ifdef  USE_FULL_ASSERT

/**
  * @brief  Reports the name of the source file and the source line number
  *   where the MH_ASSERT error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: MH_ASSERT error line source number
  * @retval None
  */
void assert_failed(uint8_t* file, uint32_t line)
{
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */

  /* Infinite loop */
  while (1)
  {}
}
#endif



