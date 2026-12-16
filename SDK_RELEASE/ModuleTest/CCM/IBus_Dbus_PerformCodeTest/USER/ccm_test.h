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


void CCM_Test(void);

#endif
