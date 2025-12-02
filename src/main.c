// 包含模拟器核心头文件
#include "emulator.h"
// 包含工具函数（如日志输出）
#include "utils.h"
// SDL3 主函数支持（跨平台入口点）
#include <SDL3/SDL_main.h>


// 主函数：程序的入口点
// argc: 命令行参数个数
// argv: 命令行参数数组（argv[0]是程序名，argv[1]通常是ROM文件路径）
int main(int argc, char *argv[]){

    // 声明模拟器结构体
    // Emulator 包含了 CPU、PPU、APU、内存等所有子系统
    struct Emulator emulator;
    
    // 初始化模拟器
    // 这个函数会：
    // 1. 加载 ROM 文件
    // 2. 初始化 CPU、PPU、APU
    // 3. 设置内存映射
    // 4. 创建 SDL 窗口和渲染器
    init_emulator(&emulator, argc, argv);
    
    // 运行模拟器主循环
    // 这个函数会一直运行，直到用户关闭窗口或按下退出键
    // 主循环负责：
    // 1. 处理用户输入（手柄按键）
    // 2. 执行 CPU 指令
    // 3. 渲染 PPU 图形
    // 4. 播放 APU 音频
    run_emulator(&emulator);

    // 模拟器退出后，打印统计信息
    
    // 打印游戏运行时间（分钟）
    // time_diff 是总运行时间（毫秒），除以 60000 转换为分钟
    LOG(INFO, "Play time %d min", (uint64_t)emulator.time_diff / 60000);
    
    // 打印平均帧率 (FPS - Frames Per Second)
    // ppu.frames 是总渲染帧数，乘以 1000 后除以时间得到每秒帧数
    LOG(INFO, "Frame rate: %.4f fps", (double)(emulator.ppu.frames * 1000) / emulator.time_diff);
    
    // 打印音频采样率 (Hz)
    // apu.sampler.samples 是总音频采样数
    LOG(INFO, "Audio sample rate: %.4f Hz", (double)(emulator.apu.sampler.samples * 1000) / emulator.time_diff);
    
    // 打印 CPU 平均时钟速度 (MHz)
    // cpu.t_cycles 是 CPU 执行的总周期数
    // NES 的 CPU 理论频率约为 1.79 MHz (NTSC)
    LOG(INFO, "CPU clock speed: %.4f MHz", ((double)emulator.cpu.t_cycles / (1000 * emulator.time_diff)));

    // 释放模拟器占用的所有资源
    // 包括：SDL 窗口、纹理、音频设备、内存等
    free_emulator(&emulator);

    // 返回 0 表示程序正常退出
    return 0;
}