#ifndef __CCM_TEST_H
#define __CCM_TEST_H

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "mh242x.h"

#include "bsp_delay.h"
#include "bsp_log.h"
#define END_ADDRESS_CCM   0x10010000UL 
#define START_ADDRESS_CCM 0x10000000UL 

#define END_ADDRESS_CCM2   0x10020000UL 
#define START_ADDRESS_CCM2 0x10010000UL 

typedef enum VauleMode
{
	INCREMENTAL_MODE = 1,//递增
	DECREASE_MODE = 2,//递减
	FIXED_0x5A_MODE = 3,//0x5A
	FIXED_0xA5_MODE = 4,//0xA5
	RANDOM_MODE = 5,//随机数
}VauleMode_Type;;

typedef enum VauleWitch
{
	BYTE_WITCH = 1,//字节访问
	HALFWORD_WITCH = 2,//半字访问
	WORD_WITCH = 3,//节访问
}VauleWitch_Type;;

void CCM_Test(void);
void CCM_ValueWriteReadTest(uint32_t StartAddr,uint32_t EndAddr,uint8_t ValueWitch,uint8_t ValueMode);

#endif
