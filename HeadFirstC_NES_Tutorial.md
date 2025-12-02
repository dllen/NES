# 嗨翻 C 语言：NES 模拟器实战篇

欢迎来到 **嗨翻 C 语言 (Head First C)** 的 NES 模拟器特别版！

你是否厌倦了枯燥的 `Hello World` 和数学计算？今天，我们将深入一个**真正的**、**好玩的**项目——NES 游戏模拟器，来学习 C 语言的核心概念。

别担心，我们不会让你从头写一个模拟器（虽然那很酷），而是带你像侦探一样，在现有的代码中寻找 C 语言的秘密武器。

---

## 第一章：结构体与指针 —— 模拟器的“蓝图”

想象一下，你要造一台 NES 游戏机。你需要 CPU、显卡 (PPU)、内存、手柄... 在 C 语言中，我们怎么把这些零件组装在一起呢？

**答案是：结构体 (Structs)！**

### 1.1 结构体：把零件打包

在 `src/emulator.h` 中，我们找到了模拟器的“设计图”：

```c
typedef struct Emulator{
    c6502 cpu;          // 大脑：CPU
    PPU ppu;            // 显卡：PPU
    APU apu;            // 声卡：APU
    Memory mem;         // 内存
    Mapper mapper;      // 卡带映射器
    GraphicsContext g_ctx; // 屏幕和窗口
    // ... 其他状态
} Emulator;
```

**嗨翻要点**：
*   `struct` 就像一个**包裹**，把不同类型的数据（CPU、PPU、内存）打包成一个新的类型 `Emulator`。
*   这样，我们只要传递一个 `Emulator` 变量，就相当于把整台游戏机都传过去了！

### 1.2 指针：遥控器

现在我们有了 `Emulator` 这个大家伙，但我们不想每次用它的时候都把它“复制”一份（那太慢了，而且占地方）。我们想要的是一个“遥控器”，直接操作那台唯一的游戏机。

**这个遥控器，就是指针 (Pointer)。**

看看 `src/main.c`：

```c
int main(int argc, char *argv[]){
    struct Emulator emulator; // 造了一台游戏机
    
    // 注意那个 '&' 符号！
    // 我们把 emulator 的地址（遥控器）传给了初始化函数
    init_emulator(&emulator, argc, argv); 
    
    // ...
}
```

而在 `init_emulator` 函数里（`src/emulator.c`）：

```c
// 这里的 '*' 表示 emulator 是一个指针（遥控器）
void init_emulator(struct Emulator* emulator, int argc, char *argv[]){
    // 使用 '->' 来通过遥控器操作里面的零件
    emulator->exit = 0; 
    // 这相当于 (*emulator).exit = 0;
}
```

**嗨翻时刻**：
*   `&` 取地址符：给我这个变量的“门牌号”。
*   `*` 指针声明：我是一个存“门牌号”的变量。
*   `->` 箭头操作符：顺着这个地址找过去，操作里面的成员。**这是 C 语言中最帅的操作符！**

---

## 第二章：位运算 —— 拨动开关的艺术

NES 是一台古老的机器，它非常节省空间。很多时候，一个字节（8位）里的每一位（Bit）都代表一个开关。比如，CPU 的状态寄存器 (Status Register)。

### 2.1 掩码 (Mask)：只看我想看的

在 `src/cpu6502.h` 中，我们定义了一堆开关：

```c
typedef enum{
    NEGATIVE    = 1 << 7, // 第 7 位：负数标志 (10000000)
    OVERFLW     = 1 << 6, // 第 6 位：溢出标志 (01000000)
    // ...
    ZERO        = 1 << 1, // 第 1 位：零标志   (00000010)
    CARRY       = 1       // 第 0 位：进位标志 (00000001)
} ProcessorFlag;
```

**场景**：我想知道 CPU 现在是不是“零”状态 (Zero Flag Set)？

**代码** (`src/cpu6502.c`)：

```c
// ctx->sr 是状态寄存器 (Status Register)
if (ctx->sr & ZERO) { 
    // 这里的 '&' 是按位与运算
    // 只有当 ctx->sr 的第 1 位也是 1 时，结果才不为 0
    printf("它是零！\n");
}
```

### 2.2 设置与清除：精准打击

**场景**：我要把“进位标志”打开（设为 1），或者关掉（设为 0）。

**打开 (Set)**：使用 `|` (按位或)
```c
ctx->sr |= CARRY; 
// 相当于 ctx->sr = ctx->sr | 00000001;
// 不管原来最后一位是什么，现在肯定是 1。其他位不变。
```

**关掉 (Clear)**：使用 `& ~` (按位与 + 取反)
```c
ctx->sr &= ~CARRY;
// ~CARRY 变成了 11111110
// 任何数和 0 做“与”运算，都会变成 0。
// 所以最后一位被强制清零了。其他位和 1 做“与”，保持不变。
```

**嗨翻要点**：
*   位运算是底层编程的**魔法棒**。
*   `<<` 左移：把 1 挪到你想要的位置。
*   `|` 用来打开开关。
*   `&` 用来检查开关，或者配合 `~` 关掉开关。

---

## 第三章：内存管理 —— 借了要还

在 C 语言中，内存就像图书馆的书，借了必须还，否则内存会泄漏 (Memory Leak)，最后程序就崩了。

### 3.1 malloc：我要借空间

在 `src/ppu.c` 中，我们需要一块地方来存屏幕上的像素点：

```c
void init_ppu(struct Emulator* emulator){
    // ...
    // 计算屏幕需要多少字节
    screen_size = sizeof(uint32_t) * VISIBLE_SCANLINES * VISIBLE_DOTS;
    
    // malloc: Memory Allocation (内存分配)
    // 操作系统，给我一块 screen_size 这么大的地盘！
    ppu->screen = malloc(screen_size);
    
    // ...
}
```

### 3.2 free：还回去

当模拟器关闭时，我们必须把这块地盘还给操作系统。看 `src/ppu.c` 的 `exit_ppu`：

```c
void exit_ppu(PPU* ppu) {
    if(ppu->screen != NULL) {
        // free: 释放内存
        // 这块地盘我用完了，拿走吧！
        free(ppu->screen);
    }
}
```

**嗨翻警示**：
*   `malloc` 返回的是一个 `void*` 指针，指向分配好的内存首地址。
*   每一次 `malloc`，都必须对应一个 `free`。
*   如果你忘了 `free`，你的程序就会像贪吃蛇一样，吃掉越来越多的内存，直到电脑卡死。

---

## 第四章：主循环 —— 永动机

所有游戏，本质上都是一个巨大的 `while` 循环。

看 `src/emulator.c` 的 `run_emulator`：

```c
while (!emulator->exit) { // 只要没说要退出...
    
    // 1. 看看玩家按了什么键 (Input)
    while (SDL_PollEvent(&e)) {
        update_joypad(joy1, &e);
    }

    // 2. 算算游戏里发生了什么 (Update)
    // CPU 跑一步，PPU 跑三步 (NTSC)
    while (!ppu->render) {
        execute_ppu(ppu);
        execute_ppu(ppu);
        execute_ppu(ppu);
        execute(cpu);
    }

    // 3. 把画面画出来 (Render)
    render_graphics(g_ctx, ppu->screen);
    
    // 4. 休息一下，保持 60 FPS (Timing)
    adjusted_wait(timer);
}
```

**嗨翻总结**：
*   **输入 (Input) -> 更新 (Update) -> 渲染 (Render)**。这就是游戏循环的黄金三角。
*   这个循环每秒钟运行 60 次，快到你的眼睛以为它是连续的动画。

---

## 结语

恭喜你！你已经通过阅读 NES 模拟器的源码，掌握了 C 语言最核心的几个概念：

1.  **结构体**：组织数据的容器。
2.  **指针**：操作数据的遥控器。
3.  **位运算**：精准控制每一个比特。
4.  **内存管理**：借与还的艺术。
5.  **主循环**：程序的生命跳动。

C 语言不再是枯燥的代码，它是构建虚拟世界的积木。现在，去修改一下代码，看看能不能让马里奥跳得更高，或者让游戏变成黑白电视风格？

**Happy Coding!**
