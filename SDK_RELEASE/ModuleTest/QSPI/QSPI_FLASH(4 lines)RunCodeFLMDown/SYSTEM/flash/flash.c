#include "flash.h"

void Flash_Indirect_Operation(qspi_cmd_cfg_t* cmd, uint32_t addr, uint8_t *buf, uint32_t len,uint32_t timeout)
{
	if(cmd->dmode != QSPI_DMODE_NONE)
		qspi_data_length_set(len - 1);
	qspi_cmd_config(cmd);
	
	if(cmd->ad_mode != QSPI_ADMODE_NONE)
		qspi_address_set(addr);
	
	if(cmd->dmode != QSPI_DMODE_NONE)
	{
		if(cmd->fmode == QSPI_FMODE_INDIRECT_WRITE)
		{
			for(uint16_t i = 0; i < len; i++)
			{
				while(((QUADSPI->sr) & QSPI_FLAG_FT) == 0)
				{
					;
				}
				qspi_send_u8(buf[i]);
			}
		}
		else
		{
			for(uint16_t i = 0; i < len; i++)
			{
				while(((QUADSPI->sr) & QSPI_FLAG_FT) == 0)
				{
					;
				}
				buf[i] = qspi_recv_u8();
			}
		}
	}
	while(qspi_flag_get(QSPI_FLAG_BUSY));
}

void Flash_Auto_Polling_Operation(qspi_cmd_cfg_t *cmd, uint32_t QSPI_Match, uint32_t QSPI_Mask , uint32_t QSPI_Match_Mode, uint8_t AutoStop,uint32_t len,uint32_t addr)
{
	qspi_cmd_cfg_t _cmd = *cmd;
	_cmd.fmode = QSPI_FMODE_AUTO_POLLING;
	if(len == 0)
		len = 1;
	if(_cmd.dmode != QSPI_DMODE_NONE)
		qspi_data_length_set(len - 1);
	if(_cmd.ad_mode != QSPI_ADMODE_NONE)
		qspi_address_set(addr);
	qspi_auto_polling_config(QSPI_Match,QSPI_Mask,QSPI_Match_Mode);
	if(AutoStop)
		qspi_auto_polling_stop_enable();
	else
		qspi_auto_polling_stop_disable();
	qspi_cmd_config(&_cmd);

	while(!qspi_flag_get(QSPI_FLAG_SM));
	qspi_flag_clear(QSPI_FLAG_SM);
	if(!AutoStop)
		qspi_abort();
	while(qspi_flag_get(QSPI_FLAG_BUSY));
}

void Flash_Read_Memory_Map_Operation(qspi_cmd_cfg_t *cmd)
{
	qspi_cmd_cfg_t _cmd = *cmd;
	_cmd.fmode = QSPI_FMODE_MEMORY_MAPPED;
	qspi_cmd_config(&_cmd);
}

void Flash_Write_Memory_Map_Operation(qspi_cmd_cfg_t *cmd)
{
	qspi_cmd_cfg_t _cmd = *cmd;
	_cmd.fmode = QSPI_FMODE_MEMORY_MAPPED;
	qspi_mmw_enable();
	qspi_write_cmd_config(&_cmd);
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

qspi_cmd_cfg_t Flash_Cmd[FLASH_CMD_MAX] = 
{
	/* Reset Operations */
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, RESET_ENABLE_CMD},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, RESET_MEMORY_CMD},
	
	/* Write Enable Operations */
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, WRITE_ENABLE_CMD},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, WRITE_DISABLE_CMD},
	
	/* Register Operations */
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, READ_STATUS_REG_CMD1},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, WRITE_STATUS_REG_CMD1},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, READ_STATUS_REG_CMD2},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, WRITE_STATUS_REG_CMD2},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, READ_STATUS_REG_CMD3},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, WRITE_STATUS_REG_CMD3},
	
	/* Identification Operations */
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, READ_ID_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, READ_ID_CMD2},
	
	/* Low Power Mode */
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 24,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, WAKEUP_CMD},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, DEEP_SLEEP_CMD},
	
	/* 4-byte Address Mode Operations */
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, ENTER_4_BYTE_ADDR_MODE_CMD},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, EXIT_4_BYTE_ADDR_MODE_CMD},
	
	/* Read Operations */
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, READ_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_ENABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 6,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, FAST_READ_DTR_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_32BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, READ_4_BYTE_ADDR_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 8,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, FAST_READ_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 8,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_32BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, FAST_READ_4_BYTE_ADDR_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_2LINE, 8,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, DUAL_OUT_FAST_READ_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_2LINE, 8,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_2LINE, QSPI_IMODE_1LINE, DUAL_INOUT_FAST_READ_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_2LINE, 4,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_32BIT, QSPI_ADMODE_2LINE, QSPI_IMODE_1LINE, DUAL_INOUT_FAST_READ_4_BYTE_ADDR_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_4LINE, 8,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, QUAD_OUT_FAST_READ_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_4LINE, 10,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_4LINE, QSPI_IMODE_1LINE, QUAD_INOUT_FAST_READ_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_4LINE, 6,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_32BIT, QSPI_ADMODE_4LINE, QSPI_IMODE_1LINE, QUAD_INOUT_FAST_READ_4_BYTE_ADDR_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_ENABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_4LINE, 8,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_4LINE, QSPI_IMODE_1LINE, QUAD_INOUT_FAST_READ_DTR_CMD},
	{QSPI_FMODE_INDIRECT_READ, QSPI_DDR_ENABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_4LINE, 6,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_32BIT, QSPI_ADMODE_4LINE, QSPI_IMODE_1LINE, QUAD_INOUT_FAST_READ_4_BYTE_ADDR_DDR_CMD},
	
	/* Erase Operations */
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, SECTOR_ERASE_CMD},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, BLOCK32_ERASE_CMD},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, BLOCK_ERASE_CMD},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, CHIP_ERASE_CMD},
	
	/* Program Operations */
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_1LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, PAGE_PROG_CMD},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_4LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_1LINE, QSPI_IMODE_1LINE, QUAD_IN_FAST_PROG_CMD},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_4LINE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_4LINE, QSPI_IMODE_1LINE, QUAD_PROG_CMD},
	
	/* QPI Operations */
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, MXIC_ENTER_QUAD_CMD},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_4LINE, MXIC_EXIT_QUAD_CMD},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_1LINE, ZBIT_ENTER_QUAD_CMD},
	{QSPI_FMODE_INDIRECT_WRITE, QSPI_DDR_DISABLE, QSPI_DHHC_DISABLE, QSPI_SIOO_DISABLE, QSPI_DMODE_NONE, 0,
		QSPI_ABSIZE_8BIT, QSPI_ABMODE_NONE, QSPI_ADSIZE_24BIT, QSPI_ADMODE_NONE, QSPI_IMODE_4LINE, ZBIT_EXIT_QUAD_CMD},
};


void QSPI_GPIO_Config(void)
{
	gpio_cfg_t GPIO_InitStructure;
	/* Enable GPIO clocks */
	rcc_ahb1_clock_enable(QSPIx_CLK_GPIO_CLK | QSPIx_CS_GPIO_CLK | QSPIx_D0_GPIO_CLK | \
		QSPIx_D1_GPIO_CLK | QSPIx_D2_GPIO_CLK | QSPIx_D3_GPIO_CLK);

	/* QSPI GPIO Configuration -------------------------------------------------*/
	/* Connect QSPI pins to Alternate function */  
	gpio_af_set(QSPIx_CLK_GPIO_PORT, QSPIx_CLK_SOURCE, QSPIx_CLK_AF);
	gpio_af_set(QSPIx_CS_GPIO_PORT, QSPIx_CS_SOURCE, QSPIx_CS_AF);
	gpio_af_set(QSPIx_D0_GPIO_PORT, QSPIx_D0_SOURCE, QSPIx_D0_AF);
	gpio_af_set(QSPIx_D1_GPIO_PORT, QSPIx_D1_SOURCE, QSPIx_D1_AF);
	gpio_af_set(QSPIx_D2_GPIO_PORT, QSPIx_D2_SOURCE, QSPIx_D2_AF);
	gpio_af_set(QSPIx_D3_GPIO_PORT, QSPIx_D3_SOURCE, QSPIx_D3_AF);

	GPIO_InitStructure.mode = GPIO_MODE_AF;
	GPIO_InitStructure.speed = GPIO_SPEED_HIGH;
	GPIO_InitStructure.otype = GPIO_OTYPE_PP;
	GPIO_InitStructure.pull  = GPIO_PULL_NONE;

	GPIO_InitStructure.pins = QSPIx_CLK_PIN;
	gpio_init(QSPIx_CLK_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pull = GPIO_PULL_UP;
	GPIO_InitStructure.pins = QSPIx_D0_PIN;
	gpio_init(QSPIx_D0_GPIO_PORT, &GPIO_InitStructure);  

	GPIO_InitStructure.pins = QSPIx_D1_PIN;
	gpio_init(QSPIx_D1_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pins = QSPIx_D2_PIN;
	gpio_init(QSPIx_D2_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pins = QSPIx_D3_PIN;
	gpio_init(QSPIx_D3_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pull = GPIO_PULL_UP;
	GPIO_InitStructure.pins = QSPIx_CS_PIN;
	gpio_init(QSPIx_CS_GPIO_PORT, &GPIO_InitStructure);
}

void QSPI_Configuration(void)
{
	qspi_cfg_t  QSPI_InitStructure;
	
	QSPI_GPIO_Config();
	
	rcc_ahb3_reset_enable(RCC_AHB3_QSPI);
	rcc_ahb3_reset_disable(RCC_AHB3_QSPI);
	rcc_ahb3_clock_enable(RCC_AHB3_QSPI);

	/* Initialize QSPI ------------------------------------------------------*/
	qspi_cfg_default(&QSPI_InitStructure);
	QSPI_InitStructure.sample_shift    = QSPI_SSHIFT_NONE;//采样偏移
	QSPI_InitStructure.prescaler = 1;			           //QSPI 预分频器值
	QSPI_InitStructure.flash_size     = 0x18;  /*1M Byte*/         	//闪存大小
	QSPI_InitStructure.clock_mode    = QSPI_CKMODE_0;         //时钟模式
	QSPI_InitStructure.cs_high_time   = QSPI_CSHT_2CYCLE;       //芯片选择高时间
	qspi_init(&QSPI_InitStructure);

	qspi_enable();
	
	QUADSPI->dly0 = (6 << 24);
}

void FLASH_Configuration(void)
{
	uint8_t Flash_ID[4];
	uint8_t Temp_Buf[4];
	uint16_t Test_Len;
	
	Test_Len = 2;
	
	qspi_cmd_config(&Flash_Cmd[ZBIT_FLASH_CMD_EXIT_QUAD_CMD]);
	while(qspi_flag_get(QSPI_FLAG_BUSY));
	
	qspi_cmd_config(&Flash_Cmd[FLASH_CMD_RESET_ENABLE]);
	while(qspi_flag_get(QSPI_FLAG_BUSY));
	qspi_cmd_config(&Flash_Cmd[FLASH_CMD_RESET_MEMORY]);
	while(qspi_flag_get(QSPI_FLAG_BUSY));
	delay_ms(1);
	
	Flash_Indirect_Operation(&Flash_Cmd[FLASH_CMD_READ_ID], 0, Flash_ID, Test_Len, 0);
	printf("%02X %02X \r\n", Flash_ID[0], Flash_ID[1]);
	
	Test_Len = 1;
	Flash_Indirect_Operation(&Flash_Cmd[FLASH_CMD_READ_STATUS3],0,Temp_Buf,Test_Len,0);
	Temp_Buf[0] = 0x71;
	Flash_Indirect_Operation(&Flash_Cmd[FLASH_CMD_WRITE_ENABLE],0,NULL,0,0);
	Flash_Indirect_Operation(&Flash_Cmd[FLASH_CMD_WRITE_STATUS3],0,Temp_Buf,Test_Len,0);
	Flash_Auto_Polling_Operation(&Flash_Cmd[FLASH_CMD_READ_STATUS1],0x00000000,0x00000101,QSPI_PMM_AND,true,Test_Len,0);
	
	Temp_Buf[0] = 0x02;
	Flash_Indirect_Operation(&Flash_Cmd[FLASH_CMD_WRITE_ENABLE],0,NULL,0,0);
	Flash_Indirect_Operation(&Flash_Cmd[FLASH_CMD_WRITE_STATUS2],0,Temp_Buf,Test_Len,0);
	Flash_Auto_Polling_Operation(&Flash_Cmd[FLASH_CMD_READ_STATUS1],0x00000000,0x00000101,QSPI_PMM_AND,true,Test_Len,0);
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define TIME_TYPE_COUNT				0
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

#define QSPI_M2M_DMA_CHANNEL				0U
#define QSPI_M2M_DMA_STREAM					DMA2_Stream0
#define QSPI_M2M_DMA_FLAG_TC				DMA_FLAG_TC

void QSPI_M2M_DMA_Read(uint32_t Addr,uint8_t *buf,uint32_t len)
{
	dma_cfg_t DMA_InitStructure;
	
	/* Enable DMA1/2 AHB1 clock */
	rcc_ahb1_clock_enable(RCC_AHB1_DMA2);
	
	dma_cfg_default(&DMA_InitStructure);
	dma_deinit(QSPI_M2M_DMA_STREAM);
	
	DMA_InitStructure.channel				= QSPI_M2M_DMA_CHANNEL;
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
	dma_init(QSPI_M2M_DMA_STREAM, &DMA_InitStructure);
	
	dma_flag_clear(QSPI_M2M_DMA_STREAM,QSPI_M2M_DMA_FLAG_TC);
	dma_enable(QSPI_M2M_DMA_STREAM);
}

uint32_t QSPI_M2M_DMA_Wait_Finish(void)
{
	while(!dma_flag_get(QSPI_M2M_DMA_STREAM,QSPI_M2M_DMA_FLAG_TC));
	return 0;
}

#define QSPI_SPEED_TEST_SADDR		QSPI_XIP_ADDR
#define SPEED_TEST_LEN				0x00010000
#define SRAM_SPEED_TEST_SADDR		0x20010000
void BaundWidthTest(void)
{
	uint32_t test_start_address = QSPI_SPEED_TEST_SADDR;
	uint32_t test_end_address = QSPI_SPEED_TEST_SADDR + SPEED_TEST_LEN;
	float timer;
	
	printf("DDR Mode\n");
	Flash_Read_Memory_Map_Operation(&Flash_Cmd[FLASH_CMD_QUAD_INOUT_FAST_READ_DTR]);//FLASH_CMD_QUAD_INOUT_FAST_READ_DTR//FLASH_CMD_QUAD_INOUT_FAST_READ
	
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
	QSPI_M2M_DMA_Read(test_start_address, (uint8_t *)SRAM_SPEED_TEST_SADDR, SPEED_TEST_LEN);
	QSPI_M2M_DMA_Wait_Finish();
	Stop_Timer();
	timer = Get_Time(TIME_TYPE_US);
	printf("dma m2m read %dKB time = %.0f us\r\n", (SPEED_TEST_LEN)/1024, timer);
}

#define STORAGE_READ_U8(address)	*(volatile uint8_t *)(address)
#define STORAGE_READ_U16(address)	*(volatile uint16_t *)(address)
#define STORAGE_READ_U32(address)	*(volatile uint32_t *)(address)

#define STORAGE_TEST_BASE_ADDRESS	QSPI_XIP_ADDR
#define STORAGE_TEST_MAX_ADDRESS	(QSPI_XIP_ADDR + 0x10000)
#define STORAGE_ADDRESS_MASK		0x0000FFFF
#define TEST_PRINT_COUNT			0x00000100
uint8_t STORAGE_ERASE(uint32_t s_address, uint32_t e_address)
{
	uint16_t Test_Len;
	uint32_t sector_size;
	
	Test_Len = 1;
	sector_size = 0x1000;
	s_address &= 0x00FFF000;
	e_address &= 0x00FFF000;
	
	for(uint32_t addr = s_address; addr <= e_address; addr += sector_size)
	{
		Flash_Indirect_Operation(&Flash_Cmd[FLASH_CMD_WRITE_ENABLE],0,NULL,0,0);
		Flash_Indirect_Operation(&Flash_Cmd[FLASH_CMD_SECTOR_ERASE],addr & 0x00FFFFFF,NULL,2,0);
		Flash_Auto_Polling_Operation(&Flash_Cmd[FLASH_CMD_READ_STATUS1],0x00000000,0x00000101,QSPI_PMM_AND,true,Test_Len,0);
	}
	return 0;
}

uint8_t STORAGE_WRITE(uint32_t address,uint8_t *data, uint32_t len)
{
	uint16_t Test_Len;
	uint32_t write_size, write_max_size;
	address &= 0x00FFFFFF;
	write_max_size = 0x100;
	Test_Len = 1;
	
	for(uint32_t pos = 0; pos < len; pos += write_size)
	{
		if(pos != 0)
		{
			write_size = len - pos;
			if(write_size > write_max_size)
				write_size = write_max_size;
		}
		else
		{
			write_size = write_max_size - (address - (address & ~(write_max_size - 1)));
			if(write_size > len)
				write_size = len;
		}
		Flash_Indirect_Operation(&Flash_Cmd[FLASH_CMD_WRITE_ENABLE],0,NULL,0,0);
		
#if ENCRYPTION
		QUADSPI->CR1 |= BIT(25);//开启加密，编程开启加密
		Flash_Indirect_Operation(&Flash_Cmd[FLASH_CMD_PAGE_PROG],address + pos,&data[pos],write_size,0);
		QUADSPI->CR1 &= ~BIT(25);//关闭加密，轮训判断标志关闭加密
		
		Flash_Auto_Polling_Operation(&Flash_Cmd[FLASH_CMD_READ_STATUS1],0x00000000,0x00000101,QSPI_PMM_AND,true,Test_Len,0);
		QUADSPI->CR1 |= BIT(25);//开启加密，后续读取执行开启加密
#else
		Flash_Indirect_Operation(&Flash_Cmd[FLASH_CMD_PAGE_PROG],address + pos,&data[pos],write_size,0);
		Flash_Auto_Polling_Operation(&Flash_Cmd[FLASH_CMD_READ_STATUS1],0x00000000,0x00000101,QSPI_PMM_AND,true,Test_Len,0);
#endif
	}
	return 0;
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

uint8_t write_buf[0x1000];
uint8_t FLASH_DataTest(void)
{
	#define CHECK_CMD			FLASH_CMD_QUAD_INOUT_FAST_READ
	uint32_t test_start_address;
	uint32_t test_end_address;
	uint8_t TestData;
	uint32_t DefaultData;
	uint8_t count;
	uint32_t test_count;
	uint32_t addr;
	uint32_t index;
	uint8_t write_data;
	
	printf("data write/read test\r\n");
	qspi_abort();

	test_start_address = STORAGE_TEST_BASE_ADDRESS;
	test_end_address = (STORAGE_TEST_MAX_ADDRESS - STORAGE_TEST_BASE_ADDRESS) / 2 + STORAGE_TEST_BASE_ADDRESS;
	
	for(index = 0; index < 6; index++)
	{
		switch(index)
		{
			case 0:
				DefaultData = 0xFFFFFFFF;
				TestData = 0;
				break;
			case 1:
				DefaultData = 0xFFFFFFFF;
				TestData = 0xA5;
				break;
			case 2:
				DefaultData = 0xFFFFFFFF;
				TestData = 0x5A;
				break;
			case 3:
				DefaultData = 0;
				break;
			case 4:
				DefaultData = 0;
				break;
			case 5:
				DefaultData = 0xFFFFFFFF;
				TestData = 0xA5;
				break;
		}
		if(index < 3 || index == 5)
			printf("\twrite %02X and check\r\n", TestData);
		else if(index == 3)
			printf("\twrite increase and check\r\n");
		else if(index == 4)
			printf("\tword write decrease and check\r\n");
		
		printf("\t\ttest address : 0x%08X - 0x%08X\r\n", STORAGE_TEST_BASE_ADDRESS, STORAGE_TEST_MAX_ADDRESS);
		printf("\t\tinit test data\r\n");
		if(STORAGE_ERASE(STORAGE_TEST_BASE_ADDRESS, STORAGE_TEST_MAX_ADDRESS))
		{
			printf("Test Error\r\n");
			return 1;
		}
		printf("\t\tcheck init data\r\n");
		Flash_Read_Memory_Map_Operation(&Flash_Cmd[CHECK_CMD]);
		for(addr = STORAGE_TEST_BASE_ADDRESS; addr < STORAGE_TEST_MAX_ADDRESS; addr += 4)
		{
			uint32_t data = *(uint32_t *)addr;
			if(data != 0xFFFFFFFF)
			{
				printf("\r\n\t\t->>>>>>>>>>Check Error : %08X : %08X != %08X\r\n", addr, 0xFFFFFFFF, data);
				printf("\r\n\t\t->>>>>>>>>>Check Error : %08X : %08X != %08X\r\n", addr, 0xFFFFFFFF, *(uint32_t *)addr);
				printf("\r\n\t\t->>>>>>>>>>Check Error : %08X : %08X != %08X\r\n", addr, 0xFFFFFFFF, *(uint32_t *)addr);
				printf("\r\nTest Error\r\n");
				qspi_abort();
				return 1;
			}
		}
		qspi_abort();
		printf("\t\twrite test data\r\n\t\ttesting");
		test_count = 0;
		get_rand(&count, 1);
		uint32_t write_len;
		for(uint32_t pos = 0; pos < test_end_address - test_start_address; pos += write_len)
		{
			write_len = test_end_address - test_start_address - pos;
			if(write_len > sizeof(write_buf))
				write_len = sizeof(write_buf);
			for(uint32_t i = 0; i < write_len; i++)
			{
				if(index == 3)
				{
					write_buf[i] = (count + test_count) & 0xFF;
				}
				else if(index == 4)
				{
					write_buf[i] = (count - test_count) & 0xFF;
				}
				else if(index == 5)
				{
					uint8_t temp = i & 7;
					if(temp == 0 || temp == 3 || temp == 5 || temp == 6)
						write_buf[i] = TestData;
					else
						write_buf[i] = ~TestData;
				}
				else
					write_buf[i] = TestData;
				test_count++;
			}
			
			if(STORAGE_WRITE(test_start_address + pos, write_buf, write_len))
			{
				printf("\r\nTest Error\r\n");
				return 1;
			}
		}
		
		printf("\r\n\t\tcheck test data\r\n");
		test_count = 0;
		Flash_Read_Memory_Map_Operation(&Flash_Cmd[CHECK_CMD]);
		for(addr = test_start_address; addr < test_end_address; addr += 4)
		{
			uint32_t data;
			uint32_t write_data;
			if(index == 3)
			{
				write_data = (count + test_count) & 0xFF;
				test_count++;
				write_data |= ((count + test_count) & 0xFF) << 8;
				test_count++;
				write_data |= ((count + test_count) & 0xFF) << 16;
				test_count++;
				write_data |= ((count + test_count) & 0xFF) << 24;
				test_count++;
			}
			else if(index == 4)
			{
				write_data = (count - test_count) & 0xFF;
				test_count++;
				write_data |= ((count - test_count) & 0xFF) << 8;
				test_count++;
				write_data |= ((count - test_count) & 0xFF) << 16;
				test_count++;
				write_data |= ((count - test_count) & 0xFF) << 24;
				test_count++;
			}
			else if(index == 5)
			{
				if(addr & 4)
					write_data = 0x5AA5A55A;
				else
					write_data = 0xA55A5AA5;
			}
			else
			{
				write_data = TestData | (TestData << 8) | (TestData << 16) | (TestData << 24);
			}
			data = *(uint32_t *)addr;
			if(data!= write_data)
			{
				printf("\r\n\t\t->>>>>>>>>>Word Check Error : %08X : %08X != %08X\r\n", addr, write_data, data);
				printf("\r\nTest Error\r\n");
				qspi_abort();
				return 1;
			}
		}
		test_count = 0;
		for(addr = test_start_address; addr < test_end_address; addr += 2)
		{
			uint16_t data;
			uint16_t write_data;
			if(index == 3)
			{
				write_data = (count + test_count) & 0xFF;
				test_count++;
				write_data |= ((count + test_count) & 0xFF) << 8;
				test_count++;
			}
			else if(index == 4)
			{
				write_data = (count - test_count) & 0xFF;
				test_count++;
				write_data |= ((count - test_count) & 0xFF) << 8;
				test_count++;
			}
			else if(index == 5)
			{
				uint8_t temp = addr & 6;
				if(temp == 0 || temp == 6)
					write_data = 0x5AA5;
				else
					write_data = 0xA55A;
			}
			else
			{
				write_data = TestData | (TestData << 8);
			}
			data = *(uint16_t *)addr;
			if(data!= write_data)
			{
				printf("\r\n\t\t->>>>>>>>>>HalfWord Check Error : %08X : %04X != %04X\r\n", addr, write_data, data);
				printf("\r\nTest Error\r\n");
				qspi_abort();
				return 1;
			}
		}
		test_count = 0;
		for(addr = test_start_address; addr < test_end_address; addr += 1)
		{
			uint8_t data;
			uint8_t write_data;
			if(index == 3)
			{
				write_data = (count + test_count) & 0xFF;
			}
			else if(index == 4)
			{
				write_data = (count - test_count) & 0xFF;
			}
			else if(index == 5)
			{
				uint8_t temp = addr & 7;
				if(temp == 0 || temp == 3 || temp == 5 || temp == 6)
					write_data = TestData;
				else
					write_data = ~TestData;
			}
			else
			{
				write_data = TestData;
			}
			data = *(uint8_t *)addr;
			if(data!= write_data)
			{
				printf("\r\n\t\t->>>>>>>>>>Byte Check Error : %08X : %02X != %02X\r\n", addr, write_data, data);
				printf("\r\nTest Error\r\n");
				qspi_abort();
				return 1;
			}
			test_count++;
		}
		qspi_abort();
		printf("\t\ttest ok\r\n");
	}

	printf("\trandom addr/data byte/half word/word write and check\r\n");
	printf("\t\twrite and check data\r\n\t\ttesting");
	test_count = 0;
	for(uint32_t i = 0; i < TEST_PRINT_COUNT; i++)
	{
		if(++test_count % (TEST_PRINT_COUNT / 8) == 0)
			printf(".");
		get_rand(&addr, 4);
		get_rand(&index, 4);
		index &= sizeof(write_buf) - 1;
		addr &= STORAGE_ADDRESS_MASK;
		addr |= STORAGE_TEST_BASE_ADDRESS;
		get_rand(&write_buf, index);
		
		Flash_Read_Memory_Map_Operation(&Flash_Cmd[CHECK_CMD]);
		for(uint32_t i = 0; i < index; i++)
		{
			*(volatile uint8_t *)(addr + i);

		}
		qspi_abort();

		if(STORAGE_WRITE(addr, write_buf, index))
		{
			printf("\r\nTest Error\r\n");
			return 1;
		}
	}
	printf("\r\n\t\ttest ok\r\n");
	
	printf("Test OK\r\n");
	return 0;
}

