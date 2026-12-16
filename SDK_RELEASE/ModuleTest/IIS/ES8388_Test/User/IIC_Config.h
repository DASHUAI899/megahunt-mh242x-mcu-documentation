#ifndef __IIC_CONFIG_H_
#define __IIC_CONFIG_H_

#include "mh242x.h"

#include <string.h>
#include <math.h>
#include <stdio.h>

#include "USART_Init.h"

void I2C1_Init(void);
void I2C1_SendByte(uint8_t Add,uint8_t Reg, uint8_t data);
uint8_t I2C1_ReadByte(uint8_t Add,uint8_t Reg);

#endif

