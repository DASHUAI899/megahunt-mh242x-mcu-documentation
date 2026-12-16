# httpserver_socket —— 以太网 HTTP 服务器（FreeRTOS + socket API）

## 一、工程简介

在 MH242x 开发板上运行 **lwIP 2.2.1 + FreeRTOS**，用 lwIP 的 **socket API**
实现一个精简的嵌入式 Web 服务器。板卡作为 HTTP 服务器监听 **TCP 80** 端口，
浏览器访问后可以看到芯片介绍页和一个**运行时动态生成**的 FreeRTOS 任务列表页。

- 网页数据（HTML + 图片）由 lwIP 自带的 makefsdata 工具转成 `fsdata.c` 里的
  常量数组，**直接存放在片内 Flash 中**，不依赖任何外部文件系统（不需要 SD 卡）。
- 动态页 `/MH242xTASKS.html` 每次刷新都会调用 FreeRTOS 的 `vTaskList()`，
  把当前所有任务的名称、状态、优先级、剩余栈、任务号渲染到网页上，
  同时显示累计访问次数 —— 用于直观演示 RTOS 多任务与网络协议栈共存。
- 本工程与同级的 `httpserver_netconn` 功能完全等价，**唯一区别是 lwIP 编程接口**：
  本工程用 socket（`LWIP_SOCKET=1`，编程风格与 Linux 网络编程一致：
  `socket() / bind() / listen() / accept() / read() / write()`），那个用 netconn。
  想学习两种 API 的差异，把两个工程的 `httpserver-*.c` 对照着看即可。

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
httpserver_socket/
├─ Project/                       Keil 工程目录
│   ├─ Project.uvprojx            工程文件（双击用 Keil 打开这个）
│   └─ Object_<板型>/             编译输出 Project.axf / Project.hex
├─ Src/
│   ├─ main.c                     时钟、串口初始化，创建各任务（LQFP144 含 LED 任务）
│   ├─ httpserver-socket.c        ★ 本工程核心：HTTP 服务线程
│   ├─ fs.c                       网页"文件系统"：fs_open/fs_read/fs_close
│   ├─ fsdata.c                   网页数据（由 fs/ 目录生成，被 fs.c #include）
│   ├─ netconf.c                  lwIP 初始化：网卡注册、静态 IP 或 DHCP
│   ├─ mh24xx_eth_bsp.c           ETH GPIO / MAC / DMA 与 PHY 初始化
│   └─ mh242x_it.c                中断服务函数
├─ Inc/                           对应头文件（含 FreeRTOSConfig.h、lwipopts.h）
└─ fs/                            网页源文件（HTML + 图片）
```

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
# 1) 先 ping 通，确认链路和 IP 层正常
ping 192.168.1.30
```

然后在浏览器里访问：

| 网址 | 内容 |
| --- | --- |
| `http://192.168.1.30/` 或 `http://192.168.1.30/MH242x.html` | 首页（芯片介绍、板卡资源） |
| `http://192.168.1.30/MH242xTASKS.html` | **动态任务列表**，每刷新一次"累计访问次数"+1 |
| 任意其它路径 | 404 页面 |

## 六、串口输出

上电复位后，串口应输出（原文）：

```
SYSCLK: 240.0Mhz, HCLK: 240.0Mhz, PCLK1: 120.0Mhz, PCLK2: 240.0Mhz
Static IP address: 192.168.1.30
Network cable connected
```

静态 IP 在配置时打印一次。PHY 协商完成后打印 `Network cable connected`。已建立的链路断开时打印 `Network cable disconnected`，恢复后再次打印连接日志。

## 七、二次开发注意事项

1. **HTTP 服务端只认写死的 URL 列表。**
   `httpserver-socket.c` 里是一串 `strncmp` 分支，只处理这几个请求：
   三个图片（`/MH242x_files/banner.png`、`mh242x.jpg`、`logo.png`）、
   `/MH242xTASKS.html`、`/MH242x.html`、`/`，其余一律返回 404 页。
   **新增网页必须同步在 `strncmp` 里加分支**（注意长度参数要跟着改）。

2. **不要用外部 CSS / JS 文件。**
   浏览器的 `GET /style.css` 会落到 else 分支返回 404 页当样式表用。
   所以现有页面的样式全部内联在 `<style>` 里。图片也只用上面那三个。

3. **改网页后必须重新生成 `fsdata.c`。**
   `fs/` 是网页的唯一数据源，`Src/fsdata.c` 是生成文件（被 `fs.c` 用
   `#include` 包含，不单独参与编译）。手工改 `fs/` 下的页面后，
   需要重新生成 `fsdata.c`，否则网页内容不会更新。

4. `Src/fsdata.c` **不在 Keil 工程的文件列表里**，这是正常的，不要试图把它加进去。

5. 本工程 HTTP 线程栈是 4000 字节（`DEFAULT_THREAD_STACKSIZE * 2`），
   因为 `http_server_serve()` 在栈上开了 1500 字节的接收缓冲。

## 八、FreeRTOS 任务一览

| 任务 | 优先级 | 栈 | 说明 |
| --- | --- | --- | --- |
| Main | 1 | 1024 B | 初始化，完成后自删 |
| LED1 | 2 | 512 B | 仅 LQFP144 创建，PB0 每 250 ms 翻转一次 |
| HTTP | 5 | 4000 B | HTTP 服务线程 |
| TCP/IP | 6 | 4000 B | lwIP 内核线程 |

关键配置（`Inc/FreeRTOSConfig.h`）：tick = 1000Hz、堆 = 15KB（heap_4）、
最大优先级 8、`configUSE_TRACE_FACILITY = 1`（动态任务列表页依赖它）。
