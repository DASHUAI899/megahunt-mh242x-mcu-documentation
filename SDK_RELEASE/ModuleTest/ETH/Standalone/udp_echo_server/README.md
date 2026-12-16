# udp_echo_server —— UDP 回显服务器（裸机 + lwIP raw API）

## 一、工程简介

在 MH242x 开发板上裸机（**无操作系统**）运行 **lwIP 2.2.1**，用 **raw API**
（回调式，`udp_new / udp_bind / udp_recv / udp_send`）实现一个 **UDP 回显服务器**。

板卡监听 **UDP 8088** 端口，任何客户端发来的数据报都会**原样发回给来源地址**，
可同时服务多个不同来源的客户端（每次回包前临时"连接"到来源、发完即断开）。

本工程常与同级的 `udp_echo_client` 配合使用，
⚠️ **但两者的默认端口对不上（本服务器收 8088、客户端发 8089），
直接同时烧录两个工程是收不到包的**，需要改一处，详见"注意事项"。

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
udp_echo_server/
├─ Project/                       Keil 工程目录
│   ├─ Project.uvprojx            工程文件（双击用 Keil 打开这个）
│   └─ Object_<板型>/             编译输出 Project.axf / Project.hex
├─ Src/
│   ├─ main.c                     时钟、串口初始化，主循环轮询收包
│   ├─ udp_echoserver.c           ★ 本工程核心：UDP 回显逻辑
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
| **监听端口** | **8088**（定义在 `Src/udp_echoserver.c` 中） |

> 注：`Inc/main.h` 里的 `DEST_IP_ADDR*`（192.168.1.104）和 `DEST_PORT`（8088）
> 在本工程中**未被使用**（服务器不关心目标地址），是从客户端例程复制来的残留。
> 本工程的端口宏是 `Src/udp_echoserver.c` 文件开头的
> `#define UDP_SERVER_PORT 8088`，**改端口要改这里**。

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

用 PC 向板卡的 **8088** 端口发 UDP 包，应收到相同内容：

```bash
# nc（Linux / 装了 netcat 的 Windows）
echo -n "hello" | nc -u 192.168.1.30 8088

# 或用网络调试助手：协议选 UDP
#   远端地址 192.168.1.30，远端端口 8088
#   本地端口任填（如 8080），发送任意内容，接收区应原样返回
```

可以同时用多台 PC / 多个工具向板卡发包，服务器会分别回给各自的来源地址。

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

> 正常回显时**串口不会有任何新输出**（成功路径无打印），
> 回显效果只能在 PC 侧的调试工具上看。

## 七、二次开发注意事项

1. ⚠️ **本服务器与同级的 `udp_echo_client` 例程默认端口不匹配**：
   本工程监听 **8088**，而客户端发往 **8089**，两个工程直接对烧
   是**收不到包**的。想对接请二选一改一处：
   - 把 `Src/udp_echoserver.c` 里的 `#define UDP_SERVER_PORT 8088`
     改成 **8089**，或
   - 把 `udp_echo_client` 的 `Inc/main.h` 里 `UDP_SERVER_PORT` 改成 **8088**。

2. **改监听端口**：改 `Src/udp_echoserver.c` 里的
   `#define UDP_SERVER_PORT`（不是 `Inc/main.h` 里那个同值的 `DEST_PORT`）。

3. **回显发给原始发送方**。服务器使用 `udp_sendto()` 向每个来源地址和端口回包。

4. **收到数据后会原样回发**。如果对端也是回显程序（如 `udp_echo_client`），
   会形成乒乓回环，这是正常现象。

5. 本工程是**裸机轮询**方式收包（主循环里 `ETH_CheckFrameReceived()`），
   没有用 ETH 中断。

## 八、资源占用

打开 Keil 构建日志，按所选 Target 的 `Program Size` 查看占用。
