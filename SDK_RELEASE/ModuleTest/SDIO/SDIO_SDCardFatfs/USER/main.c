#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "bsp_delay.h"
#include "bsp_log.h"
#include "mh242x.h"
//#include "sdio_test.h"
#include "ff.h"
#include "bsp_sdio_sdcard.h"

usart_reg_t * USART_TEST = USART1;

void UART_Configuration(uint32_t bound);
void RCC_ClkConfiguration(void);
void NVIC_Configuration(void);

FATFS fs;
FIL fnew;
FRESULT res_sd;
/* Number of successful read/write files */
UINT fnum;
/* Read buffer */
BYTE ReadBuffer[1024] = {0};
/* Write buffer*/
BYTE WriteBuffer[] = "MEGAHUNT SDIO Demo application using FAT_FS...\r\n";

int main(void)
{	
	rcc_clocks_t clocks;
	
	RCC_ClkConfiguration();
	
	delay_init();

	UART_Configuration(115200);
	
	rcc_clocks_get(&clocks);
	bsp_log_info("\n");
	bsp_log_info("SYSCLK: %3.1fMhz, HCLK: %3.1fMhz, PCLK1: %3.1fMhz, PCLK2: %3.1fMhz\n", \
	(float)clocks.sysclk/1000000, (float)clocks.hclk/1000000, \
	(float)clocks.pclk1/1000000, (float)clocks.pclk2 / 1000000);
	
	bsp_log_info("SDIO SDCard Fatfs Test\n");
	
    /* NVIC Configuration */
    NVIC_Configuration();

    /*------------------------------ SD Init ---------------------------------- */
    res_sd = f_mount(&fs, "0:", 1);

    /* If no file system exists, format it. Create a file system */
    if (res_sd == FR_NO_FILESYSTEM)
    {
        printf(">>The SD card does not have a file system yet, "
               "and will be formatted soon ...\r\n");

        /* format */
        res_sd = f_mkfs("0:", 0, 0);

        if (res_sd == FR_OK)
        {
            printf(">>SD Card Format Success!\r\n");

            /* After formatting, cancel the mounting */
            res_sd = f_mount(NULL, "0:", 1);

            /* Remount */
            res_sd = f_mount(&fs, "0:", 1);
        }
        else
        {
            printf(">>SD Card Format Failed!\r\n");

            while (1)
            {
            }
        }
    }
    else if (res_sd != FR_OK)
    {
        printf(">>File system mount the SD card Failed (%d)!\r\n", res_sd);

        while (1)
        {
        }
    }
    else
    {
        printf("System File Test \r\n");
    }

    /*----------------------- File system tests: Write tests -----------------------------*/
    /* Open the file and create it if it does not exist */
    printf("\r\nFats Write Test\r\n");
    res_sd = f_open(&fnew, "0:test.txt", FA_CREATE_ALWAYS | FA_WRITE );

    if ( res_sd == FR_OK )
    {
        printf("Open And Write Data\r\n");

        /* Writes the specified storage contents to a file */
        res_sd = f_write(&fnew, WriteBuffer, sizeof(WriteBuffer), &fnum);

        if (res_sd == FR_OK)
        {
            printf("Data Num:%d\r\n", fnum);
            printf("Data:\r\n%s", WriteBuffer);
        }
        else
        {
            printf("Write Failed:%d\n", res_sd);
        }

        /* Stop reading and writing, and close the file */
        f_close(&fnew);
    }
    else
    {
        printf("Create Failed\r\n");
    }

    /*------------------- File system tests: Read tests ------------------------------------*/
    printf("Fats Read Test\r\n");
    res_sd = f_open(&fnew, "0:test.txt", FA_OPEN_EXISTING | FA_READ);

    if (res_sd == FR_OK)
    {
        printf("Open And Read Data\r\n");
        res_sd = f_read(&fnew, ReadBuffer, sizeof(ReadBuffer), &fnum);

        if (res_sd == FR_OK)
        {
            printf("Read Num:%d\r\n", fnum);
            printf("Read Data:\r\n%s", ReadBuffer);
        }
        else
        {
            printf("Read Fail:(%d)\r\n", res_sd);
        }
    }
    else
    {
        printf("Open Fail\r\n");
    }

    /* The file system is no longer used , unmounted it */
    printf("Exit File System\r\n");
    f_mount(NULL, "0:", 1);
    /* Operation complete, stop */

	while (1)
	{

	}
}

void NVIC_Configuration(void)
{
    

    /* Configure the NVIC Preemption Priority Bits */
    nvic_priority_group_set(NVIC_PRIO_GROUP_1);

    nvic_irq_enable(SDIO_IRQn, 0, 0);
    nvic_irq_enable(DMA2_Stream3_IRQn, 1, 0);
}

void RCC_ClkConfiguration(void)
{
	rcc_deinit();

	rcc_hse_enable();
	while(rcc_flag_get(RCC_FLAG_HSERDY) == false);
	
	rcc_pll_disable();
	while(rcc_flag_get(RCC_FLAG_PLLRDY) == true);
	
	FLASH->acr = FLASH_ACR_LATENCY_7WS;

	{ rcc_pll_cfg_t _pll = {RCC_PLL_SRC_HSE, 25, (240*2), 2, 10}; rcc_pll_config(&_pll); }

	rcc_pll_enable();
	while(rcc_flag_get(RCC_FLAG_PLLRDY) == false);

	rcc_sysclk_source_set(RCC_SYSCLK_SRC_PLL);

	rcc_hclk_prescaler_set(RCC_HCLK_DIV1);
	rcc_pclk1_prescaler_set(RCC_PCLK_DIV2);
	rcc_pclk2_prescaler_set(RCC_PCLK_DIV1);
	
	rcc_lsi_enable();
	while(rcc_flag_get(RCC_FLAG_LSIRDY) == false);
	rcc_hsi_enable();
	while(rcc_flag_get(RCC_FLAG_HSIRDY) == false);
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


int SER_PutChar (int ch)
{
	while(!usart_flag_get(USART_TEST,USART_FLAG_TC));
	usart_data_send(USART_TEST, (uint8_t) ch);

	return ch;
}

int fputc(int c, FILE *f)
{
	/* Place your implementation of fputc here */
	/* e.g. write a character to the USART */
	if (c == '\n')
	{
		SER_PutChar('\r');
	}
	return (SER_PutChar(c));
}

/**
  * @}
  */ 

