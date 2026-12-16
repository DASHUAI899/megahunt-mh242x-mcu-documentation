#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "bsp_delay.h"
#include "bsp_log.h"
#include "mh242x.h"
#include "can_obd.h"



static void bsp_usart_init(uint32_t baudrate);
static void bsp_clock_init(void);

uint8_t GetCmd(void);

static void KEY_Configuration(void);

can_reg_t *CANx = CAN1;//选择CAN1 or CAN2
uint8_t FDFLAG = 0;  //0:CAN   1:CANFD
uint8_t ClearWarning = 0;  

int main(void)
{	
	uint8_t get_cmd=0;
	
	rcc_clocks_t clocks;
	
	bsp_clock_init();
	
	delay_init();
	
	
	bsp_usart_init(115200);
	KEY_Configuration();
	
	rcc_clocks_get(&clocks);
	bsp_log_info("\n");
	bsp_log_info("SYSCLK: %3.1fMhz, HCLK: %3.1fMhz, PCLK1: %3.1fMhz, PCLK2: %3.1fMhz\n", \
	(float)clocks.sysclk/1000000, (float)clocks.hclk/1000000, \
	(float)clocks.pclk1/1000000, (float)clocks.pclk2 / 1000000);
	
	printf("==================================================\r\n");
	printf("  MH OBD-II 全自动诊断仪\r\n");
	printf("  支持：Mode01~0A + 全部PID + DTC故障码 + VIN\r\n");
	printf("==================================================\r\n");

	/***选择CAN模块***/
	printf("  \r\n请选择CAN模块.    1:CAN1（PB8 PB9）   2:CAN2(PB12 PB13)\r\n");
	get_cmd = GetCmd();
	if(get_cmd == '1') 
	{
		CANx = CAN1; printf("  CAN模块：CAN1 \r\n");
	}
	else if(get_cmd == '2') 
	{
		CANx = CAN2;  printf("  CAN模块：CAN2 \r\n");
	}
	else
	{
		printf("  输入错误 \r\n");
	}	
	
	/***选择硬件接口***/
	printf("  \r\n请选择CAN接口类型.    1:CAN   2:CANFD\r\n");
	get_cmd = GetCmd();
	if(get_cmd == '2') 
	{
		FDFLAG = 1; printf("  CAN接口类型：CANFD \r\n");
	}
	else if(get_cmd == '1') 
	{
		FDFLAG = 0; printf("  CAN接口类型：CAN \r\n");
	}
	else
	{
		printf("  输入错误 \r\n");
	}
	
	/***CAN1初始化***/
	CAN1_OBD_Init();
	
	/***CAN2初始化***/
	CAN2_OBD_Init();
	
	while(1)
	{
		// ===================== 【1】Mode01 实时传感器数据 =====================
    printf("\r\n[1] 读取实时传感器数据...\r\n");

    OBD_GetPID(0x05); delay_ms(300);  // 冷却液温度
    OBD_GetPID(0x0C); delay_ms(300);  // 发动机转速
    OBD_GetPID(0x0D); delay_ms(300);  // 车速
    OBD_GetPID(0x0F); delay_ms(300);  // 进气温度
    OBD_GetPID(0x10); delay_ms(300);  // 进气流量 MAF
    OBD_GetPID(0x11); delay_ms(300);  // 节气门位置
    OBD_GetPID(0x04); delay_ms(300);  // 发动机负荷
    OBD_GetPID(0x2F); delay_ms(300);  // 燃油液位
    OBD_GetPID(0x42); delay_ms(300);  // 系统电压
    OBD_GetPID(0x5C); delay_ms(300);  // 机油温度
    OBD_GetPID(0x1F); delay_ms(300);  // 发动机运行时间

    // ===================== 【2】Mode03 存储故障码 =====================
    printf("\r\n[2] 读取存储故障码...\r\n");
    OBD_ReadDTC();
    delay_ms(500);

    // ===================== 【3】Mode07 待定故障码 =====================
    printf("\r\n[3] 读取待定故障码...\r\n");
    OBD_ReadPendingDTC();
    delay_ms(500);

    // ===================== 【4】Mode0A 永久故障码 =====================
    printf("\r\n[4] 读取永久故障码...\r\n");
    OBD_ReadPermDTC();
    delay_ms(500);

    // ===================== 【5】Mode09 车辆信息 VIN =====================
    printf("\r\n[5] 读取车辆VIN码...\r\n");
    OBD_ReadVehicleInfo();
    delay_ms(800);

    // ===================== 【6】Mode02 冻结帧 =====================
    printf("\r\n[6] 读取故障冻结帧...\r\n");
    OBD_ReadFreezeFrame();
    delay_ms(500);

    // ===================== 【7】Mode06 系统监控测试 =====================
    printf("\r\n[7] 读取系统监控数据...\r\n");
    OBD_ReadMonitorTest();
    delay_ms(500);

    // ===================== 【8】Mode04 按键清除故障码 =====================
    // 功能：通过按键 → 清除故障码, 中断里检测处理
   

    printf("\r\n============ 一轮检测完成 ============\r\n");
    delay_ms(1000);
		
	}
}

//清除警告信息
void ClearWarn(void)
{
	printf("\r\n=============================\r\n");
	printf("       开始清除故障码...\r\n");
	printf("=============================\r\n");

	OBD_ClearDTC();  // 发送 Mode 04 清除指令

	// 清除后延时，让ECU完成复位
	delay_ms(1500);

	printf("\r\n=============================\r\n");
	printf("       故障码清除完成\r\n");
	printf("=============================\r\n");
}

//按键引脚初始化
static void KEY_Configuration(void)
{
    gpio_cfg_t gpio_cfg;
    exti_cfg_t exti_cfg;

    rcc_ahb1_clock_enable(RCC_AHB1_GPIOA);
    rcc_apb2_clock_enable(RCC_APB2_SYSCFG);

    gpio_cfg_default(&gpio_cfg);
    gpio_cfg.pins = GPIO_PIN_4;
    gpio_cfg.mode = GPIO_MODE_INPUT;
    gpio_cfg.pull = GPIO_PULL_UP;
    gpio_init(GPIOA, &gpio_cfg);

    syscfg_exti_line_config(SYSCFG_EXTI_PORT_A, 4);

    exti_cfg_default(&exti_cfg);
    exti_cfg.line    = EXTI_LINE_4;
    exti_cfg.mode    = EXTI_MODE_INTERRUPT;
    exti_cfg.trigger = EXTI_TRIG_FALLING;
    exti_cfg.enable  = true;
    exti_init(&exti_cfg);

    nvic_irq_enable(EXTI4_IRQn, 2, 0);
}

void EXTI4_IRQHandler(void)
{
    if (exti_it_flag_get(EXTI_LINE_4)) {
        delay_ms(20);
        if (!gpio_pin_read(GPIOA, GPIO_PIN_4)) {
            ClearWarning = 1;
        }
        exti_it_flag_clear(EXTI_LINE_4);
    }
}

uint8_t GetCmd(void)
{
    while (!usart_flag_get(USART1, USART_FLAG_RXNE)) {
    }
    return (uint8_t)usart_data_recv(USART1);
}

static void bsp_clock_init(void)
{
    rcc_pll_cfg_t pll_cfg;

    rcc_deinit();

    rcc_hse_enable();
    rcc_flag_wait(RCC_FLAG_HSERDY, true);

    rcc_pll_disable();
    rcc_flag_wait(RCC_FLAG_PLLRDY, false);

    FLASH->acr = FLASH_ACR_LATENCY_7WS;

    rcc_pll_cfg_default(&pll_cfg);
    pll_cfg.source = RCC_PLL_SRC_HSE;
    pll_cfg.m      = 25;
    pll_cfg.n      = 480;
    pll_cfg.p      = 2;
    pll_cfg.q      = 2;
    rcc_pll_config(&pll_cfg);

    rcc_pll_enable();
    rcc_flag_wait(RCC_FLAG_PLLRDY, true);

    rcc_hclk_prescaler_set(RCC_HCLK_DIV1);
    rcc_pclk1_prescaler_set(RCC_PCLK_DIV2);
    rcc_pclk2_prescaler_set(RCC_PCLK_DIV1);
    rcc_sysclk_source_set(RCC_SYSCLK_SRC_PLL);

    rcc_lsi_enable();
    rcc_flag_wait(RCC_FLAG_LSIRDY, true);
    rcc_hsi_enable();
    rcc_flag_wait(RCC_FLAG_HSIRDY, true);
}

static void bsp_usart_init(uint32_t baudrate)
{
    gpio_cfg_t  gpio_cfg;
    usart_cfg_t usart_cfg;

    rcc_apb2_clock_enable(RCC_APB2_USART1);
    rcc_ahb1_clock_enable(RCC_AHB1_GPIOA);

    gpio_af_set(GPIOA, GPIO_PIN_9 | GPIO_PIN_10, GPIO_AF7_USART1);

    gpio_cfg_default(&gpio_cfg);
    gpio_cfg.pins  = GPIO_PIN_9 | GPIO_PIN_10;
    gpio_cfg.mode  = GPIO_MODE_AF;
    gpio_cfg.otype = GPIO_OTYPE_PP;
    gpio_cfg.speed = GPIO_SPEED_FAST;
    gpio_cfg.pull  = GPIO_PULL_UP;
    gpio_init(GPIOA, &gpio_cfg);

    usart_cfg_default(&usart_cfg);
    usart_cfg.baudrate = baudrate;
    usart_init(USART1, &usart_cfg);
    usart_enable(USART1);
}

int fputc(int c, FILE *f)
{
    (void)f;
    if (c == '\n') {
        while (!usart_flag_get(USART1, USART_FLAG_TC)) {
        }
        usart_data_send(USART1, '\r');
    }
    while (!usart_flag_get(USART1, USART_FLAG_TC)) {
    }
    usart_data_send(USART1, (uint8_t)c);
    return c;
}
