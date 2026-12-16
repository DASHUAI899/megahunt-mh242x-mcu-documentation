#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "bsp_delay.h"
#include "bsp_log.h"
#include "mh242x.h"
#include "flash.h"
#include "qspi_payload.h"

/* 当前 ZB25VQ128D.FLM 按明文编程，启用硬件加密会导致下载内容无法直接执行。 */
#if ENCRYPTION
#error "FLM download XIP test requires ENCRYPTION=0"
#endif

usart_reg_t * USART_TEST = USART1;

void UART_Configuration(uint32_t bound);
void RCC_ClkConfiguration(void);
void NVIC_Configuration(void);

/* QSPI Memory-Mapped 窗口中的 XIP 代码地址，由 FLM 在下载阶段完成烧录。 */
#define QSPI_XIP_CODE_START 0xD0020000U

/* flash.c 中已有的 QSPI 命令表和内存映射接口。运行时不再擦写 QSPI。 */
extern qspi_cmd_cfg_t Flash_Cmd[FLASH_CMD_MAX];
void Flash_Read_Memory_Map_Operation(qspi_cmd_cfg_t *cmd);

/* QSPI 中测试函数对应的函数指针类型。 */
typedef uint32_t (*QSPI_XIP_U32_Func)(uint32_t value);
typedef uint32_t (*QSPI_XIP_Memory_Func)(uint32_t *buffer, uint32_t count);

/* 供 QSPI 中的内存读写测试函数访问，数据仍放在内部 SRAM。 */
static uint32_t xip_buffer[32];

static void QSPI_XIP_EnableMemoryMappedMode(void)
{
	/* 使用较稳妥的 SDR 1-4-4 读模式，确认 XIP 正常后再考虑 DTR 模式。 */
	Flash_Read_Memory_Map_Operation(&Flash_Cmd[FLASH_CMD_QUAD_INOUT_FAST_READ]);

	/* 确保 QSPI 配置写入完成，并清空流水线后再从外部地址取指。 */
	__DSB();
	__ISB();
}

/*
 * Cortex-M4 默认把 0xA0000000~0xDFFFFFFF 视为不可执行的外部 Device 区域。
 * QSPI 数据读取虽然正常，但从 0xD0020000 取指会产生 IACCVIOL。
 *
 * 本函数只覆盖 payload 使用的 64KB 窗口：
 * - 地址：0xD0020000~0xD002FFFF；
 * - 类型：Normal Memory，不可缓存、不可缓冲；
 * - 权限：只读、允许执行（XN=0）。
 *
 * 选择最高编号 MPU Region，使它在区域重叠时具有最高优先级。
 */
static uint8_t QSPI_XIP_ConfigureExecutableRegion(void)
{
	uint32_t region_count;
	uint32_t region_number;
	uint32_t old_control;
	uint32_t new_control;
	uint32_t primask;

	region_count = (MPU->TYPE & MPU_TYPE_DREGION_Msk) >> MPU_TYPE_DREGION_Pos;
	if(region_count == 0U)
	{
		bsp_log_info("MPU is not present, QSPI XIP cannot be enabled\n");
		return 1U;
	}

	/* ARMv7-M MPU 的 Region 编号字段最多表示 0~15。 */
	if(region_count > 16U)
	{
		region_count = 16U;
	}
	region_number = region_count - 1U;

	/* 更新 MPU 期间暂停中断，防止异常处理在属性切换中间发生。 */
	primask = __get_PRIMASK();
	__disable_irq();
	__DMB();

	old_control = MPU->CTRL;
	MPU->CTRL = old_control & ~MPU_CTRL_ENABLE_Msk;

	ARM_MPU_SetRegion(
		ARM_MPU_RBAR(region_number, QSPI_XIP_CODE_START),
		ARM_MPU_RASR_EX(0U,
		                    ARM_MPU_AP_RO,
		                    ARM_MPU_ACCESS_NORMAL(ARM_MPU_CACHEP_NOCACHE,
		                                          ARM_MPU_CACHEP_NOCACHE,
		                                          0U),
		                    0U,
		                    ARM_MPU_REGION_SIZE_64KB));

	/*
	 * 如果工程原本没有启用 MPU，则打开 PRIVDEFENA，
	 * 使内部 Flash、SRAM 和外设仍使用 Cortex-M4 默认地址属性。
	 * 如果 MPU 原本已启用，则保留原有控制位。
	 */
	new_control = old_control | MPU_CTRL_ENABLE_Msk;
	if((old_control & MPU_CTRL_ENABLE_Msk) == 0U)
	{
		new_control |= MPU_CTRL_PRIVDEFENA_Msk;
	}
	MPU->CTRL = new_control;

	__DSB();
	__ISB();
	if(primask == 0U)
	{
		__enable_irq();
	}

	/* 重新选中该 Region，确保下面读回的 RBAR/RASR 属于 QSPI 窗口。 */
	MPU->RNR = region_number;
	bsp_log_info("MPU QSPI XIP region: %u\n", region_number);
	bsp_log_info("MPU TYPE: 0x%08X\n", MPU->TYPE);
	bsp_log_info("MPU CTRL: 0x%08X\n", MPU->CTRL);
	bsp_log_info("MPU RBAR: 0x%08X\n", MPU->RBAR);
	bsp_log_info("MPU RASR: 0x%08X\n", MPU->RASR);
	return 0U;
}

int main(void)
{	
	rcc_clocks_t clocks;
	QSPI_XIP_U32_Func minimal_test;
	QSPI_XIP_U32_Func arithmetic_test;
	QSPI_XIP_U32_Func loop_test;
	QSPI_XIP_Memory_Func memory_test;
	uint32_t result1;
	uint32_t result2;
	uint32_t result3;
	uint32_t minimal_result;
	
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

	/*
	 * QSPI 测试函数已由 Keil 在下载阶段通过 ZB25VQ128D.FLM 烧入
	 * 0xD0020000，因此运行时只需要打开 Memory-Mapped 读取模式。
	 */
	QSPI_XIP_EnableMemoryMappedMode();
	bsp_log_info("XIP payload programmed by FLM\n");

	/* Cortex-M4 必须先把 QSPI 窗口配置为允许取指的 Normal Memory。 */
	if(QSPI_XIP_ConfigureExecutableRegion() != 0U)
	{
		bsp_log_info("QSPI XIP MPU CONFIG FAIL\n");
		while(1)
		{
		}
	}

	/* 函数已直接链接到 QSPI 地址，不再计算内部镜像与外部镜像的偏移。 */
	minimal_test = QSPI_XIP_MinimalTest;
	arithmetic_test = QSPI_XIP_ArithmeticTest;
	loop_test = QSPI_XIP_LoopTest;
	memory_test = QSPI_XIP_MemoryTest;

	bsp_log_info("XIP minimal address   : 0x%08X\n", (uint32_t)minimal_test);
	bsp_log_info("XIP arithmetic address: 0x%08X\n", (uint32_t)arithmetic_test);
	bsp_log_info("XIP loop address      : 0x%08X\n", (uint32_t)loop_test);
	bsp_log_info("XIP memory address    : 0x%08X\n", (uint32_t)memory_test);

	/* 先执行完全不访问栈和常量池的最小函数。 */
	bsp_log_info("Run XIP minimal test...\n");
	minimal_result = minimal_test(0x12345678U);
	bsp_log_info("XIP minimal returned   : 0x%08X\n", minimal_result);

	/* 每次调用前后分别打印，便于确认具体在哪个外部函数内发生异常。 */
	bsp_log_info("Run XIP arithmetic test...\n");
	result1 = arithmetic_test(0x12345678U);
	bsp_log_info("XIP arithmetic returned: 0x%08X\n", result1);

	bsp_log_info("Run XIP loop test...\n");
	result2 = loop_test(1000U);
	bsp_log_info("XIP loop returned      : 0x%08X\n", result2);

	bsp_log_info("Run XIP memory test...\n");
	result3 = memory_test(xip_buffer, 31U);
	bsp_log_info("XIP memory returned    : 0x%08X\n", result3);

	bsp_log_info("XIP arithmetic: 0x%08X\n", result1);
	bsp_log_info("XIP loop      : 0x%08X\n", result2);
	bsp_log_info("XIP memory    : 0x%08X\n", result3);
	if((minimal_result == 0x12345679U) &&
	   (result1 == 0xCF82EA42U) &&
	   (result2 == 0x03D28114U) &&
	   (result3 == 0x3B3F1F1FU))
	{
		bsp_log_info("QSPI XIP TEST PASS\n");
	}
	else
	{
		bsp_log_info("QSPI XIP TEST FAIL\n");
	}
	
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

