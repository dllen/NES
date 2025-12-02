#include <SDL2/SDL.h>
#include <SDL2/SDL_main.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

// 定义窗口的宽度和高度
#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

// 定义网格大小，每个格子的大小为 20x20 像素
#define GRID_SIZE 20

// 计算网格的宽度和高度（以格子为单位）
#define GRID_WIDTH (WINDOW_WIDTH / GRID_SIZE)
#define GRID_HEIGHT (WINDOW_HEIGHT / GRID_SIZE)

// 定义一个结构体 Point，表示一个点的坐标 (x, y)
typedef struct {
    int x;
    int y;
} Point;

// 定义一个结构体 Snake，表示蛇的状态
typedef struct {
    // 蛇的身体，用 Point 数组表示，最大长度为网格总数
    Point body[GRID_WIDTH * GRID_HEIGHT];
    // 蛇的当前长度
    int length;
    // 蛇的移动方向：dx 表示水平方向，dy 表示垂直方向
    // dx=1 向右, dx=-1 向左, dy=1 向下, dy=-1 向上
    int dx;
    int dy;
} Snake;

// 全局变量：食物的位置
Point food;
// 全局变量：蛇
Snake snake;
// 全局变量：游戏结束标志，0 表示游戏进行中，1 表示游戏结束
int game_over = 0;
// 全局变量：当前得分
int score = 0;

// 函数：生成食物
// 随机生成食物的位置，并确保食物不会出现在蛇的身体上
void spawn_food() {
    int valid = 0;
    while (!valid) {
        // 随机生成 x 和 y 坐标
        food.x = rand() % GRID_WIDTH;
        food.y = rand() % GRID_HEIGHT;
        valid = 1;
        // 检查生成的坐标是否与蛇身重叠
        for (int i = 0; i < snake.length; i++) {
            if (snake.body[i].x == food.x && snake.body[i].y == food.y) {
                valid = 0; // 如果重叠，标记为无效，重新生成
                break;
            }
        }
    }
}

// 函数：初始化游戏
// 重置蛇的状态、分数，并生成第一个食物
void init_game() {
    snake.length = 3; // 初始长度为 3
    // 初始位置在屏幕中心
    snake.body[0].x = GRID_WIDTH / 2;
    snake.body[0].y = GRID_HEIGHT / 2;
    // 初始移动方向向右
    snake.dx = 1;
    snake.dy = 0;
    spawn_food(); // 生成食物
    game_over = 0; // 重置游戏结束标志
    score = 0; // 重置分数
}

// 函数：更新游戏逻辑
// 处理蛇的移动、碰撞检测和吃食物
void update_game() {
    if (game_over) return; // 如果游戏结束，不再更新

    // 计算蛇头的新位置
    Point next_head = {snake.body[0].x + snake.dx, snake.body[0].y + snake.dy};

    // 墙壁碰撞检测
    // 如果蛇头超出网格范围，游戏结束
    if (next_head.x < 0 || next_head.x >= GRID_WIDTH || next_head.y < 0 || next_head.y >= GRID_HEIGHT) {
        game_over = 1;
        return;
    }

    // 自身碰撞检测
    // 如果蛇头撞到自己的身体，游戏结束
    for (int i = 0; i < snake.length; i++) {
        if (snake.body[i].x == next_head.x && snake.body[i].y == next_head.y) {
            game_over = 1;
            return;
        }
    }

    // 移动蛇
    // 从尾部开始，每个身体部分移动到前一个部分的位置
    for (int i = snake.length; i > 0; i--) {
        snake.body[i] = snake.body[i - 1];
    }
    // 更新蛇头位置
    snake.body[0] = next_head;

    // 吃食物检测
    // 如果蛇头位置与食物位置相同
    if (next_head.x == food.x && next_head.y == food.y) {
        snake.length++; // 长度增加
        score += 10; // 分数增加
        spawn_food(); // 生成新的食物
    }
}

// 函数：绘制单个数字（使用 7 段数码管风格）
// 参数：renderer - 渲染器, digit - 数字 (0-9), x, y - 左上角位置, size - 大小
void draw_digit(SDL_Renderer *renderer, int digit, int x, int y, int size) {
    // 定义 7 段数码管的段（上、右上、右下、下、左下、左上、中）
    // 每个数字对应哪些段需要点亮
    int segments[10][7] = {
        {1, 1, 1, 1, 1, 1, 0}, // 0
        {0, 1, 1, 0, 0, 0, 0}, // 1
        {1, 1, 0, 1, 1, 0, 1}, // 2
        {1, 1, 1, 1, 0, 0, 1}, // 3
        {0, 1, 1, 0, 0, 1, 1}, // 4
        {1, 0, 1, 1, 0, 1, 1}, // 5
        {1, 0, 1, 1, 1, 1, 1}, // 6
        {1, 1, 1, 0, 0, 0, 0}, // 7
        {1, 1, 1, 1, 1, 1, 1}, // 8
        {1, 1, 1, 1, 0, 1, 1}  // 9
    };
    
    if (digit < 0 || digit > 9) return;
    
    int thickness = size / 8;
    int seg_length = size - thickness * 2;
    
    // 绘制各个段
    // 上段
    if (segments[digit][0]) {
        SDL_Rect rect = {x + thickness, y, seg_length, thickness};
        SDL_RenderFillRect(renderer, &rect);
    }
    // 右上段
    if (segments[digit][1]) {
        SDL_Rect rect = {x + size - thickness, y + thickness, thickness, seg_length / 2};
        SDL_RenderFillRect(renderer, &rect);
    }
    // 右下段
    if (segments[digit][2]) {
        SDL_Rect rect = {x + size - thickness, y + size / 2 + thickness / 2, thickness, seg_length / 2};
        SDL_RenderFillRect(renderer, &rect);
    }
    // 下段
    if (segments[digit][3]) {
        SDL_Rect rect = {x + thickness, y + size - thickness, seg_length, thickness};
        SDL_RenderFillRect(renderer, &rect);
    }
    // 左下段
    if (segments[digit][4]) {
        SDL_Rect rect = {x, y + size / 2 + thickness / 2, thickness, seg_length / 2};
        SDL_RenderFillRect(renderer, &rect);
    }
    // 左上段
    if (segments[digit][5]) {
        SDL_Rect rect = {x, y + thickness, thickness, seg_length / 2};
        SDL_RenderFillRect(renderer, &rect);
    }
    // 中段
    if (segments[digit][6]) {
        SDL_Rect rect = {x + thickness, y + size / 2 - thickness / 2, seg_length, thickness};
        SDL_RenderFillRect(renderer, &rect);
    }
}

// 函数：绘制数字（支持多位数）
// 参数：renderer - 渲染器, number - 要绘制的数字, x, y - 左上角位置, digit_size - 每个数字的大小
void draw_number(SDL_Renderer *renderer, int number, int x, int y, int digit_size) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%d", number);
    
    int spacing = digit_size / 4;
    int offset = 0;
    
    for (int i = 0; buffer[i] != '\0'; i++) {
        if (buffer[i] >= '0' && buffer[i] <= '9') {
            draw_digit(renderer, buffer[i] - '0', x + offset, y, digit_size);
            offset += digit_size + spacing;
        }
    }
}

// 函数：渲染游戏画面
// 使用 SDL 渲染器绘制背景、食物、蛇和 UI
void render_game(SDL_Renderer *renderer) {
    // 清空屏幕（黑色背景）
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    // 绘制食物（红色）
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    // 定义食物的矩形区域
    SDL_Rect food_rect = {food.x * GRID_SIZE, food.y * GRID_SIZE, GRID_SIZE, GRID_SIZE};
    SDL_RenderFillRect(renderer, &food_rect);

    // 绘制蛇（绿色）
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
    for (int i = 0; i < snake.length; i++) {
        // 定义蛇身体每一节的矩形区域
        SDL_Rect segment = {snake.body[i].x * GRID_SIZE, snake.body[i].y * GRID_SIZE, GRID_SIZE, GRID_SIZE};
        SDL_RenderFillRect(renderer, &segment);
    }

    // 绘制游戏结束遮罩和得分信息
    if (game_over) {
        // 设置半透明黑色背景
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 180); 
        // 启用混合模式以支持透明度
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_Rect overlay = {0, 0, WINDOW_WIDTH, WINDOW_HEIGHT};
        SDL_RenderFillRect(renderer, &overlay);
        
        // 绘制得分信息
        // 计算数字宽度以居中显示
        int digit_size = 60;
        int spacing = digit_size / 4;
        char score_text[32];
        snprintf(score_text, sizeof(score_text), "%d", score);
        int num_digits = strlen(score_text);
        int total_width = num_digits * digit_size + (num_digits - 1) * spacing;
        
        // 在屏幕中央绘制得分
        int score_x = (WINDOW_WIDTH - total_width) / 2;
        int score_y = WINDOW_HEIGHT / 2 - digit_size / 2;
        
        // 设置数字颜色为红色
        SDL_SetRenderDrawColor(renderer, 255, 50, 50, 255);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        draw_number(renderer, score, score_x, score_y, digit_size);
        
        // 绘制 "GAME OVER" 文字提示（使用简单的矩形）
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        int text_y = score_y - 80;
        int bar_width = 200;
        int bar_height = 8;
        int bar_x = (WINDOW_WIDTH - bar_width) / 2;
        SDL_Rect top_bar = {bar_x, text_y, bar_width, bar_height};
        SDL_Rect bottom_bar = {bar_x, text_y + 40, bar_width, bar_height};
        SDL_RenderFillRect(renderer, &top_bar);
        SDL_RenderFillRect(renderer, &bottom_bar);
    }

    // 将绘制的内容显示到屏幕上
    SDL_RenderPresent(renderer);
}

// 主函数：程序入口
int main(int argc, char *argv[]) {
    // 初始化随机数种子
    srand(time(NULL));

    // 初始化 SDL 视频子系统
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        SDL_Log("SDL 初始化失败: %s", SDL_GetError());
        return 1;
    }

    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;

    // 创建窗口和渲染器
    if (SDL_CreateWindowAndRenderer(WINDOW_WIDTH, WINDOW_HEIGHT, 0, &window, &renderer) < 0) {
        SDL_Log("创建窗口/渲染器失败: %s", SDL_GetError());
        return 1;
    }
    
    // 设置窗口标题
    SDL_SetWindowTitle(window, "贪吃蛇游戏 (Snake Game)");

    // 初始化游戏数据
    init_game();

    int running = 1;
    SDL_Event event;
    Uint32 last_time = SDL_GetTicks();
    const Uint32 frame_delay = 100; // 每帧延迟 100ms，控制蛇的移动速度

    // 游戏主循环
    while (running) {
        // 处理事件队列
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = 0; // 点击关闭按钮，退出循环
            } else if (event.type == SDL_KEYDOWN) {
                // 处理键盘按键
                switch (event.key.keysym.sym) {
                    case SDLK_ESCAPE:
                        running = 0; // 按 ESC 退出
                        break;
                    case SDLK_UP:
                        // 如果当前不是向下移动，则允许向上转向
                        if (snake.dy == 0) { snake.dx = 0; snake.dy = -1; }
                        break;
                    case SDLK_DOWN:
                        // 如果当前不是向上移动，则允许向下转向
                        if (snake.dy == 0) { snake.dx = 0; snake.dy = 1; }
                        break;
                    case SDLK_LEFT:
                        // 如果当前不是向右移动，则允许向左转向
                        if (snake.dx == 0) { snake.dx = -1; snake.dy = 0; }
                        break;
                    case SDLK_RIGHT:
                        // 如果当前不是向左移动，则允许向右转向
                        if (snake.dx == 0) { snake.dx = 1; snake.dy = 0; }
                        break;
                    case SDLK_r:
                        // 如果游戏结束，按 R 键重新开始
                        if (game_over) init_game();
                        break;
                }
            }
        }

        // 控制游戏更新频率
        Uint32 current_time = SDL_GetTicks();
        if (current_time - last_time >= frame_delay) {
            update_game(); // 更新游戏逻辑
            last_time = current_time;
            
            // 更新窗口标题显示分数
            char title[64];
            if (game_over) {
                snprintf(title, sizeof(title), "游戏结束 - 得分: %d (按 R 重试)", score);
            } else {
                snprintf(title, sizeof(title), "贪吃蛇 - 得分: %d", score);
            }
            SDL_SetWindowTitle(window, title);
        }

        // 渲染画面
        render_game(renderer);
    }

    // 清理资源
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
