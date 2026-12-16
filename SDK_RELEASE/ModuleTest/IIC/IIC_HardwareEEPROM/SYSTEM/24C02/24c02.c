#include "24c02.h"
#include "bsp_delay.h"
#include "bsp_log.h"

/**********************************************************************************
* 文件名称: 24C02.c                                                              *
* 文件简述：24C02驱动程序（硬件 I2C 版本）                                        *
* 创建日期：2017.08.30（V1.0 软件I2C）；2026.10.16（V2.0 硬件I2C）                *
* 版    本：V2.0                                                                 *
* 作    者：Clever                                                               *
* 说    明：使用 MH242x 硬件 I2C1（SCL=PB8，SDA=PB9）与 24C02 读写操作，           *
*           参考 MH22xx ModuleDemo/IIC 硬件 I2C 例程：事件检查 + 超时保护 + 分页写 *
**********************************************************************************/

static __IO uint32_t I2CTimeout = I2CT_LONG_TIMEOUT;
static uint32_t I2C_TIMEOUT_UserCallback(uint8_t errorCode);

/*******************************************************************************
*************************以下为硬件 I2C 底层配置********************************
*******************************************************************************/
// I2C GPIO 配置：SCL/SDA 配置为复用开漏模式
static void I2C_GPIO_Config(void)
{
	gpio_cfg_t  GPIO_InitStructure;

	/* 使能 GPIO 端口时钟与 I2C 外设时钟 */
	rcc_ahb1_clock_enable(EEPROM_I2C_GPIO_CLK);
	rcc_apb1_clock_enable(EEPROM_I2C_CLK);

	/* I2C 引脚必须为复用开漏模式，并开启内部上拉 */
	GPIO_InitStructure.mode = GPIO_MODE_AF;
	GPIO_InitStructure.otype = GPIO_OTYPE_OD;         // 开漏输出
	GPIO_InitStructure.pull = GPIO_PULL_UP;           // 上拉
	GPIO_InitStructure.speed = GPIO_SPEED_FAST;

	GPIO_InitStructure.pins = EEPROM_I2C_SCL_PIN;
	gpio_init(EEPROM_I2C_SCL_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.pins = EEPROM_I2C_SDA_PIN;
	gpio_init(EEPROM_I2C_SDA_PORT, &GPIO_InitStructure);

	/* 复用功能映射 */
	gpio_af_set(EEPROM_I2C_SCL_PORT, EEPROM_I2C_SCL_SOURCE, EEPROM_I2C_AF);
	gpio_af_set(EEPROM_I2C_SDA_PORT, EEPROM_I2C_SDA_SOURCE, EEPROM_I2C_AF);
}

// I2C 工作模式配置
static void I2C_Mode_Configu(void)
{
	i2c_cfg_t  I2C_InitStructure;

	/* 先复位 I2C 外设，清除可能的残留状态 */
	i2c_deinit(EEPROM_I2Cx);

	I2C_InitStructure.mode = I2C_MODE_I2C;
	I2C_InitStructure.duty_cycle = I2C_DUTY_2;     // 快速模式下 Tlow/Thigh = 2
	I2C_InitStructure.own_addr1 = 0x0A;              // 主机模式，本机地址无实际意义
	I2C_InitStructure.ack_enable = true;            // 使能应答
	I2C_InitStructure.addr_mode = I2C_ADDR_7BIT;  // 7 位地址
	I2C_InitStructure.clock_speed = EEPROM_I2C_SPEED;   // 通信速率

	i2c_init(EEPROM_I2Cx, &I2C_InitStructure);

	i2c_enable(EEPROM_I2Cx);
}

// 初始化 24c02 的硬件 I2C 接口
void AT24C02_Init(void)
{
	I2C_GPIO_Config();
	I2C_Mode_Configu();
}

/*******************************************************************************
*************************以下为 EEPROM 24C02 读写操作***************************
*******************************************************************************/
/****************************************************************************
* 名    称: uint32_t AT24C02_PageWrite(u8 *pBuffer, u8 WriteAddr, u8 NumByteToWrite)
* 功    能：页写，向 EEPROM 连续写入不超过一页(8字节)的数据
* 入口参数：pBuffer: 数据缓冲区首地址
            WriteAddr: 起始字节地址 0~255
            NumByteToWrite: 写入字节数(须在同一页内)
* 返回参数：1: 成功  0: 超时失败
* 说    明：24C02 每页 8 字节，一次连续写入不能跨页，跨页须分多次写
****************************************************************************/
static uint32_t AT24C02_PageWrite(u8* pBuffer, u8 WriteAddr, u8 NumByteToWrite)
{
	/* 等待总线空闲 */
	I2CTimeout = I2CT_LONG_TIMEOUT;
	while(i2c_flag_get(EEPROM_I2Cx, I2C_FLAG_BUSY))
	{
		if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(0);
	}

	/* 起始条件 */
	i2c_start_generate(EEPROM_I2Cx);
	I2CTimeout = I2CT_FLAG_TIMEOUT;
	while(!i2c_event_check(EEPROM_I2Cx, I2C_EVENT_MASTER_MODE_SELECT))          // EV5
	{
		if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(1);
	}

	/* 发送器件地址（写方向） */
	i2c_send_7bit_addr(EEPROM_I2Cx, AT24C02_ADDR_W, I2C_DIR_TX);
	I2CTimeout = I2CT_FLAG_TIMEOUT;
	while(!i2c_event_check(EEPROM_I2Cx, I2C_EVENT_MASTER_TRANSMITTER_MODE))  // EV6
	{
		if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(2);
	}

	/* 发送字地址 */
	i2c_data_send(EEPROM_I2Cx, WriteAddr);
	I2CTimeout = I2CT_FLAG_TIMEOUT;
	while(!i2c_event_check(EEPROM_I2Cx, I2C_EVENT_MASTER_BYTE_TRANSMITTED))     // EV8_2
	{
		if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(3);
	}

	/* 连续发送数据 */
	while(NumByteToWrite--)
	{
		i2c_data_send(EEPROM_I2Cx, *pBuffer++);
		I2CTimeout = I2CT_FLAG_TIMEOUT;
		while(!i2c_event_check(EEPROM_I2Cx, I2C_EVENT_MASTER_BYTE_TRANSMITTED))
		{
			if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(4);
		}
	}

	/* 停止条件 */
	i2c_stop_generate(EEPROM_I2Cx);

	return 1;
}

/****************************************************************************
* 名    称: uint32_t AT24C02_WaitStandbyState(void)
* 功    能：等待 EEPROM 内部写周期结束（应答轮询）
* 入口参数：无
* 返回参数：1: 成功  0: 超时失败
* 说    明：写周期(最长约5ms)内 EEPROM 不响应总线，用 起始条件+器件地址
*           反复探测，收到 ACK 说明内部写完成，可以开始下一次读写
****************************************************************************/
static uint32_t AT24C02_WaitStandbyState(void)
{
	volatile uint16_t SR1_Tmp = 0;

	I2CTimeout = I2CT_LONG_TIMEOUT;
	do
	{
		/* 起始条件 */
		i2c_start_generate(EEPROM_I2Cx);
		/* 读 SR1 再发地址，用于清除 SB 标志 */
		SR1_Tmp = ((EEPROM_I2Cx)->sr1);
		/* 发送器件地址（写方向） */
		i2c_send_7bit_addr(EEPROM_I2Cx, AT24C02_ADDR_W, I2C_DIR_TX);

		if((I2CTimeout--) == 0)
		{
			i2c_flag_clear(EEPROM_I2Cx, I2C_FLAG_AF);
			i2c_stop_generate(EEPROM_I2Cx);
			return I2C_TIMEOUT_UserCallback(5);
		}
	}while(!(((EEPROM_I2Cx)->sr1) & 0x0002));      // 等待 ACK

	/* 清除 AF 标志并发送停止条件 */
	i2c_flag_clear(EEPROM_I2Cx, I2C_FLAG_AF);
	i2c_stop_generate(EEPROM_I2Cx);

	return 1;
}

/****************************************************************************
* 名    称: void AT24C02_Read(u8 ReadAddr, u8 *pBuffer, u8 ReadNum)
* 功    能：从AT24C02里面的指定地址开始读出指定个数的数据(一次连续读)
* 入口参数：ReadAddr: 开始读出的地址  0~255
            pBuffer : 数据数组首地址
            ReadNum : 要读出数据的个数
* 返回参数：无
* 说    明：先以写方式发送字地址(伪写)，再重新起始后连续读；
           每个字节返回ACK，最后一个字节返回NACK并发送停止条件
****************************************************************************/
void AT24C02_Read(u8 ReadAddr, u8 *pBuffer, u8 ReadNum)
{
	if(ReadNum == 0) return;

	/* 等待总线空闲 */
	I2CTimeout = I2CT_LONG_TIMEOUT;
	while(i2c_flag_get(EEPROM_I2Cx, I2C_FLAG_BUSY))
	{
		if((I2CTimeout--) == 0) { I2C_TIMEOUT_UserCallback(6); return; }
	}

	/* 第一阶段：以写模式发送要读取的字地址 */
	i2c_start_generate(EEPROM_I2Cx);
	I2CTimeout = I2CT_FLAG_TIMEOUT;
	while(!i2c_event_check(EEPROM_I2Cx, I2C_EVENT_MASTER_MODE_SELECT))
	{
		if((I2CTimeout--) == 0) { I2C_TIMEOUT_UserCallback(7); return; }
	}

	i2c_send_7bit_addr(EEPROM_I2Cx, AT24C02_ADDR_W, I2C_DIR_TX);
	I2CTimeout = I2CT_FLAG_TIMEOUT;
	while(!i2c_event_check(EEPROM_I2Cx, I2C_EVENT_MASTER_TRANSMITTER_MODE))
	{
		if((I2CTimeout--) == 0) { I2C_TIMEOUT_UserCallback(8); return; }
	}

	i2c_data_send(EEPROM_I2Cx, ReadAddr);
	I2CTimeout = I2CT_FLAG_TIMEOUT;
	while(!i2c_event_check(EEPROM_I2Cx, I2C_EVENT_MASTER_BYTE_TRANSMITTED))
	{
		if((I2CTimeout--) == 0) { I2C_TIMEOUT_UserCallback(9); return; }
	}

	/* 第二阶段：重新起始，以读模式访问 */
	i2c_start_generate(EEPROM_I2Cx);
	I2CTimeout = I2CT_FLAG_TIMEOUT;
	while(!i2c_event_check(EEPROM_I2Cx, I2C_EVENT_MASTER_MODE_SELECT))
	{
		if((I2CTimeout--) == 0) { I2C_TIMEOUT_UserCallback(10); return; }
	}

	i2c_send_7bit_addr(EEPROM_I2Cx, AT24C02_ADDR_W, I2C_DIR_RX);
	I2CTimeout = I2CT_FLAG_TIMEOUT;
	while(!i2c_event_check(EEPROM_I2Cx, I2C_EVENT_MASTER_RECEIVER_MODE))
	{
		if((I2CTimeout--) == 0) { I2C_TIMEOUT_UserCallback(11); return; }
	}

	/* 连续读取数据：除最后一个字节外均返回ACK，最后一个字节返回NACK并发送停止条件 */
	while(ReadNum)
	{
		if(ReadNum == 1)
		{
			i2c_ack_disable(EEPROM_I2Cx);
			i2c_stop_generate(EEPROM_I2Cx);
		}

		I2CTimeout = I2CT_FLAG_TIMEOUT;
		while(!i2c_event_check(EEPROM_I2Cx, I2C_EVENT_MASTER_BYTE_RECEIVED))    // EV7
		{
			if((I2CTimeout--) == 0)
			{
				i2c_ack_enable(EEPROM_I2Cx);
				I2C_TIMEOUT_UserCallback(12);
				return;
			}
		}

		*pBuffer++ = i2c_data_recv(EEPROM_I2Cx);
		ReadNum--;
	}

	/* 恢复应答，准备下一次通信 */
	i2c_ack_enable(EEPROM_I2Cx);
}

/****************************************************************************
* 名    称: u8 AT24C02_ReadByte(u8 ReadAddr)
* 功    能：在AT24C02指定地址读出一个数据
* 入口参数：ReadAddr：要读取数据所在的地址
* 返回参数：读到的8位数据
* 说    明：
****************************************************************************/
u8 AT24C02_ReadByte(u8 ReadAddr)
{
	u8 receivedata = 0;

	AT24C02_Read(ReadAddr, &receivedata, 1);

	return receivedata;
}

/****************************************************************************
* 名    称: void AT24C02_Write(u8 WriteAddr, u8 *pBuffer, u8 WriteNum)
* 功    能：从AT24C02里面的指定地址开始写入指定个数的数据
* 入口参数：WriteAddr: 开始写入的地址  0~255
            pBuffer  : 数据数组首地址
            WriteNum : 要写入数据的个数
* 返回参数：无
* 说    明：按页(8字节)拆分写入，每次页写后等待 EEPROM 内部写周期结束
****************************************************************************/
void AT24C02_Write(u8 WriteAddr, u8 *pBuffer, u8 WriteNum)
{
	u8 count = 0;

	if(WriteNum == 0) return;

	/* 到当前页尾还能连续写入的字节数 */
	count = AT24C02_PAGE_SIZE - (WriteAddr % AT24C02_PAGE_SIZE);

	if(WriteNum <= count)
	{
		/* 本次数据不跨页，一次写完 */
		AT24C02_PageWrite(pBuffer, WriteAddr, WriteNum);
		AT24C02_WaitStandbyState();
	}
	else
	{
		/* 先写满当前页剩余部分 */
		AT24C02_PageWrite(pBuffer, WriteAddr, count);
		AT24C02_WaitStandbyState();
		pBuffer   += count;
		WriteAddr += count;
		WriteNum  -= count;

		/* 中间按整页写入 */
		while(WriteNum > AT24C02_PAGE_SIZE)
		{
			AT24C02_PageWrite(pBuffer, WriteAddr, AT24C02_PAGE_SIZE);
			AT24C02_WaitStandbyState();
			pBuffer   += AT24C02_PAGE_SIZE;
			WriteAddr += AT24C02_PAGE_SIZE;
			WriteNum  -= AT24C02_PAGE_SIZE;
		}

		/* 剩余的尾部数据 */
		if(WriteNum != 0)
		{
			AT24C02_PageWrite(pBuffer, WriteAddr, WriteNum);
			AT24C02_WaitStandbyState();
		}
	}
}

/****************************************************************************
* 名    称: void AT24C02_WriteByte(u8 WriteAddr,u8 WriteData)
* 功    能：在AT24C02指定地址写入一个数据
* 入口参数：WriteAddr：要写入数据所在的地址
            WriteData: 要写入的数据
* 返回参数：
* 说    明：
****************************************************************************/
void AT24C02_WriteByte(u8 WriteAddr, u8 DataToWrite)
{
	AT24C02_PageWrite(&DataToWrite, WriteAddr, 1);
	AT24C02_WaitStandbyState();
}

/****************************************************************************
* 名    称: u8 AT24C02_Test(void)
* 功    能：测试AT24C02是否正常
* 入口参数：无
* 返回参数：返回1:检测失败
            返回0:检测成功
* 说    明：
****************************************************************************/
u8 AT24C02_Test(void)
{
	u8 Testdata;
	Testdata = AT24C02_ReadByte(255);   // 如果开机测试，已有值无需再次写入
	if(Testdata == 0XAB) return 0;
	else
	{
		AT24C02_WriteByte(255, 0XAB);
		Testdata = AT24C02_ReadByte(255);
		if(Testdata == 0XAB) return 0;
	}
	return 1;
}

/****************************************************************************
* 名    称: static uint32_t I2C_TIMEOUT_UserCallback(uint8_t errorCode)
* 功    能：通信超时处理
* 入口参数：errorCode：错误代码，用来定位是哪个环节出错
* 返回参数：返回0，表示操作失败
* 说    明：
****************************************************************************/
static uint32_t I2C_TIMEOUT_UserCallback(uint8_t errorCode)
{
	bsp_log_info("I2C 等待超时! errorCode = %d\n", errorCode);

	return 0;
}
