# MH242x 以太网例程开发板配置

本目录的 6 个裸机和 3 个 FreeRTOS 工程均提供以下 Keil Target。打开例程的 `Project/Project.uvprojx`，默认 Target 为 LQFP100。使用其他板型时，在工具栏选择对应 Target 后重新构建和下载。各工程的 SYSCLK、HCLK 和 PCLK2 均为 240 MHz，PCLK1 为 120 MHz。

| Keil Target | Keil 器件 | C/C++ Preprocessor Define |
| --- | --- | --- |
| LQFP64 | MH2427RGT7 | `ETH_BOARD=ETH_BOARD_LQFP64` |
| LQFP100（默认） | MH2429VGT7 | `ETH_BOARD=ETH_BOARD_LQFP100` |
| LQFP144 | MH2429ZGT7 | `ETH_BOARD=ETH_BOARD_LQFP144` |

每个 Target 的 HEX 位于对应的 `Project/Object_LQFPxx/Project.hex`。使用自定义构建时，将 `Common` 加入头文件搜索路径，编译 `Common/eth_board.c`，并设置表中的一项宏定义。宏控制板级引脚。Keil 芯片和下载算法由 Target 配置。若需要安装设备包，在产品线 `Tool/MH_GP_Pack` 目录中选取该工程指定版本的 `Megahunt.MH242x_DFP`。

## lwIP 2.2.1

9 个工程均使用上游 lwIP 2.2.1 的 IPv4 源码，MH242x 移植文件位于 `Common/lwip_port`。裸机例程在主循环处理收包并调用 `sys_check_timeouts()`。FreeRTOS 例程保留 V7.3.0，协议栈在 TCP/IP 线程中运行。各工程的默认静态 IP 和端口见各自 README。在 `Inc/main.h` 中启用 `USE_DHCP` 可使用 DHCP。

发布源码 SDK 时，请保留 [lwIP COPYING](../../Libraries/Third_Party/lwip-2.2.1/COPYING) 和各文件原有的版权及许可头。若只分发固件，请在随附材料中保留所编入代码的版权声明、许可条款和免责声明。

## 网口和调试串口

三款 HDK 都用 LAN8720A，PHY 地址为 0。板载 PHY 向 MCU 输出 50 MHz RMII 参考时钟。通过跳线接通表中所有 RMII、MDIO 及 PHY RESET 信号。串口统一使用 USART1、PA9 TX、PA10 RX、115200 8N1，并接通板上对应的串口跳线。

| 信号 | LQFP64 | LQFP100 | LQFP144 |
| --- | --- | --- | --- |
| 网口跳线座 | J8 | J15 | J15 |
| MDC / MDIO | PB4 / PB5 | PA4 / PA3 | PE2 / PE3 |
| REF_CLK / CRS_DV | PB6 / PB3 | PA1 / PA2 | PB6 / PE4 |
| RXD0 / RXD1 | PC12 / PB7 | PH4 / PA0 | PB8 / PB7 |
| TX_EN / TXD0 / TXD1 | PA15 / PC10 / PC11 | PC1 / PC2 / PC3 | PE1 / PE0 / PB9 |
| PHY RESET | PD2 | PC0 | PG8 |
| ETH AF | PB3、PB4、PB5 为 AF23，其余 RMII 引脚为 AF19 | AF22 | AF19 |

## TFTP 的 SD 卡

TFTP 例程使用 SDIO 四线模式。先按实际板型接通 SD 卡座，再插入 FAT 格式的卡。

| 信号 | LQFP64 | LQFP100 | LQFP144 |
| --- | --- | --- | --- |
| CLK / CMD | PB13 / PB14 | PA7 / PC4 | PA7 / PF15 |
| D0 / D1 / D2 / D3 | PB15 / PC6 / PC7 / PC8 | PC5 / PB0 / PB1 / PB2 | PF14 / PF13 / PF12 / PF11 |
| SDIO AF | AF24 | AF23 | CLK 为 AF23，其余为 AF17 |

- **LQFP64** 在 J20 上按原理图接通 SDIO 与 MCU 同名网络。CLK、CMD、D0–D3 分别对应 7↔13、8↔14、9↔15、10↔16、11↔17、12↔18。
- **LQFP100** 按原理图连接 J36 与 J19 的 SDIO 信号。J36 的 1、2、3、4、5 分别连接 J19 的 1、3、5、7、9。D3 已接到 PB2。
- **LQFP144** 接通 J19 的 3↔4、5↔6、7↔8、9↔10、11↔12。CLK 已接到 PA7。

## HTTP 与 FreeRTOS 的板载外设

- **LQFP144** 在 J46、J47 接通 LED1、LED2，分别为 PB0、PB2，低电平点亮。引脚和 KEY2、KEY3 共用。HTTP LED 表单与 FreeRTOS LED 心跳仅在此板启用。
- **LQFP64、LQFP100** 使用网口指示灯和串口日志观察运行状态。这两款 HDK 无 MCU 控制的用户 LED。
- **裸机 HTTP ADC** 三款板均使用 ADC1。LQFP100 从 J38 的 PA5 读通道 5，LQFP64 和 LQFP144 从 PC0 读通道 10。LQFP64 外接模拟信号时拔掉 J27 的接地跳线。LQFP144 可从 J51 第 1 脚接入 PC0。

原理图位于同级开发资料的 `HDK` 目录。网口、SDIO 及 LED 跳线可对照 [LQFP64 原理图](../../../HDK/MH242X_LQFP64_Demo_Board/MH242X_LQFP64_DEMO_V1.0.pdf)、[LQFP100 原理图](../../../HDK/MH242X_LQFP100_Demo_Board/MH242X_LQFP100_Demo_Board_V1.0.pdf) 和 [LQFP144 原理图](../../../HDK/MH242X_LQFP144_Demo_Board/MH242X_LQFP144_Demo_Board_V1.0.pdf) 的相关页。
