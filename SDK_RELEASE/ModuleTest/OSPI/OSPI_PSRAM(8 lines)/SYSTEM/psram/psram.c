#include "psram.h"
#include "mh242x.h"
#include "bsp_delay.h"
#include "bsp_log.h"

void OSPI_Indirect_Operation(ospi_cmd_cfg_t* cmd, uint32_t addr, uint8_t *buf, uint32_t len,uint32_t timeout)
{
	if(cmd->dmode != OSPI_DMODE_NONE)
	{
		if(len == 0)//数据最小长度为1
			len = 1;
		if(cmd->fmode == OSPI_FMODE_INDIRECT_WRITE)
			ospi_data_length_set(len - 1);
		else
		{
			if(len & 0x01)
				ospi_data_length_set(len);
			else
			{
				if(OSPI->cr1 & OSPI_CR1_PRE_DATA_MASK)
					ospi_data_length_set(len - 1);
				else
					ospi_data_length_set(len + 1);
			}
		}
	}
	
	OSPI->cr1 = (OSPI->cr1 & ~0x000000FF) | (cmd->instruction & 0x000000FF);
	ospi_cmd_config(cmd);
	if(cmd->ad_mode != OSPI_ADMODE_NONE)
		ospi_address_set(addr);
	if(cmd->dmode != OSPI_DMODE_NONE)
	{
		if(cmd->fmode == OSPI_FMODE_INDIRECT_WRITE)
		{
			for(uint16_t i = 0; i < len; i += 2)
			{
				while(((OSPI->sr) & OSPI_FLAG_FT) == 0);
				ospi_send_u16(*(uint16_t *)&buf[i]);
			}
		}
		else
		{
			for(uint16_t i = 0; i < len; i++)
			{
				while(((OSPI->sr) & OSPI_FLAG_FT) == 0);
				buf[i] = ospi_recv_u8();
			}
		}
		if(cmd->fmode == OSPI_FMODE_INDIRECT_READ)
		{
			if((len & 0x01) && (OSPI->cr1 & OSPI_CR1_PRE_DATA_MASK))
				ospi_recv_u8();
			if((len & 0x01) == 0 && ((OSPI->cr1 & OSPI_CR1_PRE_DATA_MASK) ==0))
				ospi_recv_u8();
		}
	}
	while(ospi_flag_get(OSPI_FLAG_BUSY));
}

void OSPI_Auto_Polling_Operation(ospi_cmd_cfg_t *cmd, uint32_t OSPI_Match, uint32_t OSPI_Mask , uint32_t OSPI_Match_Mode, uint8_t AutoStop,uint32_t len,uint32_t addr)
{
	ospi_cmd_cfg_t _cmd = *cmd;
	_cmd.fmode = OSPI_FMODE_AUTO_POLLING;
	if(len == 0)
		len = 1;
	if((OSPI->cr & OSPI_CR_DFM_MASK) && (len & 0x01) == 1)
		len += 1;
	if(_cmd.dmode != OSPI_DMODE_NONE)
		ospi_data_length_set(len - 1);
	if(_cmd.ad_mode != OSPI_ADMODE_NONE)
		ospi_address_set(addr);
	ospi_auto_polling_config(OSPI_Match,OSPI_Mask,OSPI_Match_Mode);
	if(AutoStop)
		ospi_auto_polling_stop_enable();
	else
		ospi_auto_polling_stop_disable();
	ospi_cmd_config(&_cmd);

	while(!ospi_flag_get(OSPI_FLAG_SM));
	ospi_flag_clear(OSPI_FLAG_SM);
	if(!AutoStop)
		ospi_abort();
	while(ospi_flag_get(OSPI_FLAG_BUSY));
}

void OSPI_Read_Memory_Map_Operation(ospi_cmd_cfg_t *cmd)
{
	ospi_cmd_cfg_t _cmd = *cmd;
	_cmd.fmode       = OSPI_FMODE_MEMORY_MAPPED;//功能模式 间接写/间接读/自动轮询/内存映射
	
	ospi_cmd2_set(_cmd.instruction);
	ospi_cmd_config(&_cmd);
}

void OSPI_Write_Memory_Map_Operation(ospi_cmd_cfg_t *cmd)
{
	ospi_cmd_cfg_t _cmd = *cmd;
	_cmd.fmode       = OSPI_FMODE_INDIRECT_WRITE;//功能模式 间接写/间接读/自动轮询/内存映射
		
	ospi_rmap_wr_cmd_set(_cmd.instruction);
	ospi_write_cmd_config(&_cmd);
}



////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

ospi_cmd_cfg_t PSRAM_Cmd[PSRAM_CMD_MAX] = 
{
	/* Reset Operations */
	{OSPI_FMODE_INDIRECT_READ, OSPI_DDR_ENABLE, OSPI_DHHC_DISABLE, OSPI_SIOO_DISABLE, OSPI_DMODE_4LINE, 4,
		OSPI_ABSIZE_8BIT, OSPI_ABMODE_NONE, OSPI_ADSIZE_32BIT, OSPI_ADMODE_4LINE, OSPI_IMODE_4LINE, CMD_SYNC_READ_BURST},
	{OSPI_FMODE_INDIRECT_WRITE, OSPI_DDR_ENABLE, OSPI_DHHC_DISABLE, OSPI_SIOO_DISABLE, OSPI_DMODE_4LINE, 4,
		OSPI_ABSIZE_8BIT, OSPI_ABMODE_NONE, OSPI_ADSIZE_32BIT, OSPI_ADMODE_4LINE, OSPI_IMODE_4LINE, CMD_SYNC_WRITE_BURST},
	{OSPI_FMODE_INDIRECT_READ, OSPI_DDR_ENABLE, OSPI_DHHC_DISABLE, OSPI_SIOO_DISABLE, OSPI_DMODE_4LINE, 4,
		OSPI_ABSIZE_8BIT, OSPI_ABMODE_NONE, OSPI_ADSIZE_32BIT, OSPI_ADMODE_4LINE, OSPI_IMODE_4LINE, CMD_SYNC_READ},
	{OSPI_FMODE_INDIRECT_WRITE, OSPI_DDR_ENABLE, OSPI_DHHC_DISABLE, OSPI_SIOO_DISABLE, OSPI_DMODE_4LINE, 4,
		OSPI_ABSIZE_8BIT, OSPI_ABMODE_NONE, OSPI_ADSIZE_32BIT, OSPI_ADMODE_4LINE, OSPI_IMODE_4LINE, CMD_SYNC_WRITE},
	{OSPI_FMODE_INDIRECT_READ, OSPI_DDR_ENABLE, OSPI_DHHC_DISABLE, OSPI_SIOO_DISABLE, OSPI_DMODE_4LINE, 4,
		OSPI_ABSIZE_8BIT, OSPI_ABMODE_NONE, OSPI_ADSIZE_32BIT, OSPI_ADMODE_4LINE, OSPI_IMODE_4LINE, CMD_MODE_REG_READ},
	{OSPI_FMODE_INDIRECT_WRITE, OSPI_DDR_ENABLE, OSPI_DHHC_DISABLE, OSPI_SIOO_DISABLE, OSPI_DMODE_4LINE, 0,
		OSPI_ABSIZE_8BIT, OSPI_ABMODE_NONE, OSPI_ADSIZE_32BIT, OSPI_ADMODE_4LINE, OSPI_IMODE_4LINE, CMD_MODE_REG_WRITE},
	{OSPI_FMODE_INDIRECT_WRITE, OSPI_DDR_ENABLE, OSPI_DHHC_DISABLE, OSPI_SIOO_DISABLE, OSPI_DMODE_NONE, 1,
		OSPI_ABSIZE_8BIT, OSPI_ABMODE_NONE, OSPI_ADSIZE_32BIT, OSPI_ADMODE_4LINE, OSPI_IMODE_4LINE, CMD_GLOBAL_RESET},
};


void OSPI_GPIO_Config(void)
{
	gpio_cfg_t GPIO_InitStructure;
	/* Enable GPIO clocks */
	rcc_ahb1_clock_enable(OSPIx_CLK_GPIO_CLK | OSPIx_BANK1_CS_GPIO_CLK | OSPIx_BANK1_D0_GPIO_CLK | \
		OSPIx_BANK1_D1_GPIO_CLK | OSPIx_BANK1_D2_GPIO_CLK | OSPIx_BANK1_D3_GPIO_CLK | \
		OSPIx_BANK2_D0_GPIO_CLK | OSPIx_BANK2_D1_GPIO_CLK | OSPIx_BANK2_D2_GPIO_CLK | OSPIx_BANK2_D3_GPIO_CLK | OSPIx_DQS_GPIO_CLK);
	
	/* OSPI GPIO Configuration -------------------------------------------------*/
	/* Connect OSPI pins to Alternate function */  
	gpio_af_set(OSPIx_CLK_GPIO_PORT, OSPIx_CLK_SOURCE, OSPIx_CLK_AF);
	gpio_af_set(OSPIx_BANK1_CS_GPIO_PORT, OSPIx_BANK1_CS_SOURCE, OSPIx_BANK1_CS_AF);
	gpio_af_set(OSPIx_BANK1_D0_GPIO_PORT, OSPIx_BANK1_D0_SOURCE, OSPIx_BANK1_D0_AF);
	gpio_af_set(OSPIx_BANK1_D1_GPIO_PORT, OSPIx_BANK1_D1_SOURCE, OSPIx_BANK1_D1_AF);
	gpio_af_set(OSPIx_BANK1_D2_GPIO_PORT, OSPIx_BANK1_D2_SOURCE, OSPIx_BANK1_D2_AF);
	gpio_af_set(OSPIx_BANK1_D3_GPIO_PORT, OSPIx_BANK1_D3_SOURCE, OSPIx_BANK1_D3_AF);
//	gpio_af_set(OSPIx_BANK2_CS_GPIO_PORT, OSPIx_BANK2_CS_SOURCE, OSPIx_BANK2_CS_AF);
	gpio_af_set(OSPIx_BANK2_D0_GPIO_PORT, OSPIx_BANK2_D0_SOURCE, OSPIx_BANK2_D0_AF);
	gpio_af_set(OSPIx_BANK2_D1_GPIO_PORT, OSPIx_BANK2_D1_SOURCE, OSPIx_BANK2_D1_AF);
	gpio_af_set(OSPIx_BANK2_D2_GPIO_PORT, OSPIx_BANK2_D2_SOURCE, OSPIx_BANK2_D2_AF);
	gpio_af_set(OSPIx_BANK2_D3_GPIO_PORT, OSPIx_BANK2_D3_SOURCE, OSPIx_BANK2_D3_AF);
	gpio_af_set(OSPIx_DQS_GPIO_PORT, OSPIx_DQS_SOURCE, OSPIx_DQS_AF);

	GPIO_InitStructure.mode = GPIO_MODE_AF;
	GPIO_InitStructure.speed = GPIO_SPEED_HIGH;
	GPIO_InitStructure.otype = GPIO_OTYPE_PP;
	GPIO_InitStructure.pull  = GPIO_PULL_NONE;

	GPIO_InitStructure.pins = OSPIx_CLK_PIN;
	gpio_init(OSPIx_CLK_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pull = GPIO_PULL_UP;
	GPIO_InitStructure.pins = OSPIx_BANK1_D0_PIN;
	gpio_init(OSPIx_BANK1_D0_GPIO_PORT, &GPIO_InitStructure);  

	GPIO_InitStructure.pins = OSPIx_BANK1_D1_PIN;
	gpio_init(OSPIx_BANK1_D1_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pins = OSPIx_BANK1_D2_PIN;
	gpio_init(OSPIx_BANK1_D2_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pins = OSPIx_BANK1_D3_PIN;
	gpio_init(OSPIx_BANK1_D3_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pins = OSPIx_BANK2_D0_PIN;
	gpio_init(OSPIx_BANK2_D0_GPIO_PORT, &GPIO_InitStructure);  

	GPIO_InitStructure.pins = OSPIx_BANK2_D1_PIN;
	gpio_init(OSPIx_BANK2_D1_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pins = OSPIx_BANK2_D2_PIN;
	gpio_init(OSPIx_BANK2_D2_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pins = OSPIx_BANK2_D3_PIN;
	gpio_init(OSPIx_BANK2_D3_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pins = OSPIx_DQS_PIN;
	gpio_init(OSPIx_DQS_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pull = GPIO_PULL_UP;
	GPIO_InitStructure.pins = OSPIx_BANK1_CS_PIN;
	gpio_init(OSPIx_BANK1_CS_GPIO_PORT, &GPIO_InitStructure);
	
//	GPIO_InitStructure.pins = OSPIx_BANK2_CS_PIN;
//	gpio_init(OSPIx_BANK2_CS_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.mode = GPIO_MODE_OUTPUT;
	GPIO_InitStructure.speed = GPIO_SPEED_HIGH;
	GPIO_InitStructure.otype = GPIO_OTYPE_PP;
	GPIO_InitStructure.pull  = GPIO_PULL_UP;
	GPIO_InitStructure.pins = OSPIx_RESET_PIN;
	gpio_init(OSPIx_RESET_GPIO_PORT, &GPIO_InitStructure);
	gpio_pin_set(OSPIx_RESET_GPIO_PORT,OSPIx_RESET_PIN);
}

void OSPI_Configuration(void)
{
	ospi_cfg_t  OSPI_InitStructure;
	
	OSPI_GPIO_Config();
	
	rcc_ahb3_reset_enable(RCC_AHB3_OSPI);
	rcc_ahb3_reset_disable(RCC_AHB3_OSPI);
	rcc_ahb3_clock_enable(RCC_AHB3_OSPI);

	/* Initialize OSPI ------------------------------------------------------*/
	ospi_cfg_default(&OSPI_InitStructure);
	OSPI_InitStructure.sample_shift    = OSPI_SSHIFT_NONE;//采样偏移
	OSPI_InitStructure.prescaler = 3;			           		//OSPI 预分频器值
	OSPI_InitStructure.flash_size     = 0x16;        				//闪存大小 8MByte
	OSPI_InitStructure.clock_mode    = OSPI_CKMODE_0;        	//时钟模式
	OSPI_InitStructure.cs_high_time   = OSPI_CSHT_2CYCLE;       	//芯片选择高时间
	OSPI_InitStructure.flash_select   = OSPI_FSELECT_1;            	//指定Flash
	OSPI_InitStructure.dual_flash    = OSPI_DFLASH_ENABLE;	   		//双Flash模式使能
	ospi_init(&OSPI_InitStructure);
	
	ospi_enable();
	ospi_octal_enable();
	ospi_pre_drive_disable();
	
	OSPI->dly0 = (40 << 24);
	OSPI->dly1 = 0;
	OSPI->dly2 = 0;
	OSPI->dly3 = 0;		
}

void PSRAM_Configuration(void)
{
	uint8_t Temp[4];
	uint8_t MR0;
	uint8_t MR1;
	uint8_t MR2;
//	uint8_t MR3;
//	uint8_t MR4;
	uint8_t MR8;
	
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_GLOBAL_RESET],0x00000000,NULL,0,0);
	delay_ms(1);
	
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ],0x00000000,Temp,2,0);
	MR0 = Temp[0];
	MR1 = Temp[1];
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ],0x00000002,Temp,2,0);
	MR2 = Temp[0];
//	MR3 = Temp[1];
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ],0x00000004,Temp,2,0);
//	MR4 = Temp[0];
	MR8 = Temp[1];
	
	MR8 |= 0x0F;
	Temp[0] = MR8;
	Temp[1] = 0;
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_WRITE],0x00000008,Temp,1,0);
	
	MR0 &= ~0x3F;
	MR0 |= (1 << 5) | (2 << 2);
	Temp[0] = MR0;
	Temp[1] = 0;
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_WRITE],0x00000000,Temp,1,0);
	PSRAM_Cmd[PSRAM_CMD_SYNC_READ].dummy_cycles = 9;
	PSRAM_Cmd[PSRAM_CMD_SYNC_READ_BURST].dummy_cycles = 9;
	PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ].dummy_cycles = 4;
	PSRAM_Cmd[PSRAM_CMD_SYNC_WRITE_BURST].dummy_cycles = 4;
	PSRAM_Cmd[PSRAM_CMD_SYNC_WRITE].dummy_cycles = 4;
	PSRAM_Cmd[PSRAM_CMD_MODE_REG_WRITE].dummy_cycles = 1;
	
	
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ],0x00000000,Temp,2,0);
	printf("MR0 = %02X\r\n", Temp[0]);
	printf("MR1 = %02X\r\n", Temp[1]);
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ],0x00000002,Temp,2,0);
	printf("MR2 = %02X\r\n", Temp[0]);
	printf("MR3 = %02X\r\n", Temp[1]);
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ],0x00000004,Temp,2,0);
	printf("MR4 = %02X\r\n", Temp[0]);
	printf("MR8 = %02X\r\n", Temp[1]);
	
	ospi_timeout_period_set(120 * 4);
	ospi_boundary_set(OSPI_BOUNDARY_1K);
	ospi_mmap_timeout_mode_set(OSPI_MMAP_TIMEOUT_CS_LOW);
	ospi_timeout_counter_enable();
	
	ospi_mmw_enable();
	ospi_dm_enable();
	OSPI_Write_Memory_Map_Operation(&PSRAM_Cmd[PSRAM_CMD_SYNC_WRITE]);
	OSPI_Read_Memory_Map_Operation(&PSRAM_Cmd[PSRAM_CMD_SYNC_READ]);
	ospi_pre_drive_disable();
	ospi_dqs_enable();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define OSPI_SPEED_TEST_SADDR		OSPI_XIP_ADDR
#define SPEED_TEST_LEN				0x00010000
#define SRAM_SPEED_TEST_SADDR		0x20010000

#define TIME_TYPE_US				1
#define TIME_TYPE_MS				2
#define TIME_TYPE_S					3
volatile uint32_t time_count;
void Start_Timer(void)
{
	SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
	SysTick->LOAD  = 0xFFFFFF;
	SysTick->VAL   = 0xFFFFFF;
	time_count = 0;
	SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
}

void Stop_Timer(void)
{
	SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
}

float Get_Time(uint8_t Time_Type)
{
	rcc_clocks_t Clocks;
	rcc_clocks_get(&Clocks);
	uint32_t temp = 1;
	
	if(Time_Type == TIME_TYPE_US)
		temp = Clocks.hclk / 1000000;
	else if(Time_Type == TIME_TYPE_MS)
		temp = Clocks.hclk / 1000;
	else if(Time_Type == TIME_TYPE_S)
		temp = Clocks.hclk;
	
	time_count += 1;
	uint64_t count = 0x1000000 * time_count - SysTick->VAL;
	
	return (float)count/ temp;
}


#define OSPI_M2M_DMA_CHANNEL				0U
#define OSPI_M2M_DMA_STREAM					DMA2_Stream0
#define OSPI_M2M_DMA_FLAG_TC				DMA_FLAG_TC

void OSPI_M2M_DMA_Read(uint32_t Addr,uint8_t *buf,uint32_t len)
{
	dma_cfg_t DMA_InitStructure;
	
	/* Enable DMA1/2 AHB1 clock */
	rcc_ahb1_clock_enable(RCC_AHB1_DMA2);
	
	dma_cfg_default(&DMA_InitStructure);
	dma_deinit(OSPI_M2M_DMA_STREAM);
	
	DMA_InitStructure.channel				= OSPI_M2M_DMA_CHANNEL;
	DMA_InitStructure.periph_addr	= Addr;
	DMA_InitStructure.mem0_addr		= (uint32_t)buf;	
	DMA_InitStructure.dir					= DMA_DIR_MEM_TO_MEM;
	DMA_InitStructure.periph_size	= DMA_DATA_SIZE_WORD;
	DMA_InitStructure.mem_size		= DMA_DATA_SIZE_WORD;
	DMA_InitStructure.periph_inc			= true;
	DMA_InitStructure.mem_inc				= true;
	DMA_InitStructure.mode					= DMA_MODE_NORMAL;
	DMA_InitStructure.buffer_size			= len / 4;
	DMA_InitStructure.priority				= DMA_PRIO_LOW;
	dma_init(OSPI_M2M_DMA_STREAM, &DMA_InitStructure);
	
	dma_flag_clear(OSPI_M2M_DMA_STREAM,OSPI_M2M_DMA_FLAG_TC);
	dma_enable(OSPI_M2M_DMA_STREAM);
}

uint32_t OSPI_M2M_DMA_Wait_Finish(void)
{
	while(!dma_flag_get(OSPI_M2M_DMA_STREAM,OSPI_M2M_DMA_FLAG_TC));
	return 0;
}

void BaundWidthTest(void)
{
	uint32_t test_start_address = OSPI_SPEED_TEST_SADDR;
	uint32_t test_end_address = OSPI_SPEED_TEST_SADDR + SPEED_TEST_LEN;
	float timer;	
	
	Start_Timer();
	for(uint32_t addr = test_start_address; addr < test_end_address; addr += 4)
	{
		*(volatile uint32_t *)addr;
	}
	Stop_Timer();
	timer = Get_Time(TIME_TYPE_US);
	printf("word read %dKB time = %.0f us\r\n", (test_end_address - test_start_address)/1024, timer);
	
	Start_Timer();
	for(uint32_t addr = test_start_address; addr < test_end_address; addr += 2)
	{
		*(volatile uint16_t *)addr;
	}
	Stop_Timer();
	timer = Get_Time(TIME_TYPE_US);
	printf("half word read %dKB time = %.0f us\r\n", (test_end_address - test_start_address)/1024, timer);
	
	Start_Timer();
	for(uint32_t addr = test_start_address; addr < test_end_address; addr += 1)
	{
		*(volatile uint8_t *)addr;
	}
	Stop_Timer();
	timer = Get_Time(TIME_TYPE_US);
	printf("byte read %dKB time = %.0f us\r\n", (test_end_address - test_start_address)/1024, timer);
	
	Start_Timer();
	memcpy((uint8_t *)SRAM_SPEED_TEST_SADDR, (uint8_t *)test_start_address, SPEED_TEST_LEN);
	Stop_Timer();
	timer = Get_Time(TIME_TYPE_US);
	printf("memcpy read %dKB time = %.0f us\r\n", (SPEED_TEST_LEN)/1024, timer);
	
	Start_Timer();
	OSPI_M2M_DMA_Read(test_start_address, (uint8_t *)SRAM_SPEED_TEST_SADDR, SPEED_TEST_LEN);
	OSPI_M2M_DMA_Wait_Finish();
	Stop_Timer();
	timer = Get_Time(TIME_TYPE_US);
	printf("dma m2m read %dKB time = %.0f us\r\n", (SPEED_TEST_LEN)/1024, timer);
	
	
	
	Start_Timer();
	for(uint32_t addr = test_start_address; addr < test_end_address; addr += 4)
	{
		*(volatile uint32_t *)addr = addr;
	}
	Stop_Timer();
	timer = Get_Time(TIME_TYPE_US);
	printf("word write %dKB time = %.0f us\r\n", (test_end_address - test_start_address)/1024, timer);
	
	for(uint32_t addr = test_start_address; addr < test_end_address; addr += 4)
	{
		if(*(volatile uint32_t *)addr != addr)
		{
			printf("word write check error\r\n");
			return;
		}
	}
	
	Start_Timer();
	for(uint32_t addr = test_start_address; addr < test_end_address; addr += 2)
	{
		*(volatile uint16_t *)addr = addr;
	}
	Stop_Timer();
	timer = Get_Time(TIME_TYPE_US);
	printf("half word write %dKB time = %.0f us\r\n", (test_end_address - test_start_address)/1024, timer);
	
	for(uint32_t addr = test_start_address; addr < test_end_address; addr += 2)
	{
		if(*(volatile uint16_t *)addr != (addr & 0xFFFF))
		{
			printf("half word write check error\r\n");
			return;
		}
	}
	
//	if((OSPI->cr & OSPI_CR_DFM_MASK) == 0)
	{
		Start_Timer();
		for(uint32_t addr = test_start_address; addr < test_end_address; addr += 1)
		{
			*(volatile uint8_t *)addr = addr;
		}
		Stop_Timer();
		timer = Get_Time(TIME_TYPE_US);
		printf("byte write %dKB time = %.0f us\r\n", (test_end_address - test_start_address)/1024, timer);
		
		for(uint32_t addr = test_start_address; addr < test_end_address; addr += 1)
		{
			if(*(volatile uint8_t *)addr != (addr & 0xFF))
			{
				printf("byte write check error\r\n");
				return;
			}
		}
		for(uint32_t addr = test_start_address; addr < test_end_address; addr += 4)
		{
			*(volatile uint32_t *)addr = 0;
		}
	}
	
	Start_Timer();
	memcpy((uint8_t *)test_start_address, (uint8_t *)SRAM_SPEED_TEST_SADDR, SPEED_TEST_LEN);
	Stop_Timer();
	timer = Get_Time(TIME_TYPE_US);
	printf("memcpy read %dKB time = %.0f us\r\n", (SPEED_TEST_LEN)/1024, timer);
	for(uint32_t addr = test_start_address; addr < test_end_address; addr += 4)
	{
		*(volatile uint32_t *)addr = 0;
	}
	
	Start_Timer();
	OSPI_M2M_DMA_Read(SRAM_SPEED_TEST_SADDR, (uint8_t *)test_start_address, SPEED_TEST_LEN);
	OSPI_M2M_DMA_Wait_Finish();
	Stop_Timer();
	timer = Get_Time(TIME_TYPE_US);
	printf("dma m2m read %dKB time = %.0f us\r\n", (SPEED_TEST_LEN)/1024, timer);
	for(uint32_t addr = test_start_address; addr < test_end_address; addr += 4)
	{
		*(volatile uint32_t *)addr = 0;
	}
}


uint8_t DataCheck(uint32_t addr, uint32_t data)
{
	uint8_t res = 0;
	addr &= 0xFFFFFFFC;
	uint8_t *u8WriteData = (uint8_t *)&data;
	uint16_t *u16WriteData = (uint16_t *)&data;
	
	uint8_t u8ReadData[4];
	uint16_t u16ReadData[2];
	uint32_t u32ReadData;
	
	u8ReadData[0] = *(volatile uint8_t *)(addr);
	u8ReadData[1] = *(volatile uint8_t *)(addr + 1);
	u8ReadData[2] = *(volatile uint8_t *)(addr + 2);
	u8ReadData[3] = *(volatile uint8_t *)(addr + 3);
	
	u16ReadData[0] = *(volatile uint16_t *)(addr);
	u16ReadData[1] = *(volatile uint16_t *)(addr + 2);
	
	u32ReadData = *(volatile uint32_t *)(addr);
	
	for(uint8_t i = 0; i < 4; i++)
	{
		if(u8WriteData[i] != u8ReadData[i])
		{
			printf("\r\n\t\t->>>>>>>>>>Byte Check Error : %08X : %02X != %02X\r\n", addr + i, u8WriteData[i], u8ReadData[i]);
			res = 1;
		}
	}
	for(uint8_t i = 0; i < 2; i++)
	{
		if(u16WriteData[i] != u16ReadData[i])
		{
			printf("\r\n\t\t->>>>>>>>>>Half Word Check Error : %08X : %04X != %04X\r\n", addr + (i * 2), u16WriteData[i], u16ReadData[i]);
			res = 1;
		}
	}
	
	if(data != u32ReadData)
	{
		printf("\r\n\t\t->>>>>>>>>>Word Check Error : %08X : %08X != %08X\r\n", addr, data, u32ReadData);
		res = 1;
	}
	return res;
}

void get_rand(void *buf, uint32_t len)
{
	uint8_t *_buf = buf;
	uint32_t temp = 0;
	union {
		uint32_t rng_data_u32;
		uint8_t rng_data_array[4];
	}rng_data;
	rcc_ahb2_clock_enable(RCC_AHB2_RNG);
	RNG->cr |= RNG_CR_RNGEN_MASK;
	while(len)
	{
		if(RNG->sr & RNG_SR_DRDY_MASK)
		{
			rng_data.rng_data_u32 = RNG->dr;
			temp = len > 4?4:len;
			memcpy(_buf, rng_data.rng_data_array, temp);
			len -= temp;
			_buf += temp;
		}
	}
}

#define TEST_BASE_ADDRESS	0xB0000000
#define TEST_MAX_ADDRESS	0xB0800000
#define ADDRESS_MASK		0x007FFFFF
#define TEST_PRINT_COUNT	0x00010000

#define STORAGE_READ_U8(address)	*(volatile uint8_t *)(address)
#define STORAGE_READ_U16(address)	*(volatile uint16_t *)(address)
#define STORAGE_READ_U32(address)	*(volatile uint32_t *)(address)
	
#define STORAGE_WRITE_U8(address, data)	*(volatile uint8_t *)(address) = data
#define STORAGE_WRITE_U16(address, data)	*(volatile uint16_t *)(address) = data
#define STORAGE_WRITE_U32(address, data)	*(volatile uint32_t *)(address) = data
uint8_t PSRAM_DataTest(void)
{
	uint32_t test_start_address;
	uint32_t test_end_address;
	uint32_t TestData;
	uint32_t DefaultData;
	uint32_t TempData;
	uint8_t count;
	uint32_t test_count;
	uint32_t addr;
	uint32_t index;
	printf("data write/read test\r\n");
	
	test_start_address = TEST_BASE_ADDRESS;
	test_end_address = TEST_MAX_ADDRESS;
	
	
	for(index = 0; index < 6; index++)
	{
		switch(index)
		{
			case 0:
				DefaultData = 0;
				TestData = 0xFFFFFFFF;
				break;
			case 1:
				DefaultData = 0xFFFFFFFF;
				TestData = 0;
				break;
			case 2:
				DefaultData = 0xA5A5A5A5;
				TestData = 0x5A5A5A5A;
				break;
			case 3:
				DefaultData = 0;
				get_rand(&count, 1);
				break;
			case 4:
				DefaultData = 0;
				get_rand(&count, 1);
				break;
			case 5:
				DefaultData = 0;
				TestData = 0xA55AA55A;
				get_rand(&count, 1);
				break;
		}
		if(index < 3 || index == 5)
			printf("\tbyte write %02X and check\r\n", TestData & 0xFF);
		else if(index == 3)
			printf("\tbyte write increase and check\r\n");
		else if(index == 4)
			printf("\tbyte write decrease and check\r\n");
		printf("\t\ttest address : 0x%08X - 0x%08X\r\n", test_start_address, test_end_address);
		printf("\t\tinit test data\r\n");
		for(addr = test_start_address; addr < test_end_address; addr += 4)
		{
			STORAGE_WRITE_U32(addr, DefaultData);
		}
		printf("\t\twrite and check data\r\n\t\ttesting");
		test_count = 0;
		for(addr = test_start_address; addr < test_end_address; addr += 1)
		{
			if(test_count++ > TEST_PRINT_COUNT * 4)
			{
				printf(".");
				test_count = 0;
			}
			if((addr & 0x3) == 0)
			{
				if(index == 3)
				{
					TestData = 0;
					TestData |= count++ & 0xFF;
					TestData |= (count++ & 0xFF) << 8;
					TestData |= (count++ & 0xFF) << 16;
					TestData |= (count++ & 0xFF) << 24;
				}
				else if(index == 4)
				{
					TestData = 0;
					TestData |= count-- & 0xFF;
					TestData |= (count-- & 0xFF) << 8;
					TestData |= (count-- & 0xFF) << 16;
					TestData |= (count-- & 0xFF) << 24;
				}
				STORAGE_WRITE_U8(addr, TestData & 0xFF);
				TempData = (DefaultData & 0xFFFFFF00) | (TestData & 0x000000FF);
			}
			else if((addr & 0x3) == 1)
			{
				STORAGE_WRITE_U8(addr, (TestData >> 8) & 0xFF);
				TempData = (DefaultData & 0xFFFF0000) | (TestData & 0x0000FFFF);
				
			}
			else if((addr & 0x3) == 2)
			{
				STORAGE_WRITE_U8(addr, (TestData >> 16) & 0xFF);
				TempData = (DefaultData & 0xFF000000) | (TestData & 0x00FFFFFF);
				
			}
			else if((addr & 0x3) == 3)
			{
				STORAGE_WRITE_U8(addr, (TestData >> 24) & 0xFF);
				TempData = TestData;
			}
			if(DataCheck(addr, TempData))
			{
				printf("\r\nTest Error\r\n");
				return 1;
			}
		}
		printf("\r\n\t\ttest ok\r\n");
		
		if(index < 3 || index == 5)
			printf("\thalf word write %04X and check\r\n", TestData & 0xFFFF);
		else if(index == 3)
			printf("\thalf word write increase and check\r\n");
		else if(index == 4)
			printf("\thalf word write decrease and check\r\n");
		printf("\t\ttest address : 0x%08X - 0x%08X\r\n", test_start_address, test_end_address);
		printf("\t\tinit test data\r\n");
		for(addr = test_start_address; addr < test_end_address; addr += 4)
		{
			STORAGE_WRITE_U32(addr, DefaultData);
		}
		printf("\t\twrite and check data\r\n\t\ttesting");
		test_count = 0;
		for(addr = test_start_address; addr < test_end_address; addr += 2)
		{
			if(test_count++ > TEST_PRINT_COUNT * 2)
			{
				printf(".");
				test_count = 0;
			}
			if((addr & 0x2) == 0)
			{
				if(index == 3)
				{
					TestData = 0;
					TestData |= count++ & 0xFF;
					TestData |= (count++ & 0xFF) << 8;
					TestData |= (count++ & 0xFF) << 16;
					TestData |= (count++ & 0xFF) << 24;
				}
				else if(index == 4)
				{
					TestData = 0;
					TestData |= count-- & 0xFF;
					TestData |= (count-- & 0xFF) << 8;
					TestData |= (count-- & 0xFF) << 16;
					TestData |= (count-- & 0xFF) << 24;
				}
				
				STORAGE_WRITE_U16(addr, (TestData >> 0) & 0xFFFF);
				TempData = (DefaultData & 0xFFFF0000) | (TestData & 0x0000FFFF);
			}
			else
			{
				STORAGE_WRITE_U16(addr, (TestData >> 16) & 0xFFFF);
				TempData = TestData;
			}
			if(DataCheck(addr, TempData))
			{
				printf("\r\nTest Error\r\n");
				return 1;
			}
		}
		printf("\r\n\t\ttest ok\r\n");
		
		if(index < 3 || index == 5)
			printf("\tword write %08X and check\r\n", TestData);
		else if(index == 3)
			printf("\tword write increase and check\r\n");
		else if(index == 4)
			printf("\tword write decrease and check\r\n");
		printf("\t\ttest address : 0x%08X - 0x%08X\r\n", test_start_address, test_end_address);
		printf("\t\tinit test data\r\n");
		for(addr = test_start_address; addr < test_end_address; addr += 4)
		{
			STORAGE_WRITE_U32(addr, DefaultData);
		}
		printf("\t\twrite and check data\r\n\t\ttesting");
		test_count = 0;
		for(addr = test_start_address; addr < test_end_address; addr += 4)
		{
			if(test_count++ > TEST_PRINT_COUNT)
			{
				printf(".");
				test_count = 0;
			}
			if(index == 3)
			{
				TestData = 0;
				TestData |= count++ & 0xFF;
				TestData |= (count++ & 0xFF) << 8;
				TestData |= (count++ & 0xFF) << 16;
				TestData |= (count++ & 0xFF) << 24;
			}
			else if(index == 4)
			{
				TestData = 0;
				TestData |= count-- & 0xFF;
				TestData |= (count-- & 0xFF) << 8;
				TestData |= (count-- & 0xFF) << 16;
				TestData |= (count-- & 0xFF) << 24;
			}
			STORAGE_WRITE_U32(addr, TestData);
			TempData = TestData;
				
			if(DataCheck(addr, TempData))
			{
				printf("\r\nTest Error\r\n");
				return 1;
			}
		}
		printf("\r\n\t\ttest ok\r\n");
	}
	
	printf("\trandom addr/data byte/half word/word write and check\r\n");
	printf("\t\twrite and check data\r\n\t\ttesting");
	test_count = 0;
	for(uint32_t i = 0; i < TEST_PRINT_COUNT * 16; i++)
	{
		if(test_count++ > TEST_PRINT_COUNT)
		{
			printf(".");
			test_count = 0;
		}
		get_rand(&addr, 4);
		get_rand(&TestData, 4);
		get_rand(&index, 4);
		index %= 3;
		addr &= ADDRESS_MASK;
		addr |= TEST_BASE_ADDRESS;
		
		if((OSPI->cr & OSPI_CR_DFM_MASK) && (index == 0))
		{
			continue;
		}
		if(index == 0)
		{
			DefaultData = STORAGE_READ_U32(addr & 0xFFFFFFFC);
			if((addr & 0x3) == 0)
			{
				STORAGE_WRITE_U8(addr, (TestData) & 0xFF);
				TempData = (DefaultData & 0xFFFFFF00) | (TestData & 0x000000FF);
			}
			else if((addr & 0x3) == 1)
			{
				STORAGE_WRITE_U8(addr, (TestData >> 8) & 0xFF);
				TempData = (DefaultData & 0xFFFF00FF) | (TestData & 0x0000FF00);
				
			}
			else if((addr & 0x3) == 2)
			{
				STORAGE_WRITE_U8(addr, (TestData >> 16) & 0xFF);
				TempData = (DefaultData & 0xFF00FFFF) | (TestData & 0x00FF0000);
				
			}
			else if((addr & 0x3) == 3)
			{
				STORAGE_WRITE_U8(addr, (TestData >> 24) & 0xFF);
				TempData = (DefaultData & 0x00FFFFFF) | (TestData & 0xFF000000);
			}
			if(DataCheck(addr, TempData))
			{
				printf("\r\nTest Error\r\n");
				return 1;
			}
		}
		else if(index == 1)
		{
			addr &= 0xFFFFFFFE;
			DefaultData = STORAGE_READ_U32(addr & 0xFFFFFFFC);
			if((addr & 0x2) == 0)
			{
				STORAGE_WRITE_U16(addr, (TestData >> 0) & 0xFFFF);
				TempData = (DefaultData & 0xFFFF0000) | (TestData & 0x0000FFFF);
			}
			else
			{
				STORAGE_WRITE_U16(addr, (TestData >> 16) & 0xFFFF);
				TempData = (TestData & 0xFFFF0000) | (DefaultData & 0x0000FFFF);
			}
			if(DataCheck(addr, TempData))
			{
				printf("\r\nTest Error\r\n");
				return 1;
			}
		}
		else
		{
			addr &= 0xFFFFFFFC;
			
			STORAGE_WRITE_U32(addr, TestData);
			TempData = TestData;
				
			if(DataCheck(addr, TempData))
			{
				printf("\r\nTest Error\r\n");
				return 1;
			}
		}
	}
	printf("\r\n\t\ttest ok\r\n");
	
	
	printf("Test OK\r\n");
	return 0;
}

