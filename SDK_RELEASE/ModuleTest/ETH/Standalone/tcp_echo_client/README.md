# tcp_echo_client —— TCP 回显客户端（裸机 + lwIP raw API）

## 一、工程简介

在 MH242x 开发板上裸机（**无操作系统**）运行 **lwIP 2.2.1**，用 **raw API**
（回调式，`tcp_new / tcp_connect / tcp_write / tcp_recv`）实现一个 **TCP 客户端**。

上电后板卡主动连接指定的服务器（默认 `192.168.1.104:8088`），连接成功后：

- **周期性发送**：每约 2.5 秒发一条 `sending tcp client message N`（N 从 0 递增）；
- **收到数据后原样回发**：把服务器发回来的内容再写回去。

本工程常与同级的 `tcp_echo_server` 配合使用（但那两个例程的端口需要按下面的
说明改一下才能对上，见"注意事项"）。它也是做 TCP 主动连接开发时的参考模板。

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
tcp_echo_client/
├─ Project/                       Keil 工程目录
│   ├─ Project.uvprojx            工程文件（双击用 Keil 打开这个）
│   └─ Object_<板型>/             编译输出 Project.axf / Project.hex
├─ Src/
│   ├─ main.c                     时钟、串口初始化，主循环轮询收包
│   ├─ tcp_echoclient.c           ★ 本工程核心：TCP 客户端逻辑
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

**② 目标服务器 IP 和端口（远端，本工程真正要连的对象）**

```c
#define DEST_IP_ADDR0   192        /* 服务器 IP，默认 192.168.1.104 */
#define DEST_IP_ADDR1   168
#define DEST_IP_ADDR2   1
#define DEST_IP_ADDR3   104
#define DEST_PORT       8088       /* 服务器端口 */
```

`DEST_IP_ADDR*` 与上面的 `IP_ADDR*` 只差最后一段（104 与 30），**注意别改串行**。

## 五、使用方法

### 1. 编译下载
用 Keil 打开 `Project/Project.uvprojx`。默认 Target 为 `LQFP100`，也可按实际板型选择 `LQFP64` 或 `LQFP144`，再 Build 并用 J-Link 下载。
生成的固件在 `Project/Object_<板型>/Project.hex`，例如 `Project/Object_LQFP100/Project.hex`。

### 2. 在 PC 上先起一个 TCP 服务器

⚠️ **这一步必须先做**。本工程是客户端，板卡上电就会主动去连
`192.168.1.104:8088`，如果 PC 不在这个地址、或者 8088 端口没有程序监听，
**连接会失败，且串口不会有任何提示**（现象就是"板子毫无反应"）。

两种做法：

- 把 PC 的 IP 改成 **192.168.1.104**，然后用网络调试助手
  （协议选 **TCP Server**，本地端口 **8088**，点"打开"）监听；
- 或者保持 PC 现有 IP，修改 `Inc/main.h` 里的 `DEST_IP_ADDR0..3` 为 PC 的实际
  IP，重新编译下载。

### 3. 接线
- 网线：板卡网口 → 交换机 / 路由器，或与 PC 网口直连。
- 串口：USART1（PA9/PA10）接 USB 转串口模块，串口助手设 **115200-8-N-1**。

### 4. 验证

板卡上电后，**在 PC 的 TCP 服务器端**观察：

- 约 2.5 秒内应收到 `sending tcp client message 0`；
- 之后每约 2.5 秒依次收到 `sending tcp client message 1`、`2`、`3` …；
- 从 PC 侧发任意内容给板卡，板卡会把收到的内容**原样发回**。

```bash
# 也可以先用 ping 确认板卡在线（但这只能验证 IP 层，不能验证本工程功能）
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

> **客户端不打印任何连接/收发信息**，成功与否只能在 PC 的服务器端看。

## 七、二次开发注意事项

1. **不自动重连**：`tcp_echoclient_connect()` 只在 `main()` 里调用一次。
   如果服务器没开、或者中途断开，板卡不会重新连接。
   需要断线重连请在 `tcp_echoclient_err()` 回调里自行重新调用连接函数。

2. **发送周期**由 `tcp_poll(tpcb, tcp_echoclient_poll, 5)` 的第三个参数决定，
   单位是 lwIP 的粗定时器（约 500ms），所以 5 ≈ **2.5 秒**一次。

3. **收到数据后会原样回发**。如果对端也是回显程序（如 `tcp_echo_server`），
   会形成"板卡→服务器→板卡→服务器…"的乒乓回环，这是正常现象。

4. **改目标服务器的 IP / 端口**：改 `Inc/main.h` 里的
   `DEST_IP_ADDR0..3` 和 `DEST_PORT`。

5. 工程里 `DEST_PORT` 默认是 **8088**，与同级的 `tcp_echo_server` 例程
   监听端口一致，两者可以直接对接。

6. 本工程是**裸机轮询**方式收包（主循环里 `ETH_CheckFrameReceived()`），
   没有用 ETH 中断。

## 八、资源占用

打开 Keil 构建日志，按所选 Target 的 `Program Size` 查看占用。
