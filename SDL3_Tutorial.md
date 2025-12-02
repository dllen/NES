# SDL3 简明教程 (C 语言版)

欢迎来到 SDL3 (Simple DirectMedia Layer 3) 的世界！SDL 是一个跨平台的开发库，旨在通过 OpenGL、Direct3D 和 Vulkan 等图形 API 提供对音频、键盘、鼠标、操纵杆和图形硬件的低级访问。

本教程将带你快速上手 SDL3，从环境搭建到编写你的第一个图形程序。

---

## 1. 为什么选择 SDL3？

*   **跨平台**: 写一次代码，可以在 Windows, macOS, Linux, iOS, Android 上运行。
*   **底层访问**: 直接控制像素、音频流和输入设备。
*   **高性能**: 专为游戏和多媒体应用设计。
*   **现代化**: SDL3 是最新版本，改进了 API 设计，支持更多现代硬件特性。

---

## 2. 环境搭建

在开始之前，你需要安装 SDL3 库。

*   **macOS (使用 Homebrew)**:
    ```bash
    brew install sdl3
    ```
*   **Linux (Ubuntu/Debian)**:
    通常需要从源码编译，或者查找第三方 PPA，因为 SDL3 较新。
*   **Windows**:
    从 [GitHub Releases](https://github.com/libsdl-org/SDL/releases) 下载开发包。

**编译命令示例 (GCC/Clang)**:
```bash
gcc main.c -o mygame -lSDL3
```

---

## 3. Hello SDL3: 创建窗口与渲染器

SDL3 简化了窗口和渲染器的创建过程。

### 3.1 最小示例代码

```c
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h> // 必须包含，用于处理 main 函数入口
#include <stdio.h>

int main(int argc, char *argv[]) {
    // 1. 初始化 SDL
    // SDL_Init 现在返回 0 表示成功，负数表示失败
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        SDL_Log("SDL 初始化失败: %s", SDL_GetError());
        return 1;
    }

    // 2. 创建窗口和渲染器
    // SDL3 允许一次性创建两者，更加方便
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    
    if (SDL_CreateWindowAndRenderer("Hello SDL3", 800, 600, 0, &window, &renderer) < 0) {
        SDL_Log("创建窗口/渲染器失败: %s", SDL_GetError());
        return 1;
    }

    // 3. 主循环
    int running = 1;
    SDL_Event event;
    
    while (running) {
        // 处理事件 (键盘、鼠标、关闭窗口等)
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = 0;
            }
        }

        // 4. 渲染
        // 设置绘制颜色 (红色: R=255, G=0, B=0, A=255)
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
        
        // 清空屏幕 (使用当前绘制颜色填充)
        SDL_RenderClear(renderer);

        // 显示绘制内容
        SDL_RenderPresent(renderer);
    }

    // 5. 清理资源
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
```

### 3.2 关键点解析
*   `SDL_Init`: 启动 SDL 子系统。`SDL_INIT_VIDEO` 是必须的，如果你需要声音就加上 `SDL_INIT_AUDIO`。
*   `SDL_CreateWindowAndRenderer`: 创建一个窗口和一个关联的 2D 渲染器。
*   `SDL_PollEvent`: 从事件队列中取出一个事件。如果没有事件，它返回 0。
*   `SDL_RenderClear` / `SDL_RenderPresent`: 典型的双缓冲渲染流程。先在后台缓冲区清空/绘制，然后一次性展示到屏幕上，避免画面闪烁。

---

## 4. 绘制基本图形

有了渲染器，我们就可以画画了。

```c
// 在主循环的渲染部分添加：

// 1. 绘制矩形 (绿色)
SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
SDL_FRect rect = {100, 100, 200, 150}; // x, y, width, height (SDL3 使用浮点数 FRect)
SDL_RenderFillRect(renderer, &rect);   // 填充矩形

// 2. 绘制空心矩形 (蓝色)
SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);
SDL_FRect outlineRect = {350, 100, 200, 150};
SDL_RenderRect(renderer, &outlineRect);

// 3. 绘制线条 (黄色)
SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
SDL_RenderLine(renderer, 100, 300, 500, 400); // x1, y1, x2, y2

// 4. 绘制点 (白色)
SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
SDL_RenderPoint(renderer, 400, 300);
```

**注意**: SDL3 中许多坐标和尺寸参数从整数 (`int`) 变成了浮点数 (`float`)，例如 `SDL_Rect` 变成了 `SDL_FRect`，这提供了更高的精度，特别是在高 DPI 屏幕上。

---

## 5. 处理键盘输入

让我们让矩形动起来！

```c
// 定义矩形位置
float rectX = 100.0f;
float rectY = 100.0f;
float speed = 5.0f;

// 在主循环中：
while (SDL_PollEvent(&event)) {
    if (event.type == SDL_EVENT_QUIT) {
        running = 0;
    }
    // 检查按键按下事件
    else if (event.type == SDL_EVENT_KEY_DOWN) {
        switch (event.key.key) { // SDL3 中是 event.key.key
            case SDLK_ESCAPE:
                running = 0;
                break;
            case SDLK_UP:
                rectY -= speed;
                break;
            case SDLK_DOWN:
                rectY += speed;
                break;
            case SDLK_LEFT:
                rectX -= speed;
                break;
            case SDLK_RIGHT:
                rectX += speed;
                break;
        }
    }
}

// 渲染时使用 rectX 和 rectY
SDL_FRect rect = {rectX, rectY, 50, 50};
SDL_RenderFillRect(renderer, &rect);
```

---

## 6. 加载与显示图片 (纹理)

SDL 本身只支持 BMP 格式。要加载 PNG 或 JPG，通常需要 `SDL_image` 库，但在 SDL3 中，我们可以先演示加载 BMP。

```c
// 1. 加载图片到 Surface (CPU 内存)
SDL_Surface *surface = SDL_LoadBMP("hello.bmp");
if (!surface) {
    SDL_Log("加载图片失败: %s", SDL_GetError());
    return 1;
}

// 2. 将 Surface 转换为 Texture (GPU 显存)
SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
SDL_DestroySurface(surface); // 转换后就不需要 Surface 了

// 3. 渲染纹理
// 在主循环中：
SDL_FRect destRect = {200, 200, 100, 100}; // 目标位置和大小
SDL_RenderTexture(renderer, texture, NULL, &destRect); // NULL 表示渲染整个图片

// 4. 清理
SDL_DestroyTexture(texture);
```

---

## 7. 总结

SDL3 是一个强大且现代的工具。本教程涵盖了：
1.  **初始化与清理**: `SDL_Init`, `SDL_Quit`
2.  **窗口与渲染**: `SDL_CreateWindowAndRenderer`
3.  **绘图**: `SDL_RenderFillRect`, `SDL_RenderLine`
4.  **事件处理**: `SDL_PollEvent`, `SDL_EVENT_KEY_DOWN`
5.  **纹理**: `SDL_CreateTextureFromSurface`, `SDL_RenderTexture`

掌握了这些，你就可以开始构建简单的 2D 游戏引擎或模拟器前端了（就像 NES 模拟器那样！）。

**下一步建议**:
*   探索 `SDL3_image` 库以加载 PNG/JPG。
*   学习 `SDL3_mixer` 播放音效和音乐。
*   研究 `SDL3_ttf` 渲染文字。
