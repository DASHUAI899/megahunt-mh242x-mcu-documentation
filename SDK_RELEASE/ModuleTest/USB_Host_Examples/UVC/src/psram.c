#include "psram.h"
#include "mh242x.h"

static void OSPI_Indirect_Operation(ospi_cmd_cfg_t* cmd, uint32_t addr, uint8_t *buf, uint32_t len)
{
	if(cmd->dmode != OSPI_DMODE_NONE)
	{
		if(len == 0)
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

static void OSPI_Read_Memory_Map_Operation(ospi_cmd_cfg_t *cmd)
{
	ospi_cmd_cfg_t _cmd = *cmd;
	_cmd.fmode       = OSPI_FMODE_MEMORY_MAPPED;

	ospi_cmd2_set(_cmd.instruction);
	ospi_cmd_config(&_cmd);
}

static void OSPI_Write_Memory_Map_Operation(ospi_cmd_cfg_t *cmd)
{
	ospi_cmd_cfg_t _cmd = *cmd;
	_cmd.fmode       = OSPI_FMODE_INDIRECT_WRITE;

	ospi_rmap_wr_cmd_set(_cmd.instruction);
	ospi_write_cmd_config(&_cmd);
}

static ospi_cmd_cfg_t PSRAM_Cmd[PSRAM_CMD_MAX] =
{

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

static void OSPI_GPIO_Config(void)
{
	gpio_cfg_t GPIO_InitStructure;

	rcc_ahb1_clock_enable(OSPIx_CLK_GPIO_CLK | OSPIx_BANK1_CS_GPIO_CLK | OSPIx_BANK1_D0_GPIO_CLK | \
		OSPIx_BANK1_D1_GPIO_CLK | OSPIx_BANK1_D2_GPIO_CLK | OSPIx_BANK1_D3_GPIO_CLK | \
		OSPIx_BANK2_D0_GPIO_CLK | OSPIx_BANK2_D1_GPIO_CLK | OSPIx_BANK2_D2_GPIO_CLK | OSPIx_BANK2_D3_GPIO_CLK | OSPIx_DQS_GPIO_CLK);

	gpio_af_set(OSPIx_CLK_GPIO_PORT, OSPIx_CLK_SOURCE, OSPIx_CLK_AF);
	gpio_af_set(OSPIx_BANK1_CS_GPIO_PORT, OSPIx_BANK1_CS_SOURCE, OSPIx_BANK1_CS_AF);
	gpio_af_set(OSPIx_BANK1_D0_GPIO_PORT, OSPIx_BANK1_D0_SOURCE, OSPIx_BANK1_D0_AF);
	gpio_af_set(OSPIx_BANK1_D1_GPIO_PORT, OSPIx_BANK1_D1_SOURCE, OSPIx_BANK1_D1_AF);
	gpio_af_set(OSPIx_BANK1_D2_GPIO_PORT, OSPIx_BANK1_D2_SOURCE, OSPIx_BANK1_D2_AF);
	gpio_af_set(OSPIx_BANK1_D3_GPIO_PORT, OSPIx_BANK1_D3_SOURCE, OSPIx_BANK1_D3_AF);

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

	ospi_cfg_default(&OSPI_InitStructure);
	OSPI_InitStructure.sample_shift    = OSPI_SSHIFT_NONE;
	OSPI_InitStructure.prescaler = 1;
	OSPI_InitStructure.flash_size     = 0x16;
	OSPI_InitStructure.clock_mode    = OSPI_CKMODE_0;
	OSPI_InitStructure.cs_high_time   = OSPI_CSHT_2CYCLE;
	OSPI_InitStructure.flash_select   = OSPI_FSELECT_1;
	OSPI_InitStructure.dual_flash    = OSPI_DFLASH_ENABLE;
	ospi_init(&OSPI_InitStructure);

	ospi_enable();
	ospi_octal_enable();
	ospi_pre_drive_disable();

	OSPI->dly0 = (16 << 24);
	OSPI->dly1 = 0;
	OSPI->dly2 = 0;
	OSPI->dly3 = 0;
}

void PSRAM_Configuration(void)
{
    volatile uint32_t timeout = 0x100000;
	uint8_t Temp[4];
	uint8_t MR0;

	uint8_t MR8;

	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_GLOBAL_RESET],0x00000000,0,0);
	while (--timeout);

	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ],0x00000000,Temp,2);
	MR0 = Temp[0];

	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ],0x00000002,Temp,2);

	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ],0x00000004,Temp,2);

	MR8 = Temp[1];

	MR8 |= 0x0F;
	Temp[0] = MR8;
	Temp[1] = 0;
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_WRITE],0x00000008,Temp,1);

	MR0 &= ~0x3F;
	MR0 |= (1 << 5) | (2 << 2);
	Temp[0] = MR0;
	Temp[1] = 0;
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_WRITE],0x00000000,Temp,1);
	PSRAM_Cmd[PSRAM_CMD_SYNC_READ].dummy_cycles = 9;
	PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ].dummy_cycles = 4;
	PSRAM_Cmd[PSRAM_CMD_SYNC_WRITE].dummy_cycles = 4;
	PSRAM_Cmd[PSRAM_CMD_MODE_REG_WRITE].dummy_cycles = 1;

	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ],0x00000000,Temp,2);
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ],0x00000002,Temp,2);
	OSPI_Indirect_Operation(&PSRAM_Cmd[PSRAM_CMD_MODE_REG_READ],0x00000004,Temp,2);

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
