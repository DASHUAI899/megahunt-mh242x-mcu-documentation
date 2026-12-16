#include "IIC_Config.h"

/**
  * @brief  I2C1初始化函数
  * @param  无
  * @retval 无
  */
void I2C1_Init(void)
{
	gpio_cfg_t GPIO_InitStructure;
	i2c_cfg_t I2C_InitStructure;

	// 1. 使能时钟
	rcc_ahb1_clock_enable(RCC_AHB1_GPIOB);
	rcc_apb1_clock_enable(RCC_APB1_I2C2);   // I2C1时钟

	// 2. 配置GPIO为复用功能
	GPIO_InitStructure.mode = GPIO_MODE_AF;           // 复用模式
	GPIO_InitStructure.otype = GPIO_OTYPE_OD;          // 开漏输出（I2C必需）
	GPIO_InitStructure.pull = GPIO_PULL_UP;            // 上拉电阻
	GPIO_InitStructure.speed = GPIO_SPEED_FAST;

	GPIO_InitStructure.pins = GPIO_PIN_10;
	gpio_init(GPIOB, &GPIO_InitStructure);

	GPIO_InitStructure.pins = GPIO_PIN_11;
	gpio_init(GPIOB, &GPIO_InitStructure);

	// 3. 配置GPIO复用映射
	gpio_af_set(GPIOB, GPIO_PIN_10, GPIO_AF4_I2C2);
	gpio_af_set(GPIOB, GPIO_PIN_11, GPIO_AF4_I2C2);

	// 4. 配置I2C参数
	i2c_deinit(I2C2);                                       // 先复位

	I2C_InitStructure.mode = I2C_MODE_I2C;              // I2C模式
	I2C_InitStructure.duty_cycle = I2C_DUTY_2;      // 50%占空比
	I2C_InitStructure.own_addr1 = 0x00;               // 自身地址（从机模式使用）
	I2C_InitStructure.ack_enable = true;             // 使能应答
	I2C_InitStructure.addr_mode = I2C_ADDR_7BIT; // 7位地址
	I2C_InitStructure.clock_speed = 10000;              // 10kHz 标准模式

	i2c_init(I2C2, &I2C_InitStructure);

	// 5. 使能I2C1
	i2c_enable(I2C2);
}

/**
  * @brief  I2C1发送一个字节
  * @param  addr: 从机地址
  * @param  data: 要发送的数据
  * @retval 操作状态
  */
void I2C1_SendByte(uint8_t Add,uint8_t Reg, uint8_t data)
{
	while (i2c_flag_get(I2C2, I2C_FLAG_BUSY));

	i2c_start_generate(I2C2);
	while (!i2c_event_check(I2C2, I2C_EVENT_MASTER_MODE_SELECT));
	i2c_send_7bit_addr(I2C2, Add, I2C_DIR_TX);
	while (!i2c_event_check(I2C2, I2C_EVENT_MASTER_TRANSMITTER_MODE));

	while(!(I2C2->sr1&MH_BIT(7U)));
	I2C2->dr=Reg;

	while(!(I2C2->sr1&MH_BIT(7U)));
	I2C2->dr=data;

	while(!(I2C2->sr1&MH_BIT(2U)));
	i2c_stop_generate(I2C2);
}

/**
  * @brief  I2C1读取一个字节
  * @param  addr: 从机地址
  * @retval 读取的数据
  */
uint8_t I2C1_ReadByte(uint8_t Add,uint8_t Reg)
{
	uint8_t data;

	while (i2c_flag_get(I2C2, I2C_FLAG_BUSY));

	i2c_start_generate(I2C2);
	while (!i2c_event_check(I2C2, I2C_EVENT_MASTER_MODE_SELECT));
	i2c_send_7bit_addr(I2C2, Add, I2C_DIR_TX);
	while (!i2c_event_check(I2C2, I2C_EVENT_MASTER_TRANSMITTER_MODE));

	while(!(I2C2->sr1&MH_BIT(7U)));
	I2C2->dr=Reg;

	i2c_start_generate(I2C2);
	while (!i2c_event_check(I2C2, I2C_EVENT_MASTER_MODE_SELECT));
	i2c_send_7bit_addr(I2C2, Add, I2C_DIR_RX);
	while (!i2c_event_check(I2C2, I2C_EVENT_MASTER_RECEIVER_MODE));

	i2c_ack_disable(I2C2);
	i2c_stop_generate(I2C2);
    
    // 读取数据
    while (!i2c_event_check(I2C2, I2C_EVENT_MASTER_BYTE_RECEIVED));
    data = i2c_data_recv(I2C2);
    
    // 重新使能应答
    i2c_ack_enable(I2C2);
    
    return data;
}
