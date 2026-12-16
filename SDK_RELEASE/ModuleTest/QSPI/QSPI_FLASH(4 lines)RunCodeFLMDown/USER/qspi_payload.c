#include "qspi_payload.h"

/*
 * 本文件中的测试函数组成独立的 QSPI XIP Load Region：
 * 1. 链接地址和运行地址均位于外部 QSPI Flash 0xD0020000；
 * 2. Keil 下载时根据地址自动调用 ZB25VQ128D.FLM 完成擦写和校验；
 * 3. 内部 Flash 启动后只配置 QSPI Memory-Mapped 和 MPU，再直接调用。
 *
 * 使用限制：
 * - 测试函数必须保持自包含，禁止直接调用 printf、memcpy 等段外函数；
 * - 函数使用的 PC 相对常量池必须保留在同一个 .qspi_payload 段内；
 * - 可以通过参数访问内部 SRAM，例如 QSPI_XIP_MemoryTest 的 buffer；
 * - 执行这些函数期间，其他代码不能 Abort、擦写或重新配置 QSPI。
 */
#define QSPI_PAYLOAD_CODE __attribute__((section(".qspi_payload"), noinline))

/*
 * 最小取指/返回测试：只使用参数寄存器 R0，不访问栈、SRAM 或常量池。
 * 若该函数也触发异常，问题就在 QSPI 指令取值或函数返回路径本身。
 */
QSPI_PAYLOAD_CODE uint32_t QSPI_XIP_MinimalTest(uint32_t value)
{
	return value + 1U;
}

/* 算术和移位测试：用于验证顺序取指、循环分支和常量池读取。 */
QSPI_PAYLOAD_CODE uint32_t QSPI_XIP_ArithmeticTest(uint32_t seed)
{
	uint32_t value = seed;
	uint32_t i;

	for(i = 0; i < 32U; i++)
	{
		value = (value << 5) ^ (value >> 3) ^ (0x9E3779B9U + i);
	}
	return value;
}

/* 循环累加测试：增加从 QSPI 连续执行指令和条件跳转的次数。 */
QSPI_PAYLOAD_CODE uint32_t QSPI_XIP_LoopTest(uint32_t count)
{
	uint32_t sum = 0U;
	uint32_t i;

	for(i = 1U; i <= count; i++)
	{
		sum += (i ^ (i << 7));
	}
	return sum;
}

/*
 * SRAM 访问测试：函数本身在 QSPI 中执行，通过传入指针读写内部 SRAM，
 * 最终返回校验值，用于确认外部取指和内部数据访问能够同时正常工作。
 */
QSPI_PAYLOAD_CODE uint32_t QSPI_XIP_MemoryTest(uint32_t *buffer, uint32_t count)
{
	uint32_t checksum = 0U;
	uint32_t i;

	for(i = 0U; i < count; i++)
	{
		buffer[i] = 0x24200000U ^ (i * 0x01010101U);
		checksum ^= buffer[i];
	}
	return checksum;
}
