#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "bsp_delay.h"
#include "bsp_log.h"
#include "mh242x.h"
#include "flash.h"

usart_reg_t * USART_TEST = USART1;

void UART_Configuration(uint32_t bound);
void RCC_ClkConfiguration(void);
void NVIC_Configuration(void);
int main(void)
{	
	rcc_clocks_t clocks;
	
	RCC_ClkConfiguration();
	
	delay_init();
	
	NVIC_Configuration();
	UART_Configuration(115200);
	
	rcc_clocks_get(&clocks);
	bsp_log_info("\n");
	bsp_log_info("SYSCLK: %3.1fMhz, HCLK: %3.1fMhz, PCLK1: %3.1fMhz, PCLK2: %3.1fMhz\n", \
	(float)clocks.sysclk/1000000, (float)clocks.hclk/1000000, \
	(float)clocks.pclk1/1000000, (float)clocks.pclk2 / 1000000);
	
	bsp_log_info("QSPI Flash Test\n");
	
	QSPI_Configuration();
	FLASH_Configuration();
	
#if 1
	BaundWidthTest();
#endif
	
#if 1	
	FLASH_DataTest();
#endif
	
	while (1)
	{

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

	rcc_pll_cfg_t pll = {RCC_PLL_SRC_HSE, 25, (240*2), 2, 2};
	rcc_pll_config(&pll);

	rcc_pll_enable();
	rcc_flag_wait(RCC_FLAG_PLLRDY, true);

	rcc_sysclk_source_set(RCC_SYSCLK_SRC_PLL);

	rcc_hclk_prescaler_set(RCC_HCLK_DIV1);
	rcc_pclk1_prescaler_set(RCC_PCLK_DIV2);
	rcc_pclk2_prescaler_set(RCC_PCLK_DIV1);
	
	rcc_lsi_enable();
	rcc_flag_wait(RCC_FLAG_LSIRDY, true);
	rcc_hsi_enable();
	rcc_flag_wait(RCC_FLAG_HSIRDY, true);
}

void UART_Configuration(uint32_t bound)
{
	gpio_cfg_t GPIO_InitStructure;
	usart_cfg_t USART_InitStructure;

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

	usart_it_enable(USART_TEST, USART_IT_RXNE);
	
	usart_init(USART_TEST, &USART_InitStructure);
	usart_enable(USART_TEST);
}

void NVIC_Configuration(void)
{
	nvic_irq_enable(USART1_IRQn, 0, 0);	
}

void USART1_IRQHandler(void)
{
	uint16_t cmd;
	if(usart_it_flag_get(USART_TEST, USART_IT_RXNE))
	{
		cmd = usart_data_recv(USART_TEST);
		bsp_log_info("accept char :%c\n",cmd);
	}
}

int SER_PutChar (int ch)
{
	while(!usart_flag_get(USART_TEST,USART_FLAG_TC));
	usart_data_send(USART_TEST, (uint8_t) ch);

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

