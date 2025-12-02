# NES 模拟器核心代码中文注释 (面向 C 语言初学者)

本文档选取了 NES 模拟器项目中的核心代码片段，并添加了详细的中文注释，旨在帮助 C 语言初学者理解模拟器的工作原理和 C 语言的实际应用。

## 1. 程序入口 (`src/main.c`)

`main` 函数是 C 程序的入口点。

```c
#include "emulator.h"
#include "utils.h"
#include <SDL3/SDL_main.h>

// main 函数：程序的执行从这里开始
// argc: 命令行参数的个数
// argv: 命令行参数的字符串数组
int main(int argc, char *argv[]){

    // 声明一个 Emulator 结构体变量，用于存储模拟器的所有状态
    struct Emulator emulator;
    
    // 初始化模拟器
    // 传入 emulator 的地址 (&emulator)，以便函数可以修改它
    // 将命令行参数传递给初始化函数，用于加载 ROM 文件等
    init_emulator(&emulator, argc, argv);
    
    // 运行模拟器的主循环
    // 这个函数会一直运行，直到用户关闭模拟器
    run_emulator(&emulator);

    // 模拟器运行结束，打印统计信息
    // LOG 是一个宏或函数，用于输出日志信息
    // emulator.time_diff 记录了运行时间（毫秒）
    LOG(INFO, "Play time %d min", (uint64_t)emulator.time_diff / 60000); // 打印游戏时间（分钟）
    
    // 计算并打印平均帧率 (FPS)
    // (emulator.ppu.frames * 1000) 将帧数转换为毫秒单位，然后除以总时间
    LOG(INFO, "Frame rate: %.4f fps", (double)(emulator.ppu.frames * 1000) / emulator.time_diff);
    
    // 打印音频采样率
    LOG(INFO, "Audio sample rate: %.4f Hz", (double)(emulator.apu.sampler.samples * 1000) / emulator.time_diff);
    
    // 打印 CPU 平均时钟频率 (MHz)
    LOG(INFO, "CPU clock speed: %.4f MHz", ((double)emulator.cpu.t_cycles / (1000 * emulator.time_diff)));

    // 释放模拟器占用的资源（如内存、SDL 上下文等）
    free_emulator(&emulator);

    // 返回 0 表示程序成功退出
    return 0;
}
```

## 2. 模拟器主循环 (`src/emulator.c`)

`run_emulator` 函数包含了模拟器的核心循环，负责协调 CPU、PPU 和输入处理。

```c
// 运行模拟器的主函数
void run_emulator(struct Emulator* emulator){
    // ... (省略部分初始化代码) ...

    // 获取各个子系统的指针，方便后续访问
    // 使用指针可以避免拷贝大的结构体，提高效率
    struct JoyPad* joy1 = &emulator->mem.joy1;
    struct PPU* ppu = &emulator->ppu;
    struct c6502* cpu = &emulator->cpu;
    struct APU* apu = &emulator->apu;
    struct GraphicsContext* g_ctx = &emulator->g_ctx;
    struct Timer* timer = &emulator->timer;
    
    SDL_Event e; // 用于存储 SDL 事件（如键盘按键）

    // 主循环：只要 emulator->exit 不为真（非 0），就一直循环
    while (!emulator->exit) {
        
        // 标记帧开始时间，用于控制帧率
        mark_start(timer);
        
        // 处理 SDL 事件
        // SDL_PollEvent 会从事件队列中取出一个事件，如果有事件返回 1，否则返回 0
        while (SDL_PollEvent(&e)) {
            // 更新手柄状态
            update_joypad(joy1, &e);
            // ... (省略部分按键处理代码) ...
            
            // 检查是否按下退出键或关闭窗口
            switch (e.type) {
                case SDL_EVENT_QUIT:
                    emulator->exit = 1; // 设置退出标志
                    break;
                // ...
            }
        }

        // 如果没有暂停，则执行模拟逻辑
        if(!emulator->pause){
            // NTSC 制式下，PPU 和 CPU 的时钟比例
            if(emulator->type == NTSC) {
                // 循环执行，直到 PPU 完成一帧的渲染 (ppu->render 被置位)
                while (!ppu->render) {
                    // PPU 运行速度是 CPU 的 3 倍
                    execute_ppu(ppu);
                    execute_ppu(ppu);
                    execute_ppu(ppu);
                    // 执行一条 CPU 指令
                    execute(cpu);
                    // 执行 APU (音频) 逻辑
                    execute_apu(apu);
                }
            } else {
                // PAL 制式处理 (省略)
            }

            // 渲染图形到屏幕
            // g_ctx 是图形上下文，ppu->screen 是显存缓冲区
            render_graphics(g_ctx, ppu->screen);
            
            // 重置渲染标志，准备下一帧
            ppu->render = 0;
            
            // 处理音频队列
            queue_audio(apu, g_ctx);
            
            // 标记帧结束时间
            mark_end(timer);
            
            // 等待，直到达到目标帧率（例如 60 FPS）
            // 如果处理太快，这里会休眠一段时间
            adjusted_wait(timer);
        } else {
            // 如果暂停了，就简单休眠一小段时间，避免占用过多 CPU
            wait_ms(IDLE_SLEEP);
        }
    }
    // ... (清理代码) ...
}
```

## 3. CPU 指令执行 (`src/cpu6502.c`)

`execute` 函数模拟了 CPU 获取并执行指令的过程。

```c
// 执行一条 CPU 指令
void execute(c6502* ctx){
    // ... (省略周期计数和中断检查代码) ...

    // 如果当前指令周期数减为 0，说明上一条指令执行完毕，需要取下一条指令
    if(ctx->cycles == 0) {
        // ...
        
        // 取指 (Fetch): 从内存中读取当前 PC (程序计数器) 指向的字节
        // ctx->pc++ 表示读取后 PC 自动加 1
        uint8_t opcode = read_mem(ctx->memory, ctx->pc++);
        
        // 译码 (Decode): 根据操作码 (opcode) 查找指令表
        // instructionLookup 是一个数组，存储了所有指令的信息
        ctx->instruction = &instructionLookup[opcode];
        
        // 获取操作数地址
        ctx->address = get_address(ctx);
        
        // ... (省略 BRK 指令处理) ...

        // 查找该指令需要的周期数
        ctx->cycles += cycleLookup[opcode];
        
        // ...
        return;
    }

    // ... (省略周期等待代码) ...

    // 执行 (Execute): 根据指令的操作码进行相应的操作
    // switch 语句根据 opcode 跳转到不同的分支
    switch (ctx->instruction->opcode) {

        // LDA: Load Accumulator (将数据加载到累加器)
        case LDA:
            // 从内存读取数据到累加器 (ac)
            ctx->ac = read_mem(ctx->memory, address);
            // 设置零标志 (Z) 和负数标志 (N)
            set_ZN(ctx, ctx->ac);
            break;
            
        // STA: Store Accumulator (将累加器的数据存入内存)
        case STA:
            // 将累加器 (ac) 的值写入内存地址
            write_mem(ctx->memory, address, ctx->ac);
            break;
            
        // ADC: Add with Carry (带进位加法)
        case ADC: {
            uint8_t opr = read_mem(ctx->memory, address);
            // 执行加法：累加器 + 操作数 + 进位标志
            uint16_t sum = ctx->ac + opr + ((ctx->sr & CARRY) != 0);
            // ... (设置标志位: 进位、溢出等) ...
            ctx->ac = sum; // 更新累加器
            break;
        }
        
        // ... (其他指令) ...
        
        default:
            break;
    }
}
```

## 4. 内存读写 (`src/mmu.c`)

`read_mem` 和 `write_mem` 函数模拟了 NES 的内存映射机制。

```c
// 从内存读取一个字节
uint8_t read_mem(Memory* mem, uint16_t address){
    // 0x0000 - 0x1FFF: 内部 RAM (2KB)
    // RAM_END 是 0x2000
    if(address < RAM_END) {
        // NES 的 RAM 只有 2KB (0x800)，但地址空间有 8KB
        // 所以高地址是低地址的镜像 (Mirroring)
        // 使用取模运算 % RAM_SIZE (0x800) 来实现镜像
        mem->bus = mem->RAM[address % RAM_SIZE];
        return mem->bus;
    }
    
    // ... (处理 PPU 寄存器镜像) ...

    // 0x2000 - 0x4017: I/O 寄存器 (PPU, APU, 手柄)
    if(address < IO_REG_END){
        PPU* ppu = &mem->emulator->ppu;
        switch (address) {
            case PPU_STATUS:
                // 读取 PPU 状态寄存器
                // ...
                return mem->bus;
            case JOY1:
                // 读取 1 号手柄状态
                // ...
                return mem->bus;
            // ...
        }
    }

    // 0x4020 - 0xFFFF: 卡带空间 (ROM)
    // 调用 Mapper 的读取函数，因为不同的卡带 (Mapper) 有不同的映射方式
    mem->bus = mem->mapper->read_ROM(mem->mapper, address);
    return mem->bus;
}

// 向内存写入一个字节
void write_mem(Memory* mem, uint16_t address, uint8_t value){
    // ... (内部 RAM 写入) ...

    // I/O 寄存器写入
    if(address < IO_REG_END){
        PPU* ppu = &mem->emulator->ppu;
        
        switch (address) {
            case PPU_CTRL:
                // 写入 PPU 控制寄存器
                set_ctrl(ppu, value);
                break;
            case OAM_DMA:
                // 启动 DMA (直接内存访问)，用于快速拷贝精灵数据
                dma(ppu, value);
                break;
            // ...
        }
        return;
    }

    // 卡带空间写入 (通常用于 Mapper 寄存器切换 Bank)
    mem->mapper->write_ROM(mem->mapper, address, value);
}
```

## 5. PPU 图形渲染 (`src/ppu.c`)

`execute_ppu` 模拟了 PPU 的工作流程，包括背景和精灵的渲染。

```c
// 执行 PPU 逻辑
void execute_ppu(PPU* ppu){
    // 扫描线 0-239: 可见区域
    if(ppu->scanlines < VISIBLE_SCANLINES){
        // 每一行有 256 个可见点 (VISIBLE_DOTS)
        if(ppu->dots > 0 && ppu->dots <= VISIBLE_DOTS){
            // ...
            
            // 如果背景显示开启
            if(ppu->mask & SHOW_BG){
                // 计算当前像素的背景颜色索引
                palette_addr = render_background(ppu);
                // ...
            }
            
            // 如果精灵显示开启
            if(ppu->mask & SHOW_SPRITE){
                // 计算当前像素的精灵颜色索引
                palette_addr_sp = render_sprites(ppu, palette_addr, &back_priority);
            }
            
            // ... (优先级处理：决定显示背景还是精灵) ...

            // 从调色板中查找最终的 RGB 颜色
            palette_addr = ppu->palette[palette_addr];
            // 将颜色写入显存缓冲区 (screen)
            // 这是一个一维数组，通过 行 * 宽度 + 列 来定位像素
            ppu->screen[ppu->scanlines * VISIBLE_DOTS + ppu->dots - 1] = nes_palette[palette_addr];
        }
        // ...
    }
    // 扫描线 241: 进入垂直消隐期 (V-Blank)
    else if(ppu->scanlines < ppu->scanlines_per_frame){
        if(ppu->dots == 1 && ppu->scanlines == VISIBLE_SCANLINES + 1){
            // 设置 V-Blank 标志
            ppu->status |= V_BLANK;
            // 触发 NMI 中断，通知 CPU 一帧渲染结束
            update_NMI(ppu);
        }
    }
    // ...
    
    // 更新点和扫描线计数器
    if(++ppu->dots >= DOTS_PER_SCANLINE) {
        if (ppu->scanlines++ >= ppu->scanlines_per_frame)
            ppu->scanlines = 0; // 新的一帧开始
        ppu->dots = 0;
    }
}
```
