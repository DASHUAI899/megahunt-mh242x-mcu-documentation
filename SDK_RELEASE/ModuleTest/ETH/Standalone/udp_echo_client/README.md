# udp_echo_client —— UDP 回显客户端（裸机 + lwIP raw API）

## 一、工程简介

在 MH242x 开发板上裸机（**无操作系统**）运行 **lwIP 2.2.1**，用 **raw API**
（回调式，`udp_new / udp_connect / udp_send / udp_recv`）实现一个 **UDP 客户端**。

上电后板卡等约 5 秒（给 ARP 和链路建立留时间），然后向指定的服务器
（默认 `192.168.1.104:8089`）发送一条 `Hello World!`。
之后进入被动回显：**收到什么就原样发回给对方**。

本工程常与同级的 `udp_echo_server` 配合使用，
⚠️ **但两者的默认端口对不上（客户端发 8089、服务器收 8088），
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
udp_echo_client/
├─ Project/                       Keil 工程目录
│   ├─ Project.uvprojx            工程文件（双击用 Keil 打开这个）
│   └─ Object_<板型>/             编译输出 Project.axf / Project.hex
├─ Src/
│   ├─ main.c                     时钟、串口初始化，发送一次后进主循环
│   ├─ udp_echoclient.c           ★ 本工程核心：UDP 客户端逻辑
│   ├─ netconf.c                  lwIP 初始化：网卡注册、静态 IP 或 DHCP
│   ├─ mh24xx_eth_bsp.c           ETH GPIO / MAC / DMA 与 PHY 初始化
│   └─ mh242x_it.c                中断服务函数（SysTick 时基）
└─ Inc/                           对应头文件（含 lwipopts.h）
```

## 四、网络配置

配置在 `Inc/main.h`，分**两部分**，改的时候别改错行：

**① 板卡自己的 IP（本地）**

| 参数 | 默认值 |
| --- | --- |
| 本机 IP | **192.168.1.30** |
| 子网掩码 | 255.255.255.0 |
| 网关 | 192.168.1.1 |
| MAC 地址 | 02:00:00:00:00:00 |

**② 目标服务器 IP 和端口（远端，本工程真正要发的对象）**

```c
#define UDP_SERVER_PORT    8089    /* 目标服务器端口（宏名有歧义，见下） */
#define UDP_CLIENT_PORT    7       /* 本工程未使用 */

#define DEST_IP_ADDR0   192        /* 目标服务器 IP，默认 192.168.1.104 */
#define DEST_IP_ADDR1   168
#define DEST_IP_ADDR2   1
#define DEST_IP_ADDR3   104
```

⚠️ `UDP_SERVER_PORT` 这个宏名下面注释写的是"local connection port"，
但代码里是作为**远端目的端口**用的（`udp_connect(upcb, &DestIPaddr, UDP_SERVER_PORT)`）；
`UDP_CLIENT_PORT` 则完全没被引用。**以代码为准：实际发往 192.168.1.104:8089。**

`DEST_IP_ADDR*` 与上面的 `IP_ADDR*` 只差最后一段（104 与 30），**注意别改串行**。

## 五、使用方法

### 1. 编译下载
用 Keil 打开 `Project/Project.uvprojx`。默认 Target 为 `LQFP100`，也可按实际板型选择 `LQFP64` 或 `LQFP144`，再 Build 并用 J-Link 下载。
生成的固件在 `Project/Object_<板型>/Project.hex`，例如 `Project/Object_LQFP100/Project.hex`。

### 2. 在 PC 上先准备好接收端

- 把 PC 的 IP 改成 **192.168.1.104**，然后用网络调试助手
  （协议选 **UDP**，本地端口填 **8089**，点"打开"）；
- 或者保持 PC 现有 IP，修改 `Inc/main.h` 里的 `DEST_IP_ADDR0..3` 为 PC 的实际 IP，
  重新编译下载。

### 3. 接线
- 网线：板卡网口 → 交换机 / 路由器，或与 PC 网口直连。
- 串口：USART1（PA9/PA10）接 USB 转串口模块，串口助手设 **115200-8-N-1**。

### 4. 验证

板卡上电后约 **5 秒**，PC 的 UDP 接收窗口应收到一条：

```
Hello World!
```

之后从 PC 侧发任意内容给板卡（远端 `192.168.1.30`，板卡的源端口是随机分配的，
网络调试助手里直接回复收到的包即可），板卡会把内容**原样发回**。

```bash
# 用 nc 监听（Linux / 装了 netcat 的 Windows）
nc -u -l 8089

# 先用 ping 确认板卡在线（只能验证 IP 层，不能验证本工程功能）
ping 192.168.1.30
```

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

> **客户端不打印任何发送/接收信息**（成功路径无打印），
> 效果只能在 PC 侧的调试工具上看。

## 七、二次开发注意事项

1. ⚠️ **本客户端与同级的 `udp_echo_server` 例程默认端口不匹配**：
   本工程发往 **8089**，而 `udp_echo_server` 监听 **8088**，两个工程直接对烧
   是**收不到包**的。想对接请二选一改一处：
   - 把本工程 `Inc/main.h` 里的 `UDP_SERVER_PORT` 改成 **8088**，或
   - 把 `udp_echo_server` 的 `Src/udp_echoserver.c` 里
     `#define UDP_SERVER_PORT 8088` 改成 **8089**。

2. **只主动发送一次**：`udp_send_string()` 在 `main()` 里调用一次就结束。
   后续的通信由收包回调驱动 —— 收到一包就回一包。
   需要周期性发送请在主循环里自己加定时逻辑（参考 `main.c` 里的 `Delay()`，
   它基于 10ms 的 SysTick，`Delay(500)` = 5 秒）。

3. **收到数据后会原样回发**。如果对端也是回显程序（如 `udp_echo_server`），
   会形成乒乓回环，这是正常现象。

4. **改目标服务器的 IP / 端口**：改 `Inc/main.h` 里的 `DEST_IP_ADDR0..3`
   和 `UDP_SERVER_PORT`。

5. **改 IP 需重新编译**：目标地址是编译期硬编码的，不像 PC 端软件可以随时改。

6. 本工程是**裸机轮询**方式收包（主循环里 `ETH_CheckFrameReceived()`），
   没有用 ETH 中断。

## 八、资源占用

打开 Keil 构建日志，按所选 Target 的 `Program Size` 查看占用。
