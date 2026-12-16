/* Includes ------------------------------------------------------------------*/
#include "mh242x_eth.h"
#include "netconf.h"
#include "main.h"
#include "eth_board.h"
#include <stdio.h>
#include "lwip/tcpip.h"


/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/*--------------- Tasks Priority -------------*/
#define MAIN_TASK_PRIO   ( tskIDLE_PRIORITY + 1 )
#define LED_TASK_PRIO    ( tskIDLE_PRIORITY + 2 )

/* Private function prototypes -----------------------------------------------*/
void RCC_ClkConfiguration(void);
void UART_Configuration(uint32_t bound);
void Main_task(void * pvParameters);
#if ETH_BOARD_HAS_USER_LEDS
void ToggleLed1(void * pvParameters);
#endif
extern void tcpecho_init(void);
extern void udpecho_init(void);

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Main program.
  * @param  None
  * @retval None
  */
int main(void)
{
  /* Configures the priority grouping: 4 bits pre-emption priority */
  nvic_priority_group_set(NVIC_PRIO_GROUP_4);
  RCC_ClkConfiguration();
  SystemCoreClockUpdate();
  /* Init task */
  xTaskCreate(Main_task,(int8_t *)"Main", configMINIMAL_STACK_SIZE * 2, NULL,MAIN_TASK_PRIO, NULL);

  /* Start scheduler */
  vTaskStartScheduler();

  /* We should never get here as control is now taken by the scheduler */
  for( ;; );
}

/**
  * @brief  Main task
  * @param  pvParameters not used
  * @retval None
  */
void Main_task(void * pvParameters)
{
  rcc_clocks_t clocks;

  UART_Configuration(115200);
#if ETH_BOARD_HAS_USER_LEDS
  ethBoardLedInit();
#endif

  rcc_clocks_get(&clocks);
  printf("\nSYSCLK: %3.1fMhz, HCLK: %3.1fMhz, PCLK1: %3.1fMhz, PCLK2: %3.1fMhz\n", \
        (float)clocks.sysclk/1000000, (float)clocks.hclk/1000000, \
	    (float)clocks.pclk1/1000000, (float)clocks.pclk2 / 1000000);

  /* configure Ethernet (GPIOs, clocks, MAC, DMA) */ 
  if (!ETH_BSP_Config() || LwIP_Init() != ERR_OK)
  {
    printf("Ethernet initialization failed\n");
    vTaskDelete(NULL);
    return;
  }

  /* Initialize tcp echo server */
  tcpecho_init();

  /* Initialize udp echo server */
  udpecho_init();
  

#if ETH_BOARD_HAS_USER_LEDS
  xTaskCreate(ToggleLed1, (int8_t *) "LED1", configMINIMAL_STACK_SIZE, NULL, LED_TASK_PRIO, NULL);
#endif
  
  for( ;; )
  {
      vTaskDelete(NULL);
  }
}

/**
  * @brief  Toggle Led1 task
  * @param  pvParameters not used
  * @retval None
  */
#if ETH_BOARD_HAS_USER_LEDS
void ToggleLed1(void * pvParameters)
{
  for( ;; )
  {
    /* Toggle LED1 each 250ms */
	gpio_pin_toggle(ETH_BOARD_LED_PORT, ETH_BOARD_LED1_PIN);
    vTaskDelay(250);
  }
}
#endif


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
  vTaskDelay(nCount);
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



