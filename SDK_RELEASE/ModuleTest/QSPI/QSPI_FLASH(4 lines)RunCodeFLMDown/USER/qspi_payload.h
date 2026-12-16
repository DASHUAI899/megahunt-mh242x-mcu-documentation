#ifndef __QSPI_PAYLOAD_H_
#define __QSPI_PAYLOAD_H_

#include <stdint.h>

/*
 * 这些函数由散加载文件直接链接到 0xD0020000 起始的外部 QSPI 区域，
 * Keil 使用 FLM 下载后，函数符号本身就是实际 XIP 执行地址。
 */
uint32_t QSPI_XIP_ArithmeticTest(uint32_t seed);
uint32_t QSPI_XIP_MinimalTest(uint32_t value);
uint32_t QSPI_XIP_LoopTest(uint32_t count);
uint32_t QSPI_XIP_MemoryTest(uint32_t *buffer, uint32_t count);

#endif
