# httpserver —— 以太网 HTTP 服务器（裸机 + lwIP 完整版 httpd）

## 一、工程简介

在 MH242x 开发板上裸机（**无操作系统**）运行 **lwIP 2.2.1**，使用 lwIP 自带的
**完整版 HTTP 服务器**（`httpd.c`）搭建一个带**交互功能**的网页控制演示：

- **网页控制 LED**（LQFP144）：页面上勾选 LED 后提交表单，通过 CGI 接口
  `/leds.cgi` 控制板上的 LED 亮灭。
- **网页显示 ADC 采样值**：页面上实时显示 ADC 输入通道的电压值（mV），
  页面每秒自动刷新一次，刷新时由 SSI 处理函数把最新采样值填进网页。
- 网页数据（HTML + 图片）由 lwIP 自带的 makefsdata 工具转成 `fsdata.c` 里的
  常量数组，**直接存放在片内 Flash 中**，不依赖任何外部文件系统（不需要 SD 卡）。

与 FreeRTOS 目录下的两个 httpserver 例程相比，本工程用的是**功能完整的
`httpd.c`**（支持 CGI、SSI、按 URI 通用查找文件），而不是精简的硬编码分支，
**因此可以自由增加网页文件**，是学习嵌入式 Web 服务器二次开发的首选模板。

## 二、软硬件环境

| 项目 | 配置 |
| --- | --- |
| 开发板 | LQFP64、LQFP100、LQFP144，详见[三款开发板配置](../../README.md) |
| 主控 | Cortex-M4F，本例程主频 240 MHz |
| 网络 | 10/100M MAC + LAN8720A，**RMII** 模式，PHY 地址 `0x00` |
| 串口 | **USART1**，PA9(TX)/PA10(RX)，**115200-8-N-1**，无流控 |
| LED | LQFP144 的 LED1（PB0，J46）和 LED2（PB2，J47）低电平点亮，由网页按钮控制 |
| ADC | LQFP64、LQFP144 采样 PC0（ADC1 通道 10），LQFP100 采样 PA5（J38，ADC1 通道 5）。12 位连续转换，采样时间 56 周期 |
| 开发环境 | Keil MDK-ARM，ARM Compiler 5（AC5） |

**库依赖**：工程通过相对路径引用 SDK 公共库 `..\..\..\..\..\Libraries\`
（lwIP 2.2.1、MH242xLib、CMSIS）。
⚠️ **不要把本工程目录单独拷出去编译**，否则相对路径失效、找不到库。

## 三、目录结构

```
httpserver/
├─ Project/                       Keil 工程目录
│   ├─ Project.uvprojx            工程文件（双击用 Keil 打开这个）
│   └─ Object_<板型>/             编译输出 Project.axf / Project.hex
├─ Src/
│   ├─ main.c                     时钟、串口初始化，主循环轮询收包（LQFP144 初始化 LED）
│   ├─ httpd.c                    ★ lwIP 完整版 HTTP 服务器（通用 URI 处理）
│   ├─ httpd_cgi_ssi.c            ★ CGI 与 SSI 处理：LED 控制 + ADC 采集
│   ├─ fs.c                       网页"文件系统"：fs_open/fs_read/fs_close
│   ├─ fsdata.c                   网页数据（由 fs/ 目录生成，被 fs.c #include）
│   ├─ netconf.c                  lwIP 初始化：网卡注册、静态 IP 或 DHCP
│   ├─ mh24xx_eth_bsp.c           ETH GPIO / MAC / DMA 与 PHY 初始化
│   └─ mh242x_it.c                中断服务函数（SysTick 时基）
├─ Inc/                           对应头文件（含 lwipopts.h、httpd.h）
└─ fs/                            网页源文件
    ├─ index.html                 首页
    ├─ MH242xLED.html             LED 控制页（表单提交到 /leds.cgi）
    ├─ MH242xADC.shtml            ADC 采样页（含 SSI 标签，每秒自动刷新）
    ├─ 404.html                   404 页面
    └─ MH242x_files/              页面用到的图片
```

## 四、网络配置

默认使用**静态 IP**，配置在 `Inc/main.h`：

| 参数 | 默认值 |
| --- | --- |
| 本机 IP | **192.168.1.30** |
| 子网掩码 | 255.255.255.0 |
| 网关 | 192.168.1.1 |
| MAC 地址 | 02:00:00:00:00:00 |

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

浏览器打开 `http://192.168.1.30/`，页面有三个导航页：

| 页面 | 网址 | 功能 |
| --- | --- | --- |
| 首页 | `/index.html` | 芯片与板卡介绍 |
| LED 控制 | `/MH242xLED.html` | LQFP144 勾选 LED 后提交，控制 PB0 / PB2 |
| ADC 采样 | `/MH242xADC.shtml` | 实时显示 ADC 输入电压（mV），每秒自动刷新 |

**LQFP144 的 LED 也可以直接用网址控制**（浏览器地址栏输入即可）：

```
http://192.168.1.30/leds.cgi?led=1     点亮 LED1（PB0）
http://192.168.1.30/leds.cgi?led=2     点亮 LED2（PB2）
http://192.168.1.30/leds.cgi?led=1&led=2   两个都点亮
```

LQFP64 和 LQFP100 可以访问 HTTP 和 ADC 页面。两款板没有板载用户 LED，固件不注册 `/leds.cgi`。

LQFP144 每次提交时先熄灭两路 LED，再点亮本次勾选的 LED，
且 CGI 处理函数**只实现了 `led=1`（PB0）和 `led=2`（PB2）** 两个动作。
网页上虽然有 4 个勾选项，勾选 LED3 / LED4 不会有任何反应
（且会因为"先全部熄灭"把 LED1/LED2 关掉）。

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

> 网页访问、LED 控制、ADC 采集过程**串口都没有打印**，
> 效果请直接在浏览器页面上观察。

## 七、二次开发注意事项

1. **本工程可以自由增加网页**。`httpd.c` 会用请求的 URI 去调 `fs_open(uri)`
   做通用匹配（不像 FreeRTOS 那两个例程是硬编码 URL 分支），
   所以新增的 `.html` 文件放进 `fs/` 并重新生成 `fsdata.c` 即可被访问。

2. **改网页后必须重新生成 `fsdata.c`**。
   `fs/` 是网页的唯一数据源，`Src/fsdata.c` 是生成文件（被 `fs.c` 用
   `#include` 包含，不单独参与编译）。手工改 `fs/` 下的页面后，
   需要重新生成 `fsdata.c`，否则网页内容不会更新。
   `fs/` 下的 `Thumbs.db` 是 Windows 缩略图缓存，未被编入，可以删掉。

3. **访问根路径 `/` 时的默认页面**由 `Src/httpd.c` 里的
   `g_psDefaultFilenames[]` 决定，依次尝试
   `/index.shtml` → `/index.ssi` → `/index.shtm` → `/index.html` → `/index.htm`。

4. **新增 CGI 接口**时，在 `Src/httpd_cgi_ssi.c` 的 `httpd_cgi_init()` 里
   往 `CGI_TAB[]` 注册 `{"/xxx.cgi", 处理函数}`，并同步修改
   `http_set_cgi_handlers(CGI_TAB, N)` 的个数。现有 LED handler 随板型编译。

5. **网页里的实时数据靠 SSI 标签**：本工程只注册了一个标签 `t`，
   页面里写 `<!--#t-->`，刷新时 `ADC_Handler()` 返回 4 个 ASCII 字符
   （电压值，单位 mV）。新增标签需同时改
   `Inc/httpd.h` 里的 `LWIP_HTTPD_MAX_TAG_NAME_LEN`。
   **`.shtml` 页面必须保留 `<meta http-equiv="refresh" content="1">`**，
   否则页面不会自动刷新，看不到数据变化。

6. 本工程是**裸机轮询**方式收包（主循环里 `ETH_CheckFrameReceived()`），
   没有用 ETH 中断。

## 八、资源占用

打开 Keil 构建日志，按所选 Target 的 `Program Size` 查看占用。
