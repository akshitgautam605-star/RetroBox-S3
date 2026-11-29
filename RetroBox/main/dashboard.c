#include "dashboard.h"

#define W 480
#define H 320

#define BG       0x0841
#define WHITE    0xFFFF
#define YELLOW   0xFFE0
#define CYAN     0x07FF
#define DARK     0x1082
#define HEADER   0x18E3

static esp_lcd_panel_handle_t display;
static uint16_t *screen;

static int selected_item = 0;
static int current_page = -1;

/* Game Library */
static int game_selection = 0;

static const char *demo_games[4] = {
    "SPACE DEFENDER",
    "SNAKE",
    "BRICK BREAKER",
    "PIXEL RUNNER"
};

static void pixel(int x, int y, uint16_t color)
{
    if (screen && x >= 0 && x < W && y >= 0 && y < H) {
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
    rectangle(x + 4, y + 55, 127, 23, DARK);
    text(x + 12, y + 63, label, WHITE);

    if (selected_item == item) {
        border(x, y, 135, 82, YELLOW);
    }
}

static void draw_dashboard(void)
{
    rectangle(0, 0, W, H, BG);

    rectangle(0, 0, W, 48, HEADER);
    text(16, 12, "RETROBOX", WHITE);
    text(360, 12, "GAME CONSOLE", YELLOW);

    text(18, 62, "YOUR GAME LIBRARY", WHITE);
    text(18, 76, "SELECT A CATEGORY", CYAN);

    draw_card(15, 105, "GAMES", 0x03EF, 0);
    draw_card(172, 105, "SYSTEMS", 0x401F, 1);
    draw_card(329, 105, "SEARCH", 0xFD20, 2);
    draw_card(15, 205, "FAVORITES", 0xF800, 3);
    draw_card(172, 205, "SETTINGS", 0x001F, 4);
    draw_card(329, 205, "SAVES", 0x07E0, 5);

    rectangle(0, 300, W, 20, HEADER);
    text(12, 306, "RETROBOX S3", WHITE);
    text(350, 306, "READY", CYAN);
}

static void draw_page(void)
{
    static const char *titles[DASHBOARD_ITEMS] = {
        "GAMES", "SYSTEMS", "SEARCH",
        "FAVORITES", "SETTINGS", "SAVES"
    };

    rectangle(0, 0, W, H, BG);
    rectangle(0, 0, W, 48, HEADER);

    text(16, 12, "RETROBOX", WHITE);
    text(350, 12, "MENU", YELLOW);

    text(20, 75, titles[current_page], YELLOW);
    rectangle(20, 100, 440, 2, CYAN);

    if (current_page == 0) {

        text(30, 115, "GAME LIBRARY", WHITE);

        for (int i = 0; i < 4; i++) {
            int y = 145 + (i * 35);

            rectangle(25, y, 430, 30, DARK);

            if (game_selection == i) {
                border(25, y, 430, 30, YELLOW);
            }

            text(40, y + 10, demo_games[i], WHITE);
        }

        text(30, 290, "SELECT A GAME", CYAN);

    } else if (current_page == 1) {

        text(30, 135, "SUPPORTED SYSTEMS", WHITE);
        text(30, 165, "EMULATOR SETUP PENDING", CYAN);

    } else if (current_page == 2) {

        text(30, 135, "SEARCH GAMES", WHITE);
        text(30, 165, "GAME SEARCH COMING SOON", CYAN);

    } else if (current_page == 3) {

        text(30, 135, "FAVORITE GAMES", WHITE);
        text(30, 165, "NO FAVORITES YET", CYAN);

    } else if (current_page == 4) {

        text(30, 135, "CONSOLE SETTINGS", WHITE);
        text(30, 165, "SETTINGS MENU COMING SOON", CYAN);

    } else if (current_page == 5) {

        text(30, 135, "SAVE MANAGER", WHITE);
        text(30, 165, "SAVE MANAGER COMING SOON", CYAN);
    }

    rectangle(0, 300, W, 20, HEADER);
    text(12, 306, "B BUTTON TO GO BACK", WHITE);
}

void dashboard_init(esp_lcd_panel_handle_t panel,
                    uint16_t *framebuffer)
{
    display = panel;
    screen = framebuffer;
    selected_item = 0;
    current_page = -1;
    game_selection = 0;
}

void dashboard_set_selection(int selection)
{
    if (selection < 0 || selection >= DASHBOARD_ITEMS) {
        return;
    }

    if (current_page != -1) {
        return;
    }

    selected_item = selection;
    dashboard_show();
}

void dashboard_open_selected(void)
{
    if (selected_item < 0 || selected_item >= DASHBOARD_ITEMS) {
        return;
    }

    current_page = selected_item;
    dashboard_show();
}

void dashboard_go_back(void)
{
    current_page = -1;
    dashboard_show();
}

void dashboard_page_move(int direction)
{
    if (current_page != 0) {
        return;
    }

    game_selection += direction;

    if (game_selection < 0) {
        game_selection = 0;
    }

    if (game_selection > 3) {
        game_selection = 3;
    }

    dashboard_show();
}

void dashboard_show(void)
{
    if (display == NULL || screen == NULL) {
        return;
    }

    if (current_page == -1) {
        draw_dashboard();
    } else {
        draw_page();
    }

    esp_lcd_panel_draw_bitmap(
        display, 0, 0, W, H, screen
    );
}
