#include <string.h>
#include "mmu.h"
#include "emulator.h"
#include "utils.h"

// 函数：初始化内存管理单元 (MMU - Memory Management Unit)
// 参数：emulator - 模拟器实例指针
void init_mem(Emulator* emulator){
    Memory* mem = &emulator->mem;
    // 建立内存与模拟器的双向引用
    mem->emulator = emulator;
    mem->mapper = &emulator->mapper;

    // 清空 2KB 内部 RAM (0x0000-0x07FF)
    // NES 只有 2KB 的内部 RAM，但地址空间有 8KB，通过镜像实现
    memset(mem->RAM, 0, RAM_SIZE);
    
    // 初始化两个手柄
    init_joypad(&mem->joy1, 0);
    init_joypad(&mem->joy2, 1);
}

// 函数：获取内存地址的直接指针
// 参数：mem - 内存结构体指针, address - 16位地址
// 返回：指向实际内存的指针，如果地址不可直接访问则返回 NULL
// 用途：某些操作需要直接访问内存（如 DMA），而不是通过 read/write 函数
uint8_t* get_ptr(Memory* mem, uint16_t address){
    // 0x0000-0x1FFF: 内部 RAM 区域（实际只有 2KB，其余是镜像）
    if(address < 0x2000)
        return mem->RAM + (address % 0x800);
    
    // 0x6000-0x7FFF: 卡带 SRAM 区域（用于存档）
    if(address > 0x6000 && address < 0x8000 && mem->mapper->PRG_RAM != NULL)
        return mem->mapper->PRG_RAM + (address - 0x6000);
    
    // 其他地址（寄存器、ROM）不能直接访问
    return NULL;
}

// 函数：向内存写入一个字节
// 参数：mem - 内存结构体指针, address - 16位地址, value - 要写入的值
// 这是 NES 内存映射的核心函数，负责将写操作路由到正确的硬件组件
void write_mem(Memory* mem, uint16_t address, uint8_t value){
    // 保存旧的总线值（用于某些寄存器的部分更新）
    uint8_t old = mem->bus;
    // 更新总线值
    mem->bus = value;

    // 0x0000-0x1FFF: 内部 RAM
    // RAM_END = 0x2000
    if(address < RAM_END) {
        // 使用取模实现镜像：0x0800-0x1FFF 映射到 0x0000-0x07FF
        mem->RAM[address % RAM_SIZE] = value;
        return;
    }

    // 0x2000-0x3FFF: PPU 寄存器（每 8 字节镜像一次）
    // 解析镜像寄存器：将 0x2008-0x3FFF 映射回 0x2000-0x2007
    if(address < IO_REG_MIRRORED_END)
        address = 0x2000 + (address - 0x2000) % 0x8;

    // 0x2000-0x4017: I/O 寄存器（PPU、APU、手柄）
    if(address < IO_REG_END){
        PPU* ppu = &mem->emulator->ppu;
        APU* apu = &mem->emulator->apu;

        // 根据寄存器地址分发写操作
        switch (address) {
            // === PPU 寄存器 (0x2000-0x2007) ===
            case PPU_CTRL:    // 0x2000: PPU 控制寄存器
                ppu->bus = value;
                set_ctrl(ppu, value);
                break;
            case PPU_MASK:    // 0x2001: PPU 遮罩寄存器（控制显示开关）
                ppu->bus = value;
                ppu->mask = value;
                break;
            case PPU_SCROLL:  // 0x2005: 滚动位置寄存器
                ppu->bus = value;
                set_scroll(ppu, value);
                break;
            case PPU_ADDR:    // 0x2006: PPU 地址寄存器
                ppu->bus = value;
                set_address(ppu, value);
                break;
            case PPU_DATA:    // 0x2007: PPU 数据端口
                ppu->bus = value;
                write_ppu(ppu, value);
                break;
            case OAM_ADDR:    // 0x2003: 精灵 RAM 地址
                ppu->bus = value;
                set_oam_address(ppu, value);
                break;
            case OAM_DMA:     // 0x4014: DMA 传输（快速拷贝 256 字节到精灵 RAM）
                dma(ppu, value);
                break;
            case OAM_DATA:    // 0x2004: 精灵 RAM 数据端口
                ppu->bus = value;
                write_oam(ppu, value);
                break;
            case PPU_STATUS:  // 0x2002: PPU 状态寄存器（只读，写入被忽略）
                ppu->bus = value;
                break;
            
            // === 手柄寄存器 ===
            case JOY1:        // 0x4016: 手柄 1 和手柄 2 的 strobe
                write_joypad(&mem->joy1, value);
                write_joypad(&mem->joy2, value);
                mem->bus = (old & 0xf0) | value & 0xf;
                break;
            
            // === APU 寄存器 (0x4000-0x4017) ===
            // 方波通道 1
            case APU_P1_CTRL:
                set_pulse_ctrl(&apu->pulse1, value);
                break;
            case APU_P1_RAMP:
                set_pulse_sweep(&apu->pulse1, value);
                break;
            case APU_P1_FT:
                set_pulse_timer(&apu->pulse1, value);
                break;
            case APU_P1_CT:
                set_pulse_length_counter(&apu->pulse1, value);
                break;
            
            // 方波通道 2
            case APU_P2_CTRL:
                set_pulse_ctrl(&apu->pulse2, value);
                break;
            case APU_P2_RAMP:
                set_pulse_sweep(&apu->pulse2, value);
                break;
            case APU_P2_FT:
                set_pulse_timer(&apu->pulse2, value);
                break;
            case APU_P2_CT:
                set_pulse_length_counter(&apu->pulse2, value);
                break;
            
            // 三角波通道
            case APU_TRI_LINEAR_COUNTER:
                set_tri_counter(&apu->triangle, value);
                break;
            case APU_TRI_FREQ1:
                set_tri_timer_low(&apu->triangle, value);
                break;
            case APU_TRI_FREQ2:
                set_tri_length(&apu->triangle, value);
                break;
            
            // 噪音通道
            case APU_NOISE_CTRL:
                set_noise_ctrl(&apu->noise, value);
                break;
            case APU_NOISE_FREQ1:
                set_noise_period(apu, value);
                break;
            case APU_NOISE_FREQ2:
                set_noise_length(&apu->noise, value);
                break;
            
            // DMC (Delta Modulation Channel) 采样通道
            case APU_DMC_ADDR:
                set_dmc_addr(&apu->dmc, value);
                break;
            case APU_DMC_CTRL:
                set_dmc_ctrl(apu, value);
                break;
            case APU_DMC_DA:
                set_dmc_da(&apu->dmc, value);
                break;
            case APU_DMC_LEN:
                set_dmc_length(&apu->dmc, value);
                break;
            
            // APU 控制寄存器
            case FRAME_COUNTER:
                set_frame_counter_ctrl(apu, value);
                break;
            case APU_STATUS:
                set_status(apu, value);
                break;
            
            default:
                break;
        }
        return;
    }

    // 0x4020-0xFFFF: 卡带空间（ROM、SRAM）
    // 委托给 Mapper 处理（不同的卡带有不同的内存映射方式）
    mem->mapper->write_ROM(mem->mapper, address, value);
}
// 函数：从内存读取一个字节
// 参数：mem - 内存结构体指针, address - 16位地址
// 返回：读取到的字节值
// 这是 NES 内存映射的另一个核心函数，负责将读操作路由到正确的硬件组件
uint8_t read_mem(Memory* mem, uint16_t address){
    // 0x0000-0x1FFF: 内部 RAM
    if(address < RAM_END) {
        // 使用取模实现镜像
        mem->bus = mem->RAM[address % RAM_SIZE];
        return mem->bus;
    }
    
    // 0x2000-0x3FFF: PPU 寄存器（每 8 字节镜像一次）
    // 解析镜像寄存器：将 0x2008-0x3FFF 映射回 0x2000-0x2007
    if(address < IO_REG_MIRRORED_END)
        address = 0x2000 + (address - 0x2000) % 0x8;

    // 0x2000-0x4017: I/O 寄存器（PPU、APU、手柄）
    if(address < IO_REG_END){
        PPU* ppu = &mem->emulator->ppu;
        switch (address) {
            case PPU_STATUS:  // 0x2002: PPU 状态寄存器
                // 读取状态寄存器有副作用：
                // 1. 保留低 5 位（来自 PPU 总线）
                ppu->bus &= 0x1f;
                // 2. 高 3 位来自实际的状态标志
                ppu->bus |= read_status(ppu) & 0xe0;
                mem->bus = ppu->bus;
                return mem->bus;
            
            case OAM_DATA:    // 0x2004: 精灵 RAM 数据端口
                mem->bus = ppu->bus = read_oam(ppu);
                return mem->bus;
            
            case PPU_DATA:    // 0x2007: PPU 数据端口
                mem->bus = ppu->bus = read_ppu(ppu);
                return mem->bus;
            
            // 以下寄存器是只写的，读取时返回 PPU 总线上的旧值（"open bus"）
            case PPU_CTRL:    // 0x2000
            case PPU_MASK:    // 0x2001
            case PPU_SCROLL:  // 0x2005
            case PPU_ADDR:    // 0x2006
            case OAM_ADDR:    // 0x2003
                // PPU open bus: 返回总线上最后一次写入的值
                mem->bus = ppu->bus;
                return mem->bus;
            
            case JOY1:        // 0x4016: 手柄 1
                // 保留高 3 位，低 5 位来自手柄数据
                mem->bus &= 0xe0;
                mem->bus |= read_joypad(&mem->joy1) & 0x1f;
                return mem->bus;
            
            case JOY2:        // 0x4017: 手柄 2
                mem->bus &= 0xe0;
                mem->bus |= read_joypad(&mem->joy2) & 0x1f;
                return mem->bus;
            
            case APU_STATUS:  // 0x4015: APU 状态寄存器
                return read_apu_status(&mem->emulator->apu);
            
            default:
                // 其他寄存器：open bus（返回总线上的旧值）
                return mem->bus;
        }
    }

    // 0x4020-0xFFFF: 卡带空间（ROM）
    // 委托给 Mapper 处理
    mem->bus = mem->mapper->read_ROM(mem->mapper, address);
    return mem->bus;
}
