
#ifndef __CAN_OBD_H
#define __CAN_OBD_H

#include "mh242x.h"
#include <string.h>
#include <stdio.h>

// 按键状态定义
#define KEY_OFF  1
#define KEY_ON   0

#define KEY_GPIO   GPIOA
#define KEY_GPIO_PIN  GPIO_Pin_4
#define RCC_AHB1Periph_GPIO RCC_AHB1Periph_GPIOA

//CANFD配置
#define FDEN_1 1
#define PRED_1 1
#define TDCEN_1 1
#define NISO_1 1
#define ESIMOD_1 1

 
#define FDEN_0 0
#define PRED_0 0
#define TDCEN_0 0
#define NISO_0 0
#define ESIMOD_0 0
 
// 通信配置
#define OBD_CAN_BAUD        500000
#define OBD_TOOL_ID         0x7DF
#define OBD_ECU_ID          0x7E8

// OBD 10大标准服务模式
#define OBD_MODE_01         0x01
#define OBD_MODE_02         0x02
#define OBD_MODE_03         0x03
#define OBD_MODE_04         0x04
#define OBD_MODE_05         0x05
#define OBD_MODE_06         0x06
#define OBD_MODE_07         0x07
#define OBD_MODE_08         0x08
#define OBD_MODE_09         0x09
#define OBD_MODE_0A         0x0A

//硬件选择
extern uint8_t FDFLAG;  //0:CAN   1:CANFD

// 接收缓冲区
#define OBD_BUF_LEN         128
extern uint8_t obd_rx_buf[OBD_BUF_LEN];
extern uint8_t obd_rx_len;
extern uint8_t obd_rx_flag;

//CAN模块选择
extern can_reg_t * CANx;

// 对外函数
void CAN1_OBD_Init(void);
void CAN2_OBD_Init(void);
uint8_t   CAN_Send_Std_Msg(uint32_t id, uint8_t *dat, uint8_t len);

// OBD 全部服务接口
void OBD_GetPID(uint8_t pid);
void OBD_ReadFreezeFrame(void);
void OBD_ReadDTC(void);
void OBD_ClearDTC(void);
void OBD_ReadOxygenTest(void);
void OBD_ReadMonitorTest(void);
void OBD_ReadPendingDTC(void);
void OBD_SystemControlTest(void);
void OBD_ReadVehicleInfo(void);
void OBD_ReadPermDTC(void);

// 解析函数
void OBD_ParseAllPID(uint8_t *dat);
void OBD_DTC_DecodeAll(uint8_t *rxbuf, char *dtcOut);
void OBD_VIN_Parse(uint8_t *rxbuf, char *vinBuf);

#endif
