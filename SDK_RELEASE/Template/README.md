# MH242x Multi-IDE Template Project

本目录提供 **MH242x** 系列 MCU 的多开发环境标准模板工程，内置 **USART1 DMA + IDLE 不定长接收示例**（PA9/PA10，115200 8N1），默认已包含 `MH242xLib` 全部标准外设驱动与 `BSP`，用户可直接将 `ModuleTest` 中任意外设例程代码拷贝至 `src/main.c` 中编译运行。

## 目录结构

```text
Template/
├── inc/                    # 共用头文件 (mh242x_conf.h, mh242x_it.h)
├── src/                    # 共用源码 (main.c, mh242x_it.c，已适配三端 printf 重定向)
├── MDK-ARM/                # Keil MDK 工程 (AC5 / AC6)
├── EWARM/                  # IAR EWARM 工程
└── GCC_CMake/              # GNU ARM GCC 工程 (支持 CMake、Makefile 与 VS Code)
```

对应的启动文件与链接脚本统一维护在：
- `Libraries/Device/MH242x/Source/startup/arm/` (Keil)
- `Libraries/Device/MH242x/Source/startup/iar/` (IAR `.s` & `.icf`)
- `Libraries/Device/MH242x/Source/startup/gcc/` (GCC `.s` & `.ld`)

## 各开发环境使用方式

### 1. Keil MDK (`MDK-ARM/`)
1. 安装官方 `Megahunt.MH242x_DFP` 芯片支持包。
2. 双击打开 `MDK-ARM/Project.uvprojx`，点击 Build / Download 即可。
3. 工程已开启 `One ELF Section per Function` (`--split_sections`)，未使用的外设驱动会自动裁剪。

### 2. IAR EWARM (`EWARM/`)
1. 使用 IAR EWARM 打开 `EWARM/Project.eww`。
2. 如需修改 Flash/RAM 大小，调整 `Libraries/Device/MH242x/Source/startup/iar/mh242x_flash.icf`。
3. 如使用 J-Link / CMSIS-DAP 烧录，请在工程 `Debugger` 选项中选择对应调试器及 MH242x Flash Loader。

### 3. GCC + Makefile / CMake / VS Code (`GCC_CMake/`)
前置依赖：`arm-none-eabi-gcc`（已加入系统 `PATH`），以及 `make` 或 `cmake + ninja`。

* **方式 A：Makefile 构建**
  ```bash
  cd Template/GCC_CMake
  make -j4
  ```
  产物生成在 `build/MH242x_Template.elf` / `.hex` / `.bin`。

* **方式 B：CMake 构建**
  ```bash
  cd Template/GCC_CMake
  cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
  cmake --build build
  ```

* **方式 C：VS Code 一键编译调试**
  使用 VS Code 打开 `Template/GCC_CMake` 目录，推荐安装 `C/C++` 与 `Cortex-Debug` 插件，按 `Ctrl+Shift+B` 编译，按 `F5` 启动 J-Link 或 pyOCD 调试。
