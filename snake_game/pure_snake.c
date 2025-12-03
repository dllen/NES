#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>

#define WINDOW_WIDTH 60
#define WINDOW_HEIGHT 20

#define APPLE 'O'
#define SNAKE '@'
#define EMPTY ' '
#define WALL '#'

#define UP 0
#define RIGHT 1
#define DOWN 2
#define LEFT 3

// 游戏速度（微秒）- 数值越小速度越快
// 推荐值: 150000(慢) 100000(中) 75000(快) 50000(很快)
#define GAME_SPEED 100000  // 100ms = 中速

// 全局二维数组：存储游戏窗口的每个位置的字符
// 注意：数组的维度顺序是 [高度][宽度]，这样可以按行访问
char elements[WINDOW_HEIGHT][WINDOW_WIDTH];

typedef struct {
    int x;
    int y;
} Point;

typedef struct {
    Point body[1000];
    int length;
    int direction;
} Snake;

typedef struct {
    Point position;
} Apple;

// 终端设置相关函数
struct termios orig_termios;

void disable_raw_mode() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

void enable_raw_mode() {
    tcgetattr(STDIN_FILENO, &orig_termios);
    atexit(disable_raw_mode);
    
    struct termios raw = orig_termios;
    raw.c_lflag &= ~(ECHO | ICANON);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

// 设置非阻塞输入
int kbhit() {
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
    
    char c;
    int result = read(STDIN_FILENO, &c, 1);
    
    fcntl(STDIN_FILENO, F_SETFL, flags);
    
    if (result == 1) {
        ungetc(c, stdin);
        return 1;
    }
    return 0;
}

void clear_screen() {
    printf("\033[2J\033[H");
    fflush(stdout);
}

void init_snake(Snake *snake) {
    snake->length = 3;
    snake->body[0].x = WINDOW_WIDTH / 2;
    snake->body[0].y = WINDOW_HEIGHT / 2;
    snake->body[1].x = WINDOW_WIDTH / 2 - 1;
    snake->body[1].y = WINDOW_HEIGHT / 2;
    snake->body[2].x = WINDOW_WIDTH / 2 - 2;
    snake->body[2].y = WINDOW_HEIGHT / 2;
    snake->direction = RIGHT;
}

void init_apple(Apple *apple, Snake *snake) {
    bool valid = false;
    while (!valid) {
        apple->position.x = 1 + rand() % (WINDOW_WIDTH - 2);
        apple->position.y = 1 + rand() % (WINDOW_HEIGHT - 2);
        
        valid = true;
        // 确保苹果不会生成在蛇身上
        for (int i = 0; i < snake->length; i++) {
            if (snake->body[i].x == apple->position.x && 
                snake->body[i].y == apple->position.y) {
                valid = false;
                break;
            }
        }
    }
}

void move_snake(Snake *snake) {
    // 移动身体
    for (int i = snake->length - 1; i > 0; i--) {
        snake->body[i] = snake->body[i - 1];
    }
    
    // 移动头部
    switch (snake->direction) {
        case UP:    snake->body[0].y--; break;
        case DOWN:  snake->body[0].y++; break;
        case LEFT:  snake->body[0].x--; break;
        case RIGHT: snake->body[0].x++; break;
    }
}

bool check_apple_collision(Snake *snake, Apple *apple) {
    if (snake->body[0].x == apple->position.x && 
        snake->body[0].y == apple->position.y) {
        snake->length++;
        return true;
    }
    return false;
}

bool check_wall_collision(Snake *snake) {
    int x = snake->body[0].x;
    int y = snake->body[0].y;
    
    if (x <= 0 || x >= WINDOW_WIDTH - 1 || y <= 0 || y >= WINDOW_HEIGHT - 1) {
        return true;
    }
    return false;
}

bool check_self_collision(Snake *snake) {
    for (int i = 1; i < snake->length; i++) {
        if (snake->body[0].x == snake->body[i].x && 
            snake->body[0].y == snake->body[i].y) {
            return true;
        }
    }
    return false;
}

void init_game_window() {
    // 初始化游戏窗口，设置边界为墙，内部为空
    for (int y = 0; y < WINDOW_HEIGHT; y++) {
        for (int x = 0; x < WINDOW_WIDTH; x++) {
            if (x == 0 || x == WINDOW_WIDTH - 1 || y == 0 || y == WINDOW_HEIGHT - 1) {
                elements[y][x] = WALL;
            } else {
                elements[y][x] = EMPTY;
            }
        }
    }
}

void update_game_window(Snake *snake, Apple *apple) {
    // 清空游戏区域（保留墙）
    for (int y = 1; y < WINDOW_HEIGHT - 1; y++) {
        for (int x = 1; x < WINDOW_WIDTH - 1; x++) {
            elements[y][x] = EMPTY;
        }
    }
    
    // 绘制蛇
    for (int i = 0; i < snake->length; i++) {
        int x = snake->body[i].x;
        int y = snake->body[i].y;
        if (x >= 0 && x < WINDOW_WIDTH && y >= 0 && y < WINDOW_HEIGHT) {
            elements[y][x] = SNAKE;
        }
    }
    
    // 绘制苹果
    elements[apple->position.y][apple->position.x] = APPLE;
}

void render() {
    clear_screen();
    
    // 打印游戏窗口
    for (int y = 0; y < WINDOW_HEIGHT; y++) {
        for (int x = 0; x < WINDOW_WIDTH; x++) {
            printf("%c", elements[y][x]);
        }
        printf("\n");
    }
}

void handle_input(Snake *snake) {
    if (kbhit()) {
        char c = getchar();
        
        // 检测方向键（转义序列）
        if (c == '\033') { // ESC
            char seq[2];
            if (read(STDIN_FILENO, &seq[0], 1) == 1) {
                if (seq[0] == '[') {
                    if (read(STDIN_FILENO, &seq[1], 1) == 1) {
                        switch (seq[1]) {
                            case 'A': // 上箭头
                                if (snake->direction != DOWN) snake->direction = UP;
                                break;
                            case 'B': // 下箭头
                                if (snake->direction != UP) snake->direction = DOWN;
                                break;
                            case 'C': // 右箭头
                                if (snake->direction != LEFT) snake->direction = RIGHT;
                                break;
                            case 'D': // 左箭头
                                if (snake->direction != RIGHT) snake->direction = LEFT;
                                break;
                        }
                    }
                }
            }
        } else {
            // 处理普通按键
            switch (c) {
                case 'w':
                case 'W':
                    if (snake->direction != DOWN) snake->direction = UP;
                    break;
                case 's':
                case 'S':
                    if (snake->direction != UP) snake->direction = DOWN;
                    break;
                case 'a':
                case 'A':
                    if (snake->direction != RIGHT) snake->direction = LEFT;
                    break;
                case 'd':
                case 'D':
                    if (snake->direction != LEFT) snake->direction = RIGHT;
                    break;
                case 'q':
                case 'Q':
                    exit(0);
                    break;
            }
        }
    }
}

int main(int argc, char *argv[]) {
    // 初始化随机数种子
    srand(time(NULL));
    
    // 设置终端模式
    enable_raw_mode();
    
    // 初始化游戏
    init_game_window();
    Snake snake;
    Apple apple;
    init_snake(&snake);
    init_apple(&apple, &snake);
    
    printf("贪吃蛇游戏\n");
    printf("使用 WASD 或方向键控制方向，Q 退出\n");
    printf("按任意键开始...\n");
    getchar();
    
    int running = 1;
    int score = 0;
    
    while (running) {
        // 处理输入
        handle_input(&snake);
        
        // 移动蛇
        move_snake(&snake);
        
        // 检查碰撞
        if (check_wall_collision(&snake) || check_self_collision(&snake)) {
            clear_screen();
            printf("游戏结束！\n");
            printf("得分: %d\n", score);
            printf("蛇的长度: %d\n", snake.length);
            break;
        }
        
        // 检查是否吃到苹果
        if (check_apple_collision(&snake, &apple)) {
            score += 10;
            init_apple(&apple, &snake);
        }
        
        // 更新游戏窗口
        update_game_window(&snake, &apple);
        
        // 渲染
        render();
        printf("得分: %d | 长度: %d | 方向: %s\n", 
               score, snake.length,
               snake.direction == UP ? "上" :
               snake.direction == DOWN ? "下" :
               snake.direction == LEFT ? "左" : "右");
        printf("控制: W/↑(上) S/↓(下) A/←(左) D/→(右) Q(退出)\n");
        
        // 延迟控制游戏速度
        usleep(GAME_SPEED);
    }
    
    return 0;
}