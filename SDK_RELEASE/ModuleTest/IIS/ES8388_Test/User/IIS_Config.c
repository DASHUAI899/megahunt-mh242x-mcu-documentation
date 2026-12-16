#include "IIS_Config.h"
#include "bsp_delay.h"
#include "bsp_log.h"

/**
* @brief  配置MCU与es8388的接口.
* @note   
* @retval None
*/
void IIS3_GPIO_Config(void)
{
	gpio_cfg_t GPIO_InitStruct;
	
	// 使能GPIO时钟
	rcc_ahb1_clock_enable(RCC_AHB1_GPIOA);
	rcc_ahb1_clock_enable(RCC_AHB1_GPIOB);
	rcc_ahb1_clock_enable(RCC_AHB1_GPIOC);
	
	delay_ms(10);
	
	//PB1 -- FM8002A CTRL
	GPIO_InitStruct.pins = GPIO_PIN_13;
	GPIO_InitStruct.mode = GPIO_MODE_OUTPUT;
	GPIO_InitStruct.otype = GPIO_OTYPE_PP;
	GPIO_InitStruct.speed = GPIO_SPEED_HIGH;
	gpio_init(GPIOC, &GPIO_InitStruct);
	GPIOC->odr&=~GPIO_PIN_13;
	
	// PA7 -- I2S3_MCK
	GPIO_InitStruct.pins = GPIO_PIN_7;
	GPIO_InitStruct.mode = GPIO_MODE_AF;
	GPIO_InitStruct.otype = GPIO_OTYPE_PP;
	GPIO_InitStruct.pull = GPIO_PULL_UP;
	GPIO_InitStruct.speed = GPIO_SPEED_HIGH;
	gpio_init(GPIOA, &GPIO_InitStruct);
	gpio_af_set(GPIOA, GPIO_PIN_7, GPIO_AF17_SPI3);
	
	// PA3 -- I2S3_SCLK
	GPIO_InitStruct.pins = GPIO_PIN_3;
	GPIO_InitStruct.mode = GPIO_MODE_AF;
	GPIO_InitStruct.otype = GPIO_OTYPE_PP;
	GPIO_InitStruct.pull = GPIO_PULL_UP;
	GPIO_InitStruct.speed = GPIO_SPEED_HIGH;
	gpio_init(GPIOA, &GPIO_InitStruct);
	gpio_af_set(GPIOA, GPIO_PIN_3, GPIO_AF23_SPI3);
	
	// PA2 -- I2S3_LRCLK
	GPIO_InitStruct.pins = GPIO_PIN_2;
	GPIO_InitStruct.mode = GPIO_MODE_AF;
	GPIO_InitStruct.otype = GPIO_OTYPE_PP;
	GPIO_InitStruct.pull = GPIO_PULL_UP;
	GPIO_InitStruct.speed = GPIO_SPEED_HIGH;
	gpio_init(GPIOA, &GPIO_InitStruct);
	gpio_af_set(GPIOA, GPIO_PIN_2, GPIO_AF23_SPI3);
	
	// PB0 -- I2S3_SDOUT
	GPIO_InitStruct.pins = GPIO_PIN_0;
	GPIO_InitStruct.mode = GPIO_MODE_AF;
	GPIO_InitStruct.otype = GPIO_OTYPE_PP;
	GPIO_InitStruct.pull = GPIO_PULL_UP;
	GPIO_InitStruct.speed = GPIO_SPEED_HIGH;
	gpio_init(GPIOB, &GPIO_InitStruct);
	gpio_af_set(GPIOB, GPIO_PIN_0, GPIO_AF17_SPI3);
	
	// PC4 -- I2S3_SDIN
	GPIO_InitStruct.pins = GPIO_PIN_4;
	GPIO_InitStruct.mode = GPIO_MODE_AF;
	GPIO_InitStruct.otype = GPIO_OTYPE_PP;
	GPIO_InitStruct.pull = GPIO_PULL_UP;
	GPIO_InitStruct.speed = GPIO_SPEED_HIGH;
	gpio_init(GPIOC, &GPIO_InitStruct);
	gpio_af_set(GPIOC, GPIO_PIN_4, GPIO_AF17_I2S3EXT);
}

const unsigned int I2SFreq[8] = {8000, 11025, 16000, 22050, 32000, 44100, 48000, 96000};
/* These PLL parameters are valide when the f(VCO clock) = 1Mhz */
const unsigned int I2SPLLN[8] = {256, 429, 213, 429, 426, 271, 258, 344};
const unsigned int I2SPLLR[8] = {5, 4, 4, 4, 4, 6, 3, 1};

/**
* @brief  I2S3主机发送初始化
* @param AudioFreq: 采样率
* @retval None
*/
void MCU_I2S3_MasterTX_Init(unsigned int AudioFreq)
{
	i2s_cfg_t I2S_InitStruct;
    unsigned char index = 0, freqindex = 0xFF;
    
    spi_deinit(SPI3);
    rcc_apb1_clock_enable(RCC_APB1_SPI3);
    rcc_apb1_reset_enable(RCC_APB1_SPI3);
    delay_ms(10);
    rcc_apb1_reset_disable(RCC_APB1_SPI3);
    delay_ms(10);
    
    rcc_plli2s_disable();                     // 先关闭PLLI2S
    while(rcc_flag_get(RCC_FLAG_PLLI2SRDY));  // 等待PLLI2S关闭
    
    for(index = 0; index < 8; index++)
    {
        if(I2SFreq[index] == AudioFreq)
        {
            freqindex = index;
        }
    }
    
    if(freqindex != 0xFF)
    {
			rcc_plli2s_config(I2SPLLN[freqindex],I2SPLLR[freqindex],0);
    }
    else
    {
			rcc_plli2s_config(258,3,0);
    }
		
    rcc_i2s_clock_source_set(false);
    rcc_plli2s_enable();
    rcc_flag_wait(RCC_FLAG_PLLI2SRDY, true);
    
    i2s_cfg_default(&I2S_InitStruct);
    I2S_InitStruct.mode = I2S_MODE_MASTER_TX;
    I2S_InitStruct.standard = I2S_STD_PHILIPS;
    I2S_InitStruct.data_format = I2S_DATA_16BIT;
    I2S_InitStruct.mclk_output = true;
    I2S_InitStruct.audio_freq = AudioFreq;
    I2S_InitStruct.cpol = I2S_CPOL_LOW;
    
    i2s_init(SPI3, &I2S_InitStruct);
		i2s_full_duplex_init(I2S3EXT, &I2S_InitStruct);
    
    i2s_enable(SPI3);
    i2s_enable(I2S3EXT);
}

/**
  * @brief  I2S3发送音频数据（轮询方式）
  * @param  data: 要发送的数据指针
  * @param  len: 数据长度
  */
void I2S3_SendData16(uint16_t *data, uint32_t len)
{
    while (len--)
    {
        while(!(SPI3->sr&SPI_FLAG_TXE));
        SPI3->dr=*data++;
    }
}

/**
  * @brief  I2S3发送音频数据（轮询方式）
  * @param  data: 要发送的数据指针
  * @param  len: 数据长度
  */
void I2S3_ReceiveData16(uint16_t *data, uint32_t len)
{
    while (len--)
    {
			while(!(SPI3->sr&SPI_FLAG_TXE));
			SPI3->dr=0x00;
			while(!(I2S3EXT->sr&SPI_FLAG_RXNE));
			*data++=I2S3EXT->dr;
    }
}
