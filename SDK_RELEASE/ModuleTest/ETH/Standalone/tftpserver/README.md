# tftpserver —— TFTP 文件传输服务器（裸机 + lwIP + FatFs + SD 卡）

## 一、工程简介

在 MH242x 开发板上裸机（**无操作系统**）运行 **lwIP 2.2.1**，实现一个
**TFTP 服务器**（RFC 1350），配合 **FatFs R0.09** 文件系统和 **SDIO 接口的 SD 卡**，
实现"通过网口读写 SD 卡上的文件"。

- 监听标准 TFTP 端口 **UDP 69**；
- 同时支持**下载（RRQ，从卡上读到 PC）**和**上传（WRQ，从 PC 写到卡上）**；
- 文件系统挂载在 SD 卡上，**必须插卡**才能工作；
- 每个传输事务会另开一个临时 UDP 端口，符合 TFTP 协议规范。

这是本目录下唯一带文件系统的例程，适合做"网口 + SD 卡"组合功能的开发参考。

## 二、软硬件环境

| 项目 | 配置 |
| --- | --- |
| 开发板 | LQFP64、LQFP100、LQFP144，详见[三款开发板配置](../../README.md) |
| 主控 | Cortex-M4F，本例程主频 240 MHz |
| 存储 | **FAT32 格式的 SD 卡**（SDIO 接口） |
| 网络 | 10/100M MAC + LAN8720A，**RMII** 模式，PHY 地址 `0x00` |
| SDIO | 引脚与跳线见[三款开发板配置](../../README.md)，使用 DMA2 Stream3 Channel4 |
| 串口 | **USART1**，PA9(TX)/PA10(RX)，**115200-8-N-1**，无流控 |
| 开发环境 | Keil MDK-ARM，ARM Compiler 5（AC5） |

**库依赖**：工程通过相对路径引用 SDK 公共库 `..\..\..\..\..\Libraries\`
（lwIP 2.2.1、**FatFs_vR0.09**、MH242xLib、CMSIS）。
⚠️ **不要把本工程目录单独拷出去编译**，否则相对路径失效、找不到库。

## 三、目录结构

```
tftpserver/
├─ Project/                       Keil 工程目录
│   ├─ Project.uvprojx            工程文件（双击用 Keil 打开这个）
│   └─ Object_<板型>/             编译输出 Project.axf / Project.hex
├─ Src/
│   ├─ main.c                     时钟、串口初始化，主循环轮询收包
│   ├─ tftpserver.c               ★ 本工程核心：TFTP 协议处理（读/写）
│   ├─ tftputils.c                TFTP 报文编解码工具函数
│   ├─ fatfs_drv.c                FatFs 的磁盘驱动层（对接 SD 卡）
│   ├─ netconf.c                  lwIP 初始化：网卡注册、静态 IP 或 DHCP
│   ├─ mh24xx_eth_bsp.c           ETH GPIO / MAC / DMA 与 PHY 初始化
│   └─ mh242x_it.c                中断服务函数（含 SDIO / DMA 中断）
├─ Inc/                           对应头文件（含 lwipopts.h、ffconf.h、tftpserver.h）
└─ board/                         SD 卡底层驱动（SDIO 初始化、块读写、DMA）
```

## 四、网络配置

默认使用**静态 IP**，配置在 `Inc/main.h`：

| 参数 | 默认值 |
| --- | --- |
| 本机 IP | **192.168.1.30** |
| 子网掩码 | 255.255.255.0 |
| 网关 | 192.168.1.1 |
| MAC 地址 | 02:00:00:00:00:00 |

> 注：`Inc/main.h` 里的 `DEST_IP_ADDR*`（192.168.1.104）和 `DEST_PORT`（8088）
> 在本工程中**未被使用**（TFTP 没有固定目标 IP 的概念），是从客户端例程复制来的残留。

**改成 DHCP**：把 `Inc/main.h` 里这一行的注释去掉即可：

```c
//#define USE_DHCP       /* enable DHCP, if disabled static address is used */
```

## 五、使用方法

### 1. 准备工作
测试请使用 **FAT32 格式的 SD 卡**，并把测试文件放在卡的根目录。
本工程的 FatFs R0.09 可读写 FAT12、FAT16 和 FAT32。exFAT 和 NTFS 格式的卡会挂载失败。
本工程已启用 FAT 长文件名。单个文件名最长 **255 个字符**（含扩展名），
文件名编码采用工程配置的代码页 1252。原有短文件名也可继续使用。

### 2. 编译下载
用 Keil 打开 `Project/Project.uvprojx`。默认 Target 为 `LQFP100`，也可按实际板型选择 `LQFP64` 或 `LQFP144`，再 Build 并用 J-Link 下载。
生成的固件在 `Project/Object_<板型>/Project.hex`，例如 `Project/Object_LQFP100/Project.hex`。

### 3. 接线
- 插入**已格式化的 SD 卡**。
- 网线：板卡网口 → 交换机 / 路由器，或与 PC 网口直连。
- 串口：USART1（PA9/PA10）接 USB 转串口模块，串口助手设 **115200-8-N-1**。

### 4. 把 PC 的 IP 设成同网段
PC 的 IPv4 地址设为 `192.168.1.x`（x ≠ 30），掩码 `255.255.255.0`。

### 5. 验证

```bash
# 先 ping 通，确认链路正常
ping 192.168.1.30
```

用 **Windows 自带的 TFTP 客户端**测试（需先在
「控制面板 → 程序和功能 → 启用或关闭 Windows 功能」里勾选 **TFTP 客户端**）。
在 PC 上打开 cmd，切到想存放/读取文件的目录：

```cmd
:: 下载：把 SD 卡上的 test.txt 取到 PC 当前目录
tftp -i 192.168.1.30 GET test.txt

:: 上传：把 PC 当前的 test.txt 写入 SD 卡
tftp -i 192.168.1.30 PUT test.txt
```

`-i` 表示二进制模式（必须加，否则文本文件会被转换）。Windows 的 TFTP 客户端
端口固定为 69，与本服务器一致，无需额外配置。

也可以用 **Tftpd32/TFTPD64** 的客户端模式，或第三方网络调试工具里的 TFTP 功能。

## 六、串口输出

上电复位后，串口应输出（原文）：

```
SYSCLK: 240.0Mhz, HCLK: 240.0Mhz, PCLK1: 120.0Mhz, PCLK2: 240.0Mhz

PHY state:
	Link status is up
	Auto negotation si done
	Speed is 100MBase
	Mode is Full_duplex
Static IP address  192.168.1.30
```

链路异常时会出现 `Link status is down` / `Network Cable is not connected`。

> **文件传输过程串口没有任何打印**，传输进度请在 PC 端的 TFTP 工具上看。

## 七、二次开发注意事项

1. **空闲 30 秒释放传输会话**。例程依靠对端处理丢包重传。握手仍使用 UDP 69，读写文件使用独立的临时 UDP 端口。

2. **打开文件失败会返回 TFTP 错误**。上传出现 `Error #2: access` 时，先确认 SD 卡为 FAT32，再检查卡是否插好、SDIO 跳线是否接通以及目标文件名是否符合 FAT 文件名规则。
   下载失败时，同时确认卡上存在目标文件，并查看串口输出。

3. **每次传输结束都会卸载文件系统**（`f_mount(0, NULL)`），
   下一次请求再重新挂载。这是原例程的设计，不影响使用。

4. **块大小固定 512 字节**（TFTP 标准），文件系统扇区也是 512 字节，
   相关宏在 `Inc/tftpserver.h` 里：
   `TFTP_DATA_LEN_MAX 512`、`TFTP_DATA_PKT_HDR_LEN 4`、`TFTP_ACK_PKT_LEN 4`。

5. **SDIO 时钟**。主频 240 MHz，PLLQ 输出配置为 48 MHz。
   按 PLLQ 输出计算，初始化分频 255 时卡时钟约 187 kHz，传输分频 2 时约 12 MHz。

6. **SD 卡插卡检测未启用**：`board/board_sdio_sd.c` 的 `SD_Detect()` 中
   读检测引脚的代码被注释掉了，恒返回"卡已插入"，不会报
   "无卡"错误，而是靠读写失败来体现。

7. 本工程是**裸机轮询**方式收包（主循环里 `ETH_CheckFrameReceived()`），
   网口没用 ETH 中断；但 SDIO 和它的 DMA 是走中断的。

## 八、资源占用

打开 Keil 构建日志，按所选 Target 的 `Program Size` 查看占用。
