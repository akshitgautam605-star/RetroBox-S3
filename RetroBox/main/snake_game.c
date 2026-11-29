#include "snake_game.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_random.h"

#define SCREEN_W 480
#define SCREEN_H 320

#define CELL 16
#define GRID_W 28
#define GRID_H 16

#define START_X 10
#define START_Y 8

#define BLACK  0x0000
#define WHITE  0xFFFF
#define GREEN  0x07E0
#define RED    0xF800
#define YELLOW 0xFFE0
#define BLUE   0x001F
#define DARK   0x0841
#define CYAN   0x07FF

#define MAX_SNAKE (GRID_W * GRID_H)

typedef struct {
    int x;
    int y;
} Point;

static uint16_t *fb;
static esp_lcd_panel_handle_t lcd;

static Point snake[MAX_SNAKE];
static int snake_length;
static int dir_x;
static int dir_y;
static Point food;
static int score;
static bool game_over;

static void put_pixel(int x, int y, uint16_t color)
{
    if (x >= 0 && x < SCREEN_W &&
        y >= 0 && y < SCREEN_H) {
        fb[y * SCREEN_W + x] = color;
    }
}

static void fill_rect(
    int x, int y, int w, int h, uint16_t color)
{
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            put_pixel(px, py, color);
        }
    }
}

static void draw_digit(int x, int y, int digit, uint16_t color)
{
    static const uint8_t digits[10][5] = {
        {7,5,5,5,7},
        {2,6,2,2,7},
        {7,1,7,4,7},
        {7,1,7,1,7},
        {5,5,7,1,1},
        {7,4,7,1,7},
        {7,4,7,5,7},
        {7,1,1,1,1},
        {7,5,7,5,7},
        {7,5,7,1,7}
    };

    if (digit < 0 || digit > 9) return;

    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
            if (digits[digit][row] & (1 << (2 - col))) {
                fill_rect(x + col * 3, y + row * 3,
                          3, 3, color);
            }
        }
    }
}

static void draw_number(int x, int y, int value, uint16_t color)
{
    if (value < 0) value = 0;

    char buffer[12];
    snprintf(buffer, sizeof(buffer), "%d", value);

    for (int i = 0; buffer[i]; i++) {
        draw_digit(x + i * 12, y, buffer[i] - '0', color);
    }
}

static void draw_board(void)
{
    fill_rect(0, 0, SCREEN_W, SCREEN_H, BLACK);

    fill_rect(0, 0, SCREEN_W, 40, DARK);

    fill_rect(12, 48, GRID_W * CELL, GRID_H * CELL, 0x2104);

    // Board border
    fill_rect(12, 48, GRID_W * CELL, 3, CYAN);
    fill_rect(12, 48 + GRID_H * CELL - 3,
              GRID_W * CELL, 3, CYAN);
    fill_rect(12, 48, 3, GRID_H * CELL, CYAN);
    fill_rect(12 + GRID_W * CELL - 3, 48,
              3, GRID_H * CELL, CYAN);

    // Food
    fill_rect(
        12 + food.x * CELL + 3,
        48 + food.y * CELL + 3,
        CELL - 6,
        CELL - 6,
        RED
    );

    // Snake
    for (int i = 0; i < snake_length; i++) {
        uint16_t color = (i == 0) ? YELLOW : GREEN;

        fill_rect(
            12 + snake[i].x * CELL + 1,
            48 + snake[i].y * CELL + 1,
            CELL - 2,
            CELL - 2,
            color
        );
    }

    // Score
    draw_number(100, 12, score, WHITE);

    esp_lcd_panel_draw_bitmap(
        lcd, 0, 0, SCREEN_W, SCREEN_H, fb
    );
}

static bool point_on_snake(int x, int y)
{
    for (int i = 0; i < snake_length; i++) {
        if (snake[i].x == x && snake[i].y == y) {
            return true;
        }
    }

    return false;
}

static void spawn_food(void)
{
    do {
        food.x = esp_random() % GRID_W;
        food.y = esp_random() % GRID_H;
    } while (point_on_snake(food.x, food.y));
}

static void reset_game(void)
{
    snake_length = 4;

    snake[0] = (Point){START_X, START_Y};
    snake[1] = (Point){START_X - 1, START_Y};
    snake[2] = (Point){START_X - 2, START_Y};
    snake[3] = (Point){START_X - 3, START_Y};

    dir_x = 1;
    dir_y = 0;

    score = 0;
    game_over = false;

    spawn_food();
}

static void read_controls(
    adc_oneshot_unit_handle_t adc,
    adc_channel_t x_channel,
    adc_channel_t y_channel,
    int x_center,
    int y_center,
    i2c_master_dev_handle_t pcf,
    bool *a_pressed,
    bool *b_pressed)
{
    int x = x_center;
    int y = y_center;

    *a_pressed = false;
    *b_pressed = false;

    adc_oneshot_read(adc, x_channel, &x);
    adc_oneshot_read(adc, y_channel, &y);

    int dx = x - x_center;
    int dy = y - y_center;

    if (dx > 600 && dir_x != -1) {
        dir_x = 1;
        dir_y = 0;
    } else if (dx < -600 && dir_x != 1) {
        dir_x = -1;
        dir_y = 0;
    } else if (dy > 600 && dir_y != -1) {
        dir_x = 0;
        dir_y = 1;
    } else if (dy < -600 && dir_y != 1) {
        dir_x = 0;
        dir_y = -1;
    }

    if (pcf != NULL) {
        uint8_t buttons = 0xFF;

        if (i2c_master_receive(pcf, &buttons, 1, 20) == ESP_OK) {
            *a_pressed = (buttons & 0x01) == 0;
            *b_pressed = (buttons & 0x02) == 0;
        }
    }
}

static void move_snake(void)
{
    Point next = {
        snake[0].x + dir_x,
        snake[0].y + dir_y
    };

    // Wall collision
    if (next.x < 0 || next.x >= GRID_W ||
        next.y < 0 || next.y >= GRID_H) {
        game_over = true;
        return;
    }

    // Self collision
    for (int i = 0; i < snake_length; i++) {
        if (snake[i].x == next.x &&
            snake[i].y == next.y) {
            game_over = true;
            return;
        }
    }

    bool ate = (next.x == food.x && next.y == food.y);

    if (ate && snake_length < MAX_SNAKE) {
        snake_length++;
        score += 10;
        spawn_food();
    }

    for (int i = snake_length - 1; i > 0; i--) {
        snake[i] = snake[i - 1];
    }

    snake[0] = next;
}

static void draw_game_over(void)
{
    fill_rect(80, 110, 320, 100, BLACK);
    fill_rect(80, 110, 320, 3, RED);
    fill_rect(80, 207, 320, 3, RED);

    // Score display
    draw_number(200, 140, score, YELLOW);

    esp_lcd_panel_draw_bitmap(
        lcd, 0, 0, SCREEN_W, SCREEN_H, fb
    );
}

void snake_game_run(
    esp_lcd_panel_handle_t panel,
    uint16_t *framebuffer,
    adc_oneshot_unit_handle_t adc,
    adc_channel_t x_channel,
    adc_channel_t y_channel,
    int x_center,
    int y_center,
    i2c_master_dev_handle_t pcf)
{
    lcd = panel;
    fb = framebuffer;

    reset_game();
    draw_board();

    while (1) {
        bool a = false;
        bool b = false;

        read_controls(
            adc, x_channel, y_channel,
            x_center, y_center, pcf,
            &a, &b
        );

        if (b) {
            break;
        }

        if (game_over) {
            draw_game_over();

            if (a) {
                reset_game();
                draw_board();
            }

            vTaskDelay(pdMS_TO_TICKS(150));
            continue;
        }

        move_snake();
        draw_board();

        vTaskDelay(pdMS_TO_TICKS(140));
    }
}
