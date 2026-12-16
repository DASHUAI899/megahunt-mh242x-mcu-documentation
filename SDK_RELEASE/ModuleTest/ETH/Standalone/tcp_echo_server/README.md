# tcp_echo_server —— TCP 回显服务器（裸机 + lwIP raw API）

## 一、工程简介

在 MH242x 开发板上裸机（**无操作系统**）运行 **lwIP 2.2.1**，用 **raw API**
（回调式，`tcp_new / tcp_bind / tcp_listen / tcp_recv`）实现一个 **TCP 回显服务器**。

板卡监听 **TCP 8088** 端口，任何客户端连上后发什么就原样回什么，
支持多个客户端同时连接。本工程常与同级的 `tcp_echo_client` 配合使用
（两者端口一致，可直接对接），也是做 TCP 被动监听开发时的参考模板。

## 二、软硬件环境

| 项目 | 配置 |
| --- | --- |
| 开发板 | LQFP64、LQFP100、LQFP144，详见[三款开发板配置](../../README.md) |
| 主控 | Cortex-M4F，本例程主频 240 MHz |
| 网络 | 10/100M MAC + LAN8720A，**RMII** 模式，PHY 地址 `0x00` |
| 串口 | **USART1**，PA9(TX)/PA10(RX)，**115200-8-N-1**，无流控 |
| 开发环境 | Keil MDK-ARM，ARM Compiler 5（AC5） |

**库依赖**：工程通过相对路径引用 SDK 公共库 `..\..\..\..\..\Libraries\`
（lwIP 2.2.1、MH242xLib、CMSIS）。
⚠️ **不要把本工程目录单独拷出去编译**，否则相对路径失效、找不到库。

## 三、目录结构

```
tcp_echo_server/
├─ Project/                       Keil 工程目录
│   ├─ Project.uvprojx            工程文件（双击用 Keil 打开这个）
│   └─ Object_<板型>/             编译输出 Project.axf / Project.hex
├─ Src/
│   ├─ main.c                     时钟、串口初始化，主循环轮询收包
│   ├─ tcp_echoserver.c           ★ 本工程核心：TCP 回显服务器逻辑
│   ├─ netconf.c                  lwIP 初始化：网卡注册、静态 IP 或 DHCP
│   ├─ mh24xx_eth_bsp.c           ETH GPIO / MAC / DMA 与 PHY 初始化
│   └─ mh242x_it.c                中断服务函数（SysTick 时基）
└─ Inc/                           对应头文件（含 lwipopts.h）
```

## 四、网络配置

默认使用**静态 IP**，配置在 `Inc/main.h`：

| 参数 | 默认值 |
| --- | --- |
| 本机 IP | **192.168.1.30** |
| 子网掩码 | 255.255.255.0 |
| 网关 | 192.168.1.1 |
| MAC 地址 | 02:00:00:00:00:00 |
| **监听端口** | **8088**（硬编码在 `Src/tcp_echoserver.c` 中） |

> ⚠️ 监听端口 **8088 是写死在 `tcp_echoserver.c` 里的字面量**，
> `Inc/main.h` 里那个 `DEST_PORT`（也是 8088）**在本工程中并未被使用**，
> 改 `main.h` 里的端口是无效的。要改端口请直接改
> `tcp_bind(tcp_echoserver_pcb, IP_ADDR_ANY, 8088);` 这一行。

**改成 DHCP**：把 `Inc/main.h` 里这一行的注释去掉即可：

```c
//#define USE_DHCP       /* enable DHCP, if disabled static address is used */
```

## 五、使用方法

### 1. 编译下载
用 Keil 打开 `Project/Project.uvprojx`。默认 Target 为 `LQFP100`，也可按实际板型选择 `LQFP64` 或 `LQFP144`，再 Build 并用 J-Link 下载。
生成的固件在 `Project/Object_<板型>/Project.hex`，例如 `Project/Object_LQFP100/Project.hex`。

### 2. 接线
- 网线：板卡网口 → 交换机 / 路由器，或与 PC 网口直连。
- 串口：USART1（PA9/PA10）接 USB 转串口模块，串口助手设 **115200-8-N-1**。

### 3. 把 PC 的 IP 设成同网段
PC 的 IPv4 地址设为 `192.168.1.x`（x ≠ 30），掩码 `255.255.255.0`。

### 4. 验证

```bash
# 先 ping 通，确认链路正常
ping 192.168.1.30
```

然后用 PC 作为 TCP 客户端连接板卡：

```bash
# 用 telnet（Windows 需先在"启用或关闭 Windows 功能"里勾选 Telnet 客户端）
telnet 192.168.1.30 8088

# 或用 nc
nc 192.168.1.30 8088
```

也可以用**网络调试助手**：协议选 **TCP Client**，远程主机 `192.168.1.30`，
远程端口 `8088`，连接后发送任意内容，接收区应原样返回。

可以同时开多个客户端连接（上限受 lwIP 的 PCB 池限制，见下）。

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

> 正常回显时**串口不会有任何新输出**（代码里只打印失败信息，
> 不打印客户端连接/断开/收发），回显效果只能在 PC 侧的调试工具上看。

## 七、二次开发注意事项

1. **并发连接数**由 `Inc/lwipopts.h` 里的 `MEMP_NUM_TCP_PCB`（默认 **10**）
   决定，同时存在的连接数接近上限时，新连接会被静默丢弃、**没有任何提示**。
   需要更多并发就把这个值调大（同时注意加大 `MEM_SIZE`）。

2. **改监听端口**：直接改 `Src/tcp_echoserver.c` 里的
   `tcp_bind(tcp_echoserver_pcb, IP_ADDR_ANY, 8088);`。

3. 回显的数据在发送前会暂存在 pbuf 链表里（`es->p`），
   发送靠 `tcp_sent` 回调和 `tcp_poll`（0.5 秒一次）驱动。
   修改发送逻辑时注意保持 `tcp_recved()` 的调用，否则接收窗口会不更新、
   大数据量传输会卡住。

4. `Src/tcp_echoserver.c` 中最上方的注释写着"bind to port 7 (ECHO protocol)"，
   但**实际端口是 8088**（注释系 ST 原例程残留，以代码为准）。

5. 本工程是**裸机轮询**方式收包（主循环里 `ETH_CheckFrameReceived()`），
   没有用 ETH 中断。

## 八、资源占用

打开 Keil 构建日志，按所选 Target 的 `Program Size` 查看占用。
