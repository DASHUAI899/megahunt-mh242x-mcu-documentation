#ifndef __24C02_H
#define __24C02_H
#include "mh242x.h"

/**********************************************************************************
* 文件名称: 24c02.h                                                              *
* 文件简述：AT24C02 驱动头文件（硬件 I2C 版本）                                   *
* 创建日期：2017.08.30（原软件 I2C 版本）；2026.10.16 改为硬件 I2C                *
* 版    本：V2.0                                                                 *
* 说    明：使用 MH242x 硬件 I2C1（SCL=PB8，SDA=PB9）读写 AT24C02，              *
*           参考 MH22xx ModuleDemo/IIC 硬件 I2C 例程改写                          *
**********************************************************************************/

typedef uint32_t  u32;
typedef uint16_t  u16;
typedef uint8_t   u8;

/**************************硬件 I2C 参数定义（I2C1：SCL=PB8，SDA=PB9）**************************/
#define EEPROM_I2Cx                 I2C1                    // 使用的 I2C 外设
#define EEPROM_I2C_APBxClock_FUN    RCC_APB1PeriphClockCmd  // I2C 外设挂载在 APB1
#define EEPROM_I2C_CLK              RCC_APB1_I2C1     // I2C1 外设时钟
#define EEPROM_I2C_GPIO_CLK         RCC_AHB1_GPIOB   // GPIOB 时钟
#define EEPROM_I2C_SCL_PORT         GPIOB
#define EEPROM_I2C_SCL_PIN          GPIO_PIN_8
#define EEPROM_I2C_SCL_SOURCE       GPIO_PIN_8
#define EEPROM_I2C_SDA_PORT         GPIOB
#define EEPROM_I2C_SDA_PIN          GPIO_PIN_9
#define EEPROM_I2C_SDA_SOURCE       GPIO_PIN_9
#define EEPROM_I2C_AF               GPIO_AF4_I2C1            // PB8/PB9 的 I2C1 复用功能

/* I2C 通信速率：AT24C02 支持 400kHz；若走线较长/信号质量差可降为 100000 */
#define EEPROM_I2C_SPEED            ((uint32_t)400000)

/*
 * AT24C02 器件地址（与 MH22xx ModuleDemo/IIC 工程保持一致）
 * 8位地址格式: 1 0 1 0 A2 A1 A0 R/W，写地址 0xA2，读地址 0xA3
 * 注意: i2c_send_7bit_addr() 内部只改写最低位(R/W)，
 *       所以这里要传入左移一位的8位写地址(bit0=0)，而不是7位地址0x51
 * 若模块地址引脚接法不同(如 A0~A2 全接地)，把 0xA2 改为 0xA0 即可
 */
#define AT24C02_ADDR_W              ((u8)0xA2)

/* AT24C02 页大小：2Kbit = 256 字节 = 32 页 x 8 字节 */
#define AT24C02_PAGE_SIZE           8

/* 等待标志/事件的超时计数 */
#define I2CT_FLAG_TIMEOUT           ((uint32_t)0x1000)
#define I2CT_LONG_TIMEOUT           ((uint32_t)(10 * I2CT_FLAG_TIMEOUT))

/* AT24C02 相关函数 */
void AT24C02_Init(void);                                     // 初始化硬件 I2C
void AT24C02_WriteByte(u8 WriteAddr, u8 DataToWrite);        // 指定地址写入一个字节
u8   AT24C02_ReadByte(u8 ReadAddr);                          // 指定地址读取一个字节
void AT24C02_Write(u8 WriteAddr, u8 *pBuffer, u8 WriteNum);  // 从指定地址开始写入指定长度数据（自动分页）
void AT24C02_Read(u8 ReadAddr, u8 *pBuffer, u8 ReadNum);     // 从指定地址开始读出指定长度数据
u8   AT24C02_Test(void);                                     // 检查器件

#endif
