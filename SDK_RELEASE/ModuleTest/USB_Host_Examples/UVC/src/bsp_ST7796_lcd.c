#include "bsp_ST7796_lcd.h"
#include "tusb.h"
#define Delay_Ms tusb_time_delay_ms_api

static uint16_t CurrentBackColor = WHITE;
static void ST7796_GPIO_Config(void);
static void ST7796_FSMC_Config(void);
static void ST7796_REG_Config(void);

/**
  * @brief  向ST7796写入命令
  * @param  usCmd :要写入的命令（表寄存器地址）
  * @retval 无
  */
void ST7796_Write_Cmd ( uint16_t usCmd )
{
	* ( __IO uint16_t * ) ( FSMC_Addr_ST7796_CMD ) = usCmd;
}

void ST7796_Write_Data ( uint16_t usData )
{
	* ( __IO uint16_t * ) ( FSMC_Addr_ST7796_DATA ) = usData;
}

static void ST7796_GPIO_Config ( void )
{
	gpio_cfg_t GPIO_InitStructure;

	rcc_ahb1_clock_enable(

													ST7796_CS_CLK   |ST7796_DC_CLK|ST7796_WR_CLK|
													ST7796_RD_CLK	|ST7796_BK_CLK|ST7796_RST_CLK|

													ST7796_D0_CLK | ST7796_D1_CLK|ST7796_D2_CLK |
													ST7796_D3_CLK | ST7796_D4_CLK|ST7796_D5_CLK |
													ST7796_D6_CLK | ST7796_D7_CLK|ST7796_D8_CLK |\
												    ST7796_D9_CLK | ST7796_D10_CLK | ST7796_D11_CLK |\
													ST7796_D12_CLK| ST7796_D13_CLK | ST7796_D14_CLK |\
													ST7796_D15_CLK);

	gpio_af_set(ST7796_CS_PORT,ST7796_CS_PIN_SOURCE,ST7796_CS_PIN_GPIO_AF);
	gpio_af_set(ST7796_DC_PORT,ST7796_DC_PIN_SOURCE,ST7796_DC_PIN_GPIO_AF);
	gpio_af_set(ST7796_WR_PORT,ST7796_WR_PIN_SOURCE,ST7796_WR_PIN_GPIO_AF);
	gpio_af_set(ST7796_RD_PORT,ST7796_RD_PIN_SOURCE,ST7796_RD_PIN_GPIO_AF);

	gpio_af_set(ST7796_D0_PORT,ST7796_D0_PIN_SOURCE,ST7796_D0_PIN_GPIO_AF);
	gpio_af_set(ST7796_D1_PORT,ST7796_D1_PIN_SOURCE,ST7796_D1_PIN_GPIO_AF);
	gpio_af_set(ST7796_D2_PORT,ST7796_D2_PIN_SOURCE,ST7796_D2_PIN_GPIO_AF);
	gpio_af_set(ST7796_D3_PORT,ST7796_D3_PIN_SOURCE,ST7796_D3_PIN_GPIO_AF);
	gpio_af_set(ST7796_D4_PORT,ST7796_D4_PIN_SOURCE,ST7796_D4_PIN_GPIO_AF);
	gpio_af_set(ST7796_D5_PORT,ST7796_D5_PIN_SOURCE,ST7796_D5_PIN_GPIO_AF);
	gpio_af_set(ST7796_D6_PORT,ST7796_D6_PIN_SOURCE,ST7796_D6_PIN_GPIO_AF);
	gpio_af_set(ST7796_D7_PORT,ST7796_D7_PIN_SOURCE,ST7796_D7_PIN_GPIO_AF);

	gpio_af_set(ST7796_D8_PORT,ST7796_D8_PIN_SOURCE,ST7796_D8_PIN_GPIO_AF);
	gpio_af_set(ST7796_D9_PORT,ST7796_D9_PIN_SOURCE,ST7796_D9_PIN_GPIO_AF);
	gpio_af_set(ST7796_D10_PORT,ST7796_D10_PIN_SOURCE,ST7796_D10_PIN_GPIO_AF);
	gpio_af_set(ST7796_D11_PORT,ST7796_D11_PIN_SOURCE,ST7796_D11_PIN_GPIO_AF);
	gpio_af_set(ST7796_D12_PORT,ST7796_D12_PIN_SOURCE,ST7796_D12_PIN_GPIO_AF);
	gpio_af_set(ST7796_D13_PORT,ST7796_D13_PIN_SOURCE,ST7796_D13_PIN_GPIO_AF);
	gpio_af_set(ST7796_D14_PORT,ST7796_D14_PIN_SOURCE,ST7796_D14_PIN_GPIO_AF);
	gpio_af_set(ST7796_D15_PORT,ST7796_D15_PIN_SOURCE,ST7796_D15_PIN_GPIO_AF);

	GPIO_InitStructure.mode = GPIO_MODE_AF;
	GPIO_InitStructure.otype = GPIO_OTYPE_PP;
	GPIO_InitStructure.speed = GPIO_SPEED_HIGH;
	GPIO_InitStructure.pull = GPIO_PULL_UP;

	GPIO_InitStructure.pins = ST7796_D0_PIN;
	gpio_init( ST7796_D0_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D1_PIN;
	gpio_init( ST7796_D1_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D2_PIN;
	gpio_init( ST7796_D2_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D3_PIN;
	gpio_init( ST7796_D3_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D4_PIN;
	gpio_init( ST7796_D4_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D5_PIN;
	gpio_init( ST7796_D5_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D6_PIN;
	gpio_init( ST7796_D6_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D7_PIN;
	gpio_init( ST7796_D7_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D8_PIN;
	gpio_init( ST7796_D8_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D9_PIN;
	gpio_init( ST7796_D9_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D10_PIN;
	gpio_init( ST7796_D10_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D11_PIN;
	gpio_init( ST7796_D11_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D12_PIN;
	gpio_init( ST7796_D12_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D13_PIN;
	gpio_init( ST7796_D13_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D14_PIN;
	gpio_init( ST7796_D14_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_D15_PIN;
	gpio_init( ST7796_D15_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_RD_PIN;
	gpio_init(ST7796_RD_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_WR_PIN;
	gpio_init(ST7796_WR_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_CS_PIN;
	gpio_init( ST7796_CS_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_DC_PIN;
	gpio_init( ST7796_DC_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.mode = GPIO_MODE_OUTPUT;
	GPIO_InitStructure.otype = GPIO_OTYPE_PP;
	GPIO_InitStructure.speed = GPIO_SPEED_FAST;
	GPIO_InitStructure.pull = GPIO_PULL_UP;

	GPIO_InitStructure.pins = ST7796_RST_PIN;
	gpio_init( ST7796_RST_PORT, & GPIO_InitStructure );

	GPIO_InitStructure.pins = ST7796_BK_PIN;
	gpio_init( ST7796_BK_PORT, & GPIO_InitStructure );
	ST7796_BackLed_Control(ENABLE);
}

static void ST7796_FSMC_Config ( void )
{
	fsmc_norsram_cfg_t  FSMC_NORSRAMInitStructure;
	fsmc_timing_cfg_t  readWriteTiming;

	rcc_ahb3_clock_enable(RCC_AHB3_FSMC);

	readWriteTiming.addr_setup_time      = 0x07;
	readWriteTiming.data_setup_time         = 0x0F;

	readWriteTiming.access_mode            = FSMC_ACCESS_MODE_B;

	readWriteTiming.addr_hold_time       = 0x00;

	readWriteTiming.bus_turnaround = 0x00;

	readWriteTiming.clk_div           = 0x00;

	readWriteTiming.data_latency           = 0x00;

	FSMC_NORSRAMInitStructure.bank                  = FSMC_Bank1_NORSRAMx;
	FSMC_NORSRAMInitStructure.data_addr_mux        = false;
	FSMC_NORSRAMInitStructure.mem_type            = FSMC_MEM_TYPE_NOR;
	FSMC_NORSRAMInitStructure.mem_width       = FSMC_DATA_WIDTH_16B;
	FSMC_NORSRAMInitStructure.burst_enable       = false;



	FSMC_NORSRAMInitStructure.write_enable        = true;

	FSMC_NORSRAMInitStructure.extended_mode          = false;
	FSMC_NORSRAMInitStructure.write_burst            = false;
	FSMC_NORSRAMInitStructure.read_timing = &readWriteTiming;
	FSMC_NORSRAMInitStructure.write_timing     = &readWriteTiming;

	fsmc_norsram_init( & FSMC_NORSRAMInitStructure );

	fsmc_norsram_enable( FSMC_Bank1_NORSRAMx);
}

static void ST7796_REG_Config ( void )
{
	ST7796_Write_Cmd(0X11);
	Delay_Ms(120);

	ST7796_Write_Cmd(0Xf0);
	ST7796_Write_Data(0xc3);

	ST7796_Write_Cmd(0Xf0);
	ST7796_Write_Data(0x96);

	ST7796_Write_Cmd(0X36);
	ST7796_Write_Data(0x48);

	ST7796_Write_Cmd(0X3a);
	ST7796_Write_Data(0x05);

	ST7796_Write_Cmd(0XB4);
	ST7796_Write_Data(0x01);

	ST7796_Write_Cmd(0Xe6);
	ST7796_Write_Data(0x0f);
	ST7796_Write_Data(0xf2);
	ST7796_Write_Data(0x3f);
	ST7796_Write_Data(0x4f);
	ST7796_Write_Data(0x4f);
	ST7796_Write_Data(0x28);
	ST7796_Write_Data(0x0e);
	ST7796_Write_Data(0x00);

	ST7796_Write_Cmd(0Xc5);
	ST7796_Write_Data(0x20);

	ST7796_Write_Cmd(0Xe0);
	ST7796_Write_Data(0xf0);
	ST7796_Write_Data(0x03);
	ST7796_Write_Data(0x0a);
	ST7796_Write_Data(0x11);
	ST7796_Write_Data(0x14);
	ST7796_Write_Data(0x1c);
	ST7796_Write_Data(0x3b);
	ST7796_Write_Data(0x55);
	ST7796_Write_Data(0x4a);
	ST7796_Write_Data(0x0a);
	ST7796_Write_Data(0x13);
	ST7796_Write_Data(0x14);
	ST7796_Write_Data(0x1c);
	ST7796_Write_Data(0x1f);

	ST7796_Write_Cmd(0Xe1);
	ST7796_Write_Data(0xf0);
	ST7796_Write_Data(0x03);
	ST7796_Write_Data(0x0a);
	ST7796_Write_Data(0x0c);
	ST7796_Write_Data(0x0c);
	ST7796_Write_Data(0x09);
	ST7796_Write_Data(0x36);
	ST7796_Write_Data(0x54);
	ST7796_Write_Data(0x49);
	ST7796_Write_Data(0x0f);
	ST7796_Write_Data(0x1b);
	ST7796_Write_Data(0x18);
	ST7796_Write_Data(0x1b);
	ST7796_Write_Data(0x1f);

	ST7796_Write_Cmd(0Xf0);
	ST7796_Write_Data(0x3c);

	ST7796_Write_Cmd(0Xf0);
	ST7796_Write_Data(0x69);
	Delay_Ms(120);
	ST7796_Write_Cmd(0X29);
}

void ST7796_Init ( void )
{
	ST7796_GPIO_Config ();
	ST7796_FSMC_Config ();

	ST7796_Rst ();
	ST7796_REG_Config ();

	ST7796_NativeScan();
}

void ST7796_NativeScan(void)
{
    ST7796_OpenWindow(0, 0, ST7796_LESS_PIXEL, ST7796_MORE_PIXEL);

    ST7796_Write_Cmd(0x36);
    ST7796_Write_Data(0x08);
}

void ST7796_BackLed_Control ( FunctionalState enumState )
{
	if ( enumState )
		gpio_pin_set( ST7796_BK_PORT, ST7796_BK_PIN );
	else
		gpio_pin_reset( ST7796_BK_PORT, ST7796_BK_PIN );

}

void ST7796_Rst ( void )
{
	gpio_pin_set( ST7796_RST_PORT, ST7796_RST_PIN );
	Delay_Ms(10);
	gpio_pin_reset( ST7796_RST_PORT, ST7796_RST_PIN );
	Delay_Ms(20);
	gpio_pin_set( ST7796_RST_PORT, ST7796_RST_PIN );
	Delay_Ms(20);
}

void ST7796_OpenWindow ( uint16_t usX, uint16_t usY, uint16_t usWidth, uint16_t usHeight )
{
	ST7796_Write_Cmd ( CMD_SetCoordinateX );
	ST7796_Write_Data ( usX >> 8  & 0xff);
	ST7796_Write_Data ( usX & 0xffff  );
	ST7796_Write_Data ( ( usX + usWidth - 1) >> 8  & 0xff);
	ST7796_Write_Data ( ( usX + usWidth - 1) & 0xffff);

	ST7796_Write_Cmd ( CMD_SetCoordinateY );
	ST7796_Write_Data ( usY >> 8  & 0xff);
	ST7796_Write_Data ( usY & 0xffff  );
	ST7796_Write_Data ( ( usY + usHeight - 1) >> 8 & 0xff);
	ST7796_Write_Data ( ( usY + usHeight - 1) & 0xffff);
}

void ST7796_FillColor ( uint32_t ulAmout_Point, uint16_t usColor )
{
	uint32_t i = 0;

	ST7796_Write_Cmd ( CMD_SetPixel );

	for ( i = 0; i < ulAmout_Point; i ++ )
	{

		ST7796_Write_Data ( usColor & 0xFFFF);
	}
}

void ST7796_Clear ( uint16_t usX, uint16_t usY, uint16_t usWidth, uint16_t usHeight )
{
	ST7796_OpenWindow ( usX, usY, usWidth, usHeight );

	ST7796_FillColor ( usWidth * usHeight, CurrentBackColor );

}

void LCD_SetBackColor(uint16_t Color)
{
  CurrentBackColor = Color;
}
