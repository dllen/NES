# NES 模拟器代码阅读手册

本手册旨在帮助您理解 NES 模拟器项目的源代码。涵盖了项目结构、核心组件的逻辑分析以及 NES 模拟的关键知识点。

## 1. 项目结构

项目结构组织如下：

-   **`src/`**: 包含所有源代码文件。
    -   **`main.c`**: 应用程序的入口点。
    -   **`emulator.c/h`**: 核心模拟器结构体和主循环。
    -   **`cpu6502.c/h`**: MOS 6502 CPU 模拟。
    -   **`ppu.c/h`**: 图像处理单元 (PPU) 模拟。
    -   **`mmu.c/h`**: 内存管理单元 (MMU) 和内存映射。
    -   **`apu.c/h`**: 音频处理单元 (APU) 模拟。
    -   **`mappers/`**: 包含不同 NES Mapper 实现的目录。
    -   **`gfx.c/h`**: 图形上下文和 SDL 集成。
    -   **`controller.c/h`**, **`gamepad.c/h`**: 输入处理。
    -   **`utils.c/h`**: 实用工具函数。

## 2. 核心逻辑分析

### 2.1 模拟器生命周期 (`emulator.c`)

模拟器的生命周期在 `emulator.c` 中管理。

-   **初始化 (`init_emulator`)**:
    -   为 `Emulator` 结构体分配内存。
    -   使用 `load_file` 加载 ROM 文件。
    -   初始化子系统：`init_mem` (内存), `init_ppu` (PPU), `init_cpu` (CPU), `init_APU` (APU)。
    -   使用 SDL 设置图形上下文 (`GraphicsContext`)。

-   **主循环 (`run_emulator`)**:
    -   循环运行直到 `emulator->exit` 被设置。
    -   **输入处理**: 轮询 SDL 事件并更新控制器状态 (`update_joypad`)。
    -   **执行循环**:
        -   同步运行 CPU、PPU 和 APU。
        -   **NTSC 制式**: 1 个 CPU 周期对应 3 个 PPU 周期。
        -   **PAL 制式**: 1 个 CPU 周期对应 3.2 个 PPU 周期 (近似值)。
        -   循环持续直到 `ppu->render` 被设置 (表示一帧已准备好)。
    -   **渲染**: 调用 `render_graphics` 将缓冲区绘制到屏幕上。
    -   **计时**: 使用计时器维持正确的帧率 (NTSC 为 60Hz, PAL 为 50Hz)。

### 2.2 CPU 模拟 (`cpu6502.c`)

CPU 在 `cpu6502.c` 中进行模拟。

-   **状态**: `c6502` 结构体保存寄存器 (`ac`, `x`, `y`, `sp`, `pc`, `sr`) 和标志位。
-   **执行 (`execute`)**:
    -   获取 `pc` 处的操码 (opcode)。
    -   在 `instructionLookup` 中查找指令。
    -   执行指令 (例如 `LDA`, `STA`, `ADC`)。
    -   更新周期和标志位 (`N`, `Z`, `C`, `V` 等)。
-   **中断**:
    -   处理 NMI (不可屏蔽中断), IRQ (中断请求) 和 RESET (复位)。
    -   `interrupt_` 函数将 PC 和 SR 压入堆栈并跳转到中断向量。

### 2.3 PPU 模拟 (`ppu.c`)

PPU 逐行渲染图形。

-   **状态**: `PPU` 结构体保存 VRAM, OAM (对象属性内存), 调色板 (Palette) 和内部寄存器 (`v`, `t`, `x`, `w`)。
-   **执行 (`execute_ppu`)**:
    -   每个 CPU 周期调用 3 次。
    -   跟踪扫描线 (`scanlines`) 和点 (`dots`)。
    -   **背景渲染**: 获取名称表 (nametable) 字节、属性表 (attribute) 字节和图案表 (pattern table) 字节以渲染像素。
    -   **精灵 (Sprite) 渲染**: 评估当前扫描线上的精灵并进行渲染。
    -   **计时**: 在垂直消隐 (V-Blank) 开始时 (扫描线 241) 生成 NMI。
-   **内存访问**:
    -   `read_vram` / `write_vram`: 处理对 VRAM, 图案表 (CHR-ROM/RAM) 和调色板的访问。

### 2.4 内存管理 (`mmu.c`)

MMU 处理 CPU 的内存映射。

-   **地址空间 (16位, 64KB)**:
    -   `0x0000 - 0x1FFF`: 内部 RAM (2KB, 镜像)。
    -   `0x2000 - 0x3FFF`: PPU 寄存器 (8 个寄存器, 镜像)。
    -   `0x4000 - 0x4017`: APU 和 I/O 寄存器。
    -   `0x4020 - 0xFFFF`: 卡带空间 (PRG-ROM, PRG-RAM, Mapper 寄存器)。
-   **`read_mem` / `write_mem`**:
    -   根据地址将读/写操作分发到相应的组件。
    -   处理镜像 (例如 PPU 寄存器)。
    -   将卡带空间的访问转发给 Mapper。

## 3. 关键知识点

### 3.1 MOS 6502 架构
-   **寄存器**: 累加器 (A), 变址寄存器 (X, Y), 堆栈指针 (SP), 程序计数器 (PC), 状态寄存器 (SR)。
-   **标志位**: 负数 (N), 溢出 (V), 中断 (B), 十进制 (D), 中断禁用 (I), 零 (Z), 进位 (C)。
-   **小端序 (Little Endian)**: 16 位值存储时低字节在前。

### 3.2 NES PPU 架构
-   **名称表 (Nametables)**: 定义背景的 32x30 瓦片网格。
-   **图案表 (Pattern Tables)**: 存储实际的瓦片图形 (8x8 像素, 每像素 2 位)。
-   **属性表 (Attribute Tables)**: 定义 4x4 瓦片块的颜色调色板。
-   **OAM**: 存储 64 个精灵的数据 (Y 坐标, 瓦片索引, 属性, X 坐标)。
-   **滚动**: 由 `v` (当前 VRAM 地址) 和 `t` (临时 VRAM 地址) 寄存器控制 (Loopy 的滚动逻辑)。

### 3.3 Mappers
-   NES CPU 地址空间有限。Mapper 允许卡带将 PRG-ROM 和 CHR-ROM 的不同 bank 切换到可见地址空间，从而支持更大的游戏。
-   常见 Mapper: MMC1, MMC3, UxROM, CNROM。

### 3.4 SDL 集成
-   模拟器使用 SDL2 进行跨平台窗口管理、输入和音频处理。
-   **图形**: 使用来自 PPU 的像素缓冲区更新纹理并渲染到窗口。
-   **输入**: SDL 事件映射到 NES 控制器按钮。
