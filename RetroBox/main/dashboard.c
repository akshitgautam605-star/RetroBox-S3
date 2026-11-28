
#include "dashboard.h"

#define W 480
#define H 320

static esp_lcd_panel_handle_t display;
static uint16_t *screen;
static int selected_item = 0;

static void pixel(int x, int y, uint16_t color)
{
    if (x >= 0 && x < W && y >= 0 && y < H) {
        screen[y * W + x] = color;
    }
}

static void rectangle(int x, int y, int w, int h,
                      uint16_t color)
{
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            pixel(px, py, color);
        }
    }
}

static void border(int x, int y, int w, int h,
                   uint16_t color)
{
    rectangle(x, y, w, 3, color);
    rectangle(x, y + h - 3, w, 3, color);
    rectangle(x, y, 3, h, color);
    rectangle(x + w - 3, y, 3, h, color);
}

static void glyph(int x, int y, char c, uint16_t color)
{
    static const unsigned char font[37][5] = {
        {0,0,0,0,0},
        {0x7E,0x11,0x11,0x11,0x7E},
        {0x7F,0x49,0x49,0x49,0x36},
        {0x3E,0x41,0x41,0x41,0x22},
        {0x7F,0x41,0x41,0x22,0x1C},
        {0x7F,0x49,0x49,0x49,0x41},
        {0x7F,0x09,0x09,0x09,0x01},
        {0x3E,0x41,0x49,0x49,0x7A},
        {0x7F,0x08,0x08,0x08,0x7F},
        {0x00,0x41,0x7F,0x41,0x00},
        {0x20,0x40,0x41,0x3F,0x01},
        {0x7F,0x08,0x14,0x22,0x41},
        {0x7F,0x40,0x40,0x40,0x40},
        {0x7F,0x02,0x0C,0x02,0x7F},
        {0x7F,0x04,0x08,0x10,0x7F},
        {0x3E,0x41,0x41,0x41,0x3E},
        {0x7F,0x09,0x09,0x09,0x06},
        {0x3E,0x41,0x51,0x21,0x5E},
        {0x7F,0x09,0x19,0x29,0x46},
        {0x46,0x49,0x49,0x49,0x31},
        {0x01,0x01,0x7F,0x01,0x01},
        {0x3F,0x40,0x40,0x40,0x3F},
        {0x1F,0x20,0x40,0x20,0x1F},
        {0x3F,0x40,0x38,0x40,0x3F},
        {0x63,0x14,0x08,0x14,0x63},
        {0x07,0x08,0x70,0x08,0x07},
        {0x61,0x51,0x49,0x45,0x43},
        {0x3E,0x51,0x49,0x45,0x3E},
        {0x00,0x42,0x7F,0x40,0x00},
        {0x42,0x61,0x51,0x49,0x46},
        {0x21,0x41,0x45,0x4B,0x31},
        {0x18,0x14,0x12,0x7F,0x10},
        {0x27,0x45,0x45,0x45,0x39},
        {0x3C,0x4A,0x49,0x49,0x30},
        {0x01,0x71,0x09,0x05,0x03},
        {0x36,0x49,0x49,0x49,0x36},
        {0x06,0x49,0x49,0x29,0x1E}
    };

    int index = 0;

    if (c >= 'A' && c <= 'Z') {
        index = c - 'A' + 1;
    } else if (c >= '0' && c <= '9') {
        index = c - '0' + 27;
    }

    for (int col = 0; col < 5; col++) {
        for (int row = 0; row < 7; row++) {
            if (font[index][col] & (1U << row)) {
                pixel(x + col, y + row, color);
            }
        }
    }
}

static void text(int x, int y, const char *value,
                 uint16_t color)
{
    while (*value) {
        glyph(x, y, *value, color);
        x += 7;
        value++;
    }
}

static void draw_card(int x, int y, const char *label,
                      uint16_t color, int item)
{
    rectangle(x, y, 135, 82, 0x2104);
    rectangle(x + 4, y + 4, 127, 74, color);
    rectangle(x + 4, y + 55, 127, 23, 0x1082);
    text(x + 12, y + 63, label, 0xFFFF);

    if (selected_item == item) {
        border(x, y, 135, 82, 0xFFE0);
    }
}

void dashboard_init(esp_lcd_panel_handle_t panel,
                    uint16_t *framebuffer)
{
    display = panel;
    screen = framebuffer;
    selected_item = 0;
}

void dashboard_set_selection(int selection)
{
    if (selection < 0 || selection >= DASHBOARD_ITEMS) {
        return;
    }

    selected_item = selection;
    dashboard_show();
}

void dashboard_show(void)
{
    if (display == NULL || screen == NULL) {
        return;
    }

    rectangle(0, 0, W, H, 0x0841);

    rectangle(0, 0, W, 48, 0x18E3);
    text(16, 12, "RETROBOX", 0xFFFF);
    text(360, 12, "GAME CONSOLE", 0xFFE0);

    text(18, 62, "YOUR GAME LIBRARY", 0xFFFF);
    text(18, 76, "SELECT A CATEGORY", 0x07FF);

    draw_card(15, 105, "GAMES", 0x03EF, 0);
    draw_card(172, 105, "SYSTEMS", 0x401F, 1);
    draw_card(329, 105, "SEARCH", 0xFD20, 2);

    draw_card(15, 205, "FAVORITES", 0xF800, 3);
    draw_card(172, 205, "SETTINGS", 0x001F, 4);
    draw_card(329, 205, "SAVES", 0x07E0, 5);

    rectangle(0, 300, W, 20, 0x18E3);
    text(12, 306, "RETROBOX S3", 0xFFFF);
    text(350, 306, "READY", 0x07E0);

    esp_lcd_panel_draw_bitmap(
        display, 0, 0, W, H, screen
    );
}
