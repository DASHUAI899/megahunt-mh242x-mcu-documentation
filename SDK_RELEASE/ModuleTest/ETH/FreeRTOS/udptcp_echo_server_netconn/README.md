# udptcp_echo_server_netconn —— TCP/UDP 回显服务器（FreeRTOS + netconn API）

## 一、工程简介

在 MH242x 开发板上运行 **lwIP 2.2.1 + FreeRTOS**，用 lwIP 的 **netconn API**
同时实现一个 **TCP 回显服务器**和一个 **UDP 回显服务器**，两者都监听
**端口 7**（标准的 ECHO 协议端口）。

- 客户端发什么，板卡就原样回什么；TCP 和 UDP 两条链路互不干扰，可同时使用。
- 本工程用于验证 FreeRTOS 下 lwIP 的 TCP 与 UDP 收发通路，
  也是做 TCP/UDP 通信开发时最常用的参考模板。
- 工程里**没有 HTTP 服务、没有网页文件**，浏览器访问不了，请用网络调试工具测试。
- 两个回显服务各占一个 FreeRTOS 任务，与 TCP/IP 内核任务并发运行。LQFP144 另有 LED 指示任务。

## 二、软硬件环境

| 项目 | 配置 |
| --- | --- |
| 开发板 | LQFP64、LQFP100、LQFP144，详见[三款开发板配置](../../README.md) |
| 主控 | Cortex-M4F，本例程主频 240 MHz |
| 网络 | 10/100M MAC + LAN8720A，**RMII** 模式，PHY 地址 `0x00` |
| 串口 | **USART1**，PA9(TX)/PA10(RX)，**115200-8-N-1**，无流控 |
| LED | LQFP144 的 LED1（PB0）每 250 ms 翻转一次，LQFP64 和 LQFP100 不启动 LED 任务 |
| 开发环境 | Keil MDK-ARM，ARM Compiler 5（AC5） |

**库依赖**：工程通过相对路径引用 SDK 公共库 `..\..\..\..\..\Libraries\`
（lwIP 2.2.1、FreeRTOSV7.3.0、MH242xLib、CMSIS）。
⚠️ **不要把本工程目录单独拷出去编译**，否则相对路径失效、找不到库。

## 三、目录结构

```
udptcp_echo_server_netconn/
├─ Project/                       Keil 工程目录
│   ├─ Project.uvprojx            工程文件（双击用 Keil 打开这个）
│   └─ Object_<板型>/             编译输出 Project.axf / Project.hex
├─ Src/
│   ├─ main.c                     时钟、串口初始化，创建各任务（LQFP144 含 LED 任务）
│   ├─ tcpecho.c                  ★ TCP 回显服务线程（端口 7）
│   ├─ udpecho.c                  ★ UDP 回显服务线程（端口 7）
│   ├─ netconf.c                  lwIP 初始化：网卡注册、静态 IP 或 DHCP
│   ├─ mh24xx_eth_bsp.c           ETH GPIO / MAC / DMA 与 PHY 初始化
│   └─ mh242x_it.c                中断服务函数
├─ Inc/                           对应头文件（含 FreeRTOSConfig.h、lwipopts.h）
└─ (无 fs/ 目录，本工程不用网页文件系统)
```

> 注：`Src/` 下的 `fs.c`、`fsdata.c` 是历史遗留文件，**未加入工程、不参与编译**，
> 与本例程功能无关。

## 四、网络配置

默认使用**静态 IP**，配置在 `Inc/main.h`：

| 参数 | 默认值 |
| --- | --- |
| 本机 IP | **192.168.1.30** |
| 子网掩码 | 255.255.255.0 |
| 网关 | 192.168.1.1 |
| MAC 地址 | 02:00:00:00:00:00 |

**改成 DHCP**：取消 `Inc/main.h` 中这行的注释。DHCP 在 lwIP 线程中运行，并在获得地址后继续续租：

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

**TCP 回显测试**（端口 7）：

```bash
# 用 telnet（Windows 需先在"启用或关闭 Windows 功能"里勾选 Telnet 客户端）
telnet 192.168.1.30 7

# 或用 nc
nc 192.168.1.30 7
```

连上后随便敲字符回车，应原样回显；可同时开多个客户端连接。

**UDP 回显测试**（端口 7）：

- 网络调试助手 → 协议选 **UDP** → 远端地址 `192.168.1.30`、远端端口 `7`
  → 本地端口任填（如 8080）→ 发送任意内容，接收区应收到相同内容。
- 或用 `nc`：

```bash
echo -n "hello" | nc -u 192.168.1.30 7
```

## 六、串口输出

上电复位后，串口应输出（原文）：

```
SYSCLK: 240.0Mhz, HCLK: 240.0Mhz, PCLK1: 120.0Mhz, PCLK2: 240.0Mhz
Static IP address: 192.168.1.30
Network cable connected
```

静态 IP 在配置时打印一次。PHY 协商完成后打印 `Network cable connected`。已建立的链路断开时打印 `Network cable disconnected`，恢复后再次打印连接日志。

> 收发数据时**串口不会有任何打印**，回显效果只能在 PC 侧的调试工具上看。

## 七、二次开发注意事项

1. **要改监听端口**，分别改这两处：
   - TCP：`Src/tcpecho.c` 中 `netconn_bind(conn, NULL, 7);`
   - UDP：`Src/udpecho.c` 中 `netconn_bind(conn, IP_ADDR_ANY, 7);`

2. 两个服务分别运行在独立任务里，**任务是死循环、不会退出**；
   修改回显逻辑时不要在里面加长时间阻塞（如裸 `delay`），会拖垮整个协议栈，
   需要延时请用 `vTaskDelay()`。

3. 收发缓冲来自 lwIP 的 pbuf 池（`Inc/lwipopts.h` 中 `PBUF_POOL_SIZE = 20`、
   `PBUF_POOL_BUFSIZE = 500`）。**单包超过约 500 字节会被拆成多个 pbuf**，
   TCP 回显代码已用 `netbuf_next()` 遍历处理，UDP 则是逐包回显。

4. 本工程与 `Standalone/udp_echo_server`、`tcp_echo_server` 功能相近，
   区别是本工程跑在 FreeRTOS 上、且 TCP 与 UDP 合在一个工程里。

## 八、FreeRTOS 任务一览

| 任务 | 优先级 | 栈 | 说明 |
| --- | --- | --- | --- |
| Main | 1 | 1024 B | 初始化，完成后自删 |
| LED1 | 2 | 512 B | 仅 LQFP144 创建，PB0 每 250 ms 翻转一次 |
| tcpecho_thread | 5 | 2000 B | TCP 回显（端口 7） |
| udpecho_thread | 5 | 2000 B | UDP 回显（端口 7） |
| TCP/IP | 6 | 4000 B | lwIP 内核线程 |

关键配置（`Inc/FreeRTOSConfig.h`）：tick = 1000Hz、堆 = 15KB（heap_4）、最大优先级 8。
