#include "USART_Init.h"
usart_reg_t * USART_TEST = USART1;
/************************************UART4****************************************/
/**
* @brief  UART4初始化
* @param  无
* @retval Fun_State：返回函数状态
*/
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

/**
* @brief  重定向打印函数
* @param  无
* @retval 无
*/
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

