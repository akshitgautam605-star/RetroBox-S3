#include "dashboard.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define W 480
#define H 320

#define BG       0x0841
#define WHITE    0xFFFF
#define YELLOW   0xFFE0
#define CYAN     0x07FF
#define DARK     0x1082
#define HEADER   0x18E3
#define GREEN    0x07E0
#define RED      0xF800
#define BLUE     0x001F
#define ORANGE   0xFD20

static esp_lcd_panel_handle_t display;
static uint16_t *screen;

static int selected_item = 0;
static int current_page = -1;
static int page_selection = 0;
static bool system_info_view = false;

static uint32_t info_heap = 0;
static uint32_t info_psram = 0;
static uint32_t info_uptime = 0;

static bool sound_enabled = false;
static bool brightness_high = true;
static bool joystick_mode = true;

static char search_text[20] = "";
static int search_letter = 0;

static const char *demo_games[4] = {
    "SPACE DEFENDER",
    "SNAKE PLAYABLE",
    "BRICK BREAKER",
    "PIXEL RUNNER"
};

static const char *systems[6] = {
    "NES FAMICOM",
    "GAME BOY",
    "GAME BOY COLOR",
    "SNES",
    "SEGA MASTER",
    "MORE SYSTEMS"
};

static const char *alphabet =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

/* -------------------------------------------------- */
/* DRAWING                                             */
/* -------------------------------------------------- */

static void pixel(int x, int y, uint16_t color)
{
    if (screen && x >= 0 && x < W && y >= 0 && y < H) {
        screen[y * W + x] = color;
    }
}

static void rectangle(int x, int y, int w, int h, uint16_t color)
{
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            pixel(px, py, color);
        }
    }
}

static void border(int x, int y, int w, int h, uint16_t color)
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

static void text(int x, int y, const char *value, uint16_t color)
{
    while (*value) {
        glyph(x, y, *value, color);
        x += 7;
        value++;
    }
}

static void number_text(int x, int y, uint32_t value, uint16_t color)
{
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%lu",
             (unsigned long)value);
    text(x, y, buffer, color);
}

static void draw_card(int x, int y, const char *label,
                     uint16_t color, int item)
{
    rectangle(x, y, 135, 82, DARK);
    rectangle(x + 4, y + 4, 127, 74, color);
    rectangle(x + 4, y + 55, 127, 23, DARK);
    text(x + 12, y + 63, label, WHITE);

    if (selected_item == item) {
        border(x, y, 135, 82, YELLOW);
    }
}

/* -------------------------------------------------- */
/* HOME DASHBOARD                                      */
/* -------------------------------------------------- */

static void draw_dashboard(void)
{
    rectangle(0, 0, W, H, BG);

    rectangle(0, 0, W, 48, HEADER);
    text(16, 12, "RETROBOX OS", WHITE);
    text(360, 12, "VERSION 2", YELLOW);

    text(18, 62, "GAME CONSOLE", WHITE);
    text(18, 76, "SELECT A CATEGORY", CYAN);

    draw_card(15, 105, "GAMES", 0x03EF, 0);
    draw_card(172, 105, "SYSTEMS", 0x401F, 1);
    draw_card(329, 105, "SEARCH", ORANGE, 2);
    draw_card(15, 205, "FAVORITES", RED, 3);
    draw_card(172, 205, "SETTINGS", BLUE, 4);
    draw_card(329, 205, "SAVES", GREEN, 5);

    rectangle(0, 300, W, 20, HEADER);
    text(12, 306, "RETROBOX S3", WHITE);
    text(350, 306, "READY", CYAN);
}

/* -------------------------------------------------- */
/* PAGE HEADER                                         */
/* -------------------------------------------------- */

static void page_header(const char *title)
{
    rectangle(0, 0, W, H, BG);
    rectangle(0, 0, W, 48, HEADER);

    text(16, 12, "RETROBOX OS", WHITE);
    text(350, 12, title, YELLOW);

    rectangle(20, 100, 440, 2, CYAN);

    rectangle(0, 300, W, 20, HEADER);
    text(12, 306, "A SELECT  B BACK", WHITE);
}

/* -------------------------------------------------- */
/* GAMES PAGE                                          */
/* -------------------------------------------------- */

static void draw_games(void)
{
    page_header("GAMES");

    text(30, 70, "GAME LIBRARY", WHITE);

    for (int i = 0; i < 4; i++) {
        int y = 120 + i * 38;

        rectangle(25, y, 430, 32, DARK);

        if (page_selection == i) {
            border(25, y, 430, 32, YELLOW);
        }

        text(40, y + 11, demo_games[i],
             i == 1 ? GREEN : WHITE);
    }

    text(30, 285, "SNAKE IS PLAYABLE", CYAN);
}

/* -------------------------------------------------- */
/* SYSTEMS PAGE                                        */
/* -------------------------------------------------- */

static void draw_systems(void)
{
    page_header("SYSTEMS");

    text(30, 70, "COMPATIBLE SYSTEMS", WHITE);

    for (int i = 0; i < 6; i++) {
        int y = 115 + i * 28;

        rectangle(25, y, 430, 24, DARK);

        if (page_selection == i) {
            border(25, y, 430, 24, YELLOW);
        }

        text(40, y + 8, systems[i], WHITE);
    }

    text(30, 285, "EMULATORS WILL BE ADDED", CYAN);
}

/* -------------------------------------------------- */
/* SEARCH PAGE                                         */
/* -------------------------------------------------- */

static void draw_search(void)
{
    page_header("SEARCH");

    text(30, 65, "SEARCH GAME NAME", WHITE);

    rectangle(25, 85, 430, 32, DARK);
    border(25, 85, 430, 32, CYAN);

    text(40, 98, search_text, YELLOW);

    int count = (int)strlen(alphabet);

    for (int i = 0; i < count; i++) {
        int col = i % 12;
        int row = i / 12;

        int x = 24 + col * 36;
        int y = 140 + row * 38;

        rectangle(x, y, 30, 28, DARK);

        if (page_selection == i) {
            border(x, y, 30, 28, YELLOW);
        }

        char letter[2] = { alphabet[i], '\0' };
        text(x + 10, y + 10, letter, WHITE);
    }

    text(30, 278, "A ADD LETTER B DELETE", CYAN);
}

/* -------------------------------------------------- */
/* FAVORITES                                           */
/* -------------------------------------------------- */

static void draw_favorites(void)
{
    page_header("FAVORITES");

    text(30, 70, "YOUR FAVORITE GAMES", WHITE);

    rectangle(25, 120, 430, 60, DARK);
    text(40, 140, "NO FAVORITES YET", YELLOW);

    text(30, 200, "MARK GAMES AS FAVORITES", CYAN);
    text(30, 220, "WHEN GAME LIBRARY IS READY", CYAN);
}

/* -------------------------------------------------- */
/* SETTINGS                                            */
/* -------------------------------------------------- */

static void draw_settings(void)
{
    page_header("SETTINGS");

    text(30, 70, "CONSOLE CONFIGURATION", WHITE);

    const char *items[5] = {
        "SOUND",
        "BRIGHTNESS",
        "JOYSTICK",
        "SYSTEM INFO",
        "ABOUT RETROBOX"
    };

    for (int i = 0; i < 5; i++) {
        int y = 115 + i * 34;

        rectangle(25, y, 430, 28, DARK);

        if (page_selection == i) {
            border(25, y, 430, 28, YELLOW);
        }

        text(40, y + 10, items[i], WHITE);

        if (i == 0) {
            text(350, y + 10, sound_enabled ? "ON" : "OFF",
                 sound_enabled ? GREEN : RED);
        } else if (i == 1) {
            text(350, y + 10, brightness_high ? "HIGH" : "LOW",
                 YELLOW);
        } else if (i == 2) {
            text(350, y + 10, joystick_mode ? "ANALOG" : "DIGITAL",
                 CYAN);
        } else if (i == 3) {
            text(350, y + 10, "OPEN", CYAN);
        } else if (i == 4) {
            text(350, y + 10, "OPEN", CYAN);
        }
    }

    text(30, 290, "A CHANGE OR OPEN", CYAN);
}

/* -------------------------------------------------- */
/* SYSTEM INFO                                         */
/* -------------------------------------------------- */

static void draw_system_info(void)
{
    page_header("INFO");

    text(30, 65, "RETROBOX SYSTEM INFO", WHITE);

    text(30, 110, "CHIP ESP32 S3", CYAN);
    text(30, 140, "FLASH 16 MB", WHITE);
    text(30, 170, "PSRAM FREE", WHITE);
    number_text(170, 170, info_psram, YELLOW);

    text(30, 200, "HEAP FREE", WHITE);
    number_text(170, 200, info_heap, YELLOW);

    text(30, 230, "UPTIME SEC", WHITE);
    number_text(170, 230, info_uptime, YELLOW);

    text(30, 260, "DISPLAY ILI9488", CYAN);
    text(30, 280, "480 X 320", CYAN);
}

/* -------------------------------------------------- */
/* SAVES                                               */
/* -------------------------------------------------- */

static void draw_saves(void)
{
    page_header("SAVES");

    text(30, 70, "SAVE GAME MANAGER", WHITE);

    rectangle(25, 120, 430, 60, DARK);
    text(40, 140, "SD CARD REQUIRED", YELLOW);

    text(30, 200, "SAVE STATES", CYAN);
    text(30, 220, "GAME PROGRESS", CYAN);
    text(30, 240, "HIGH SCORES", CYAN);
}

/* -------------------------------------------------- */
/* PAGE DRAW                                           */
/* -------------------------------------------------- */

static void draw_page(void)
{
    if (system_info_view) {
        draw_system_info();
        return;
    }

    switch (current_page) {
        case 0: draw_games(); break;
        case 1: draw_systems(); break;
        case 2: draw_search(); break;
        case 3: draw_favorites(); break;
        case 4: draw_settings(); break;
        case 5: draw_saves(); break;
        default: draw_dashboard(); break;
    }
}

/* -------------------------------------------------- */
/* PUBLIC FUNCTIONS                                    */
/* -------------------------------------------------- */

void dashboard_init(esp_lcd_panel_handle_t panel,
                    uint16_t *framebuffer)
{
    display = panel;
    screen = framebuffer;

    selected_item = 0;
    current_page = -1;
    page_selection = 0;
    system_info_view = false;

    search_text[0] = '\0';
    search_letter = 0;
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
    page_selection = 0;
    system_info_view = false;
    dashboard_show();
}

void dashboard_go_back(void)
{
    if (system_info_view) {
        system_info_view = false;
        page_selection = 3;
        dashboard_show();
        return;
    }

    current_page = -1;
    page_selection = 0;
    dashboard_show();
}

void dashboard_page_move(int direction)
{
    if (current_page < 0) {
        return;
    }

    int maximum = 0;

    switch (current_page) {
        case 0: maximum = 3; break;
        case 1: maximum = 5; break;
        case 2: maximum = (int)strlen(alphabet) - 1; break;
        case 4: maximum = 4; break;
        default: maximum = 0; break;
    }

    page_selection += direction;

    if (page_selection < 0) {
        page_selection = 0;
    }

    if (page_selection > maximum) {
        page_selection = maximum;
    }

    dashboard_show();
}

int dashboard_page_get_selection(void)
{
    return page_selection;
}

void dashboard_page_action(void)
{
    if (current_page == 0) {
        /* Main code launches Snake when selected index is 1. */
        return;
    }

    if (current_page == 1) {
        /* Systems list currently informational. */
        return;
    }

    if (current_page == 2) {
        char letter = alphabet[page_selection];

        if (strlen(search_text) < sizeof(search_text) - 2) {
            int len = (int)strlen(search_text);
            search_text[len] = letter;
            search_text[len + 1] = '\0';
        }

        dashboard_show();
        return;
    }

    if (current_page == 4) {
        if (page_selection == 0) {
            sound_enabled = !sound_enabled;
        } else if (page_selection == 1) {
            brightness_high = !brightness_high;
        } else if (page_selection == 2) {
            joystick_mode = !joystick_mode;
        } else if (page_selection == 3) {
            system_info_view = true;
        }

        dashboard_show();
        return;
    }

    dashboard_show();
}

void dashboard_set_system_info(uint32_t heap,
                               uint32_t psram,
                               uint32_t uptime_seconds)
{
    info_heap = heap;
    info_psram = psram;
    info_uptime = uptime_seconds;

    if (display && current_page == 4) {
        dashboard_show();
    }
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
