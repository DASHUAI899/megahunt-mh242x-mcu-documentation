#ifndef __IIS_CONFIG_H_
#define __IIS_CONFIG_H_

#include "mh242x.h"

#include <string.h>
#include <math.h>
#include <stdio.h>

#include "USART_Init.h"

void IIS3_GPIO_Config(void);
void MCU_I2S3_MasterTX_Init(unsigned int AudioFreq);
void I2S3_SendData16(uint16_t *data, uint32_t len);
void I2S3_ReceiveData16(uint16_t *data, uint32_t len);

#endif

