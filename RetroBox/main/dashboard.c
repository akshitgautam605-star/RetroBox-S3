
#include "dashboard.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define W 480
#define H 320

#define C_BG       0x0841
#define C_PANEL    0x18E3
#define C_PANEL2   0x2124
#define C_WHITE    0xFFFF
#define C_GRAY     0xBDF7
#define C_BLUE     0x07FF
#define C_GREEN    0x07E0
#define C_YELLOW   0xFFE0
#define C_RED      0xF800
#define C_PURPLE   0xF81F
#define C_CYAN     0x07FF
#define C_ORANGE   0xFD20

static esp_lcd_panel_handle_t display = NULL;
static uint16_t *screen = NULL;

static int selected_item = 0;
static int current_page = -1;
static int page_selection = 0;

static bool system_info_view = false;

static uint32_t info_heap = 0;
static uint32_t info_psram = 0;
static uint32_t info_uptime = 0;

static bool sound_enabled = true;
static bool brightness_high = true;
static bool joystick_mode = true;

static char search_text[32] = "";
static int search_letter = 0;

/* ---------------------------------------------------------
   BASIC DRAWING
--------------------------------------------------------- */

static void pixel(int x, int y, uint16_t color)
{
    if (!screen || x < 0 || y < 0 || x >= W || y >= H)
        return;

    screen[y * W + x] = color;
}

static void fill_rect(int x, int y, int w, int h, uint16_t color)
{
    if (!screen)
        return;

    if (x < 0) {
        w += x;
        x = 0;
    }

    if (y < 0) {
        h += y;
        y = 0;
    }

    if (x + w > W)
        w = W - x;

    if (y + h > H)
        h = H - y;

    if (w <= 0 || h <= 0)
        return;

    for (int yy = y; yy < y + h; yy++) {
        for (int xx = x; xx < x + w; xx++) {
            screen[yy * W + xx] = color;
        }
    }
}

static void rect(int x, int y, int w, int h, uint16_t color)
{
    fill_rect(x, y, w, 2, color);
    fill_rect(x, y + h - 2, w, 2, color);
    fill_rect(x, y, 2, h, color);
    fill_rect(x + w - 2, y, 2, h, color);
}

static void clear_screen(uint16_t color)
{
    if (!screen)
        return;

    for (int i = 0; i < W * H; i++)
        screen[i] = color;
}

/* ---------------------------------------------------------
   SIMPLE 5x7 FONT
--------------------------------------------------------- */

static const uint8_t *get_glyph(char c)
{
    static const uint8_t blank[7] = {0,0,0,0,0,0,0};

    static const uint8_t A[7] = {14,17,17,31,17,17,17};
    static const uint8_t B[7] = {30,17,17,30,17,17,30};
    static const uint8_t C[7] = {14,17,16,16,16,17,14};
    static const uint8_t D[7] = {30,17,17,17,17,17,30};
    static const uint8_t E[7] = {31,16,16,30,16,16,31};
    static const uint8_t F[7] = {31,16,16,30,16,16,16};
    static const uint8_t G[7] = {14,17,16,23,17,17,14};
    static const uint8_t H[7] = {17,17,17,31,17,17,17};
    static const uint8_t I[7] = {14,4,4,4,4,4,14};
    static const uint8_t J[7] = {7,2,2,2,18,18,12};
    static const uint8_t K[7] = {17,18,20,24,20,18,17};
    static const uint8_t L[7] = {16,16,16,16,16,16,31};
    static const uint8_t M[7] = {17,27,21,21,17,17,17};
    static const uint8_t N[7] = {17,25,21,19,17,17,17};
    static const uint8_t O[7] = {14,17,17,17,17,17,14};
    static const uint8_t P[7] = {30,17,17,30,16,16,16};
    static const uint8_t Q[7] = {14,17,17,17,21,18,13};
    static const uint8_t R[7] = {30,17,17,30,20,18,17};
    static const uint8_t S[7] = {15,16,16,14,1,1,30};
    static const uint8_t T[7] = {31,4,4,4,4,4,4};
    static const uint8_t U[7] = {17,17,17,17,17,17,14};
    static const uint8_t V[7] = {17,17,17,17,17,10,4};
    static const uint8_t X[7] = {17,17,10,4,10,17,17};
    static const uint8_t Y[7] = {17,17,10,4,4,4,4};
    static const uint8_t Z[7] = {31,1,2,4,8,16,31};

    static const uint8_t N0[7] = {14,17,19,21,25,17,14};
    static const uint8_t N1[7] = {4,12,4,4,4,4,14};
    static const uint8_t N2[7] = {14,17,1,2,4,8,31};
    static const uint8_t N3[7] = {30,1,1,14,1,1,30};
    static const uint8_t N4[7] = {2,6,10,18,31,2,2};
    static const uint8_t N5[7] = {31,16,16,30,1,1,30};
    static const uint8_t N6[7] = {14,16,16,30,17,17,14};
    static const uint8_t N7[7] = {31,1,2,4,8,8,8};
    static const uint8_t N8[7] = {14,17,17,14,17,17,14};
    static const uint8_t N9[7] = {14,17,17,15,1,1,14};

    static const uint8_t dash[7] = {0,0,0,31,0,0,0};
    static const uint8_t colon[7] = {0,4,4,0,4,4,0};
    static const uint8_t dot[7] = {0,0,0,0,0,4,4};
    static const uint8_t slash[7] = {1,2,2,4,8,8,16};
    static const uint8_t plus[7] = {0,4,4,31,4,4,0};
    static const uint8_t star[7] = {0,21,14,31,14,21,0};
    static const uint8_t question[7] = {14,17,1,2,4,0,4};

    switch (c) {
        case 'A': return A;
        case 'B': return B;
        case 'C': return C;
        case 'D': return D;
        case 'E': return E;
        case 'F': return F;
        case 'G': return G;
        case 'H': return H;
        case 'I': return I;
        case 'J': return J;
        case 'K': return K;
        case 'L': return L;
        case 'M': return M;
        case 'N': return N;
        case 'O': return O;
        case 'P': return P;
        case 'Q': return Q;
        case 'R': return R;
        case 'S': return S;
        case 'T': return T;
        case 'U': return U;
        case 'V': return V;
        case 'X': return X;
        case 'Y': return Y;
        case 'Z': return Z;

        case '0': return N0;
        case '1': return N1;
        case '2': return N2;
        case '3': return N3;
        case '4': return N4;
        case '5': return N5;
        case '6': return N6;
        case '7': return N7;
        case '8': return N8;
        case '9': return N9;

        case '-': return dash;
        case ':': return colon;
        case '.': return dot;
        case '/': return slash;
        case '+': return plus;
        case '*': return star;
        case '?': return question;
        case ' ': return blank;

        default: return question;
    }
}

static void draw_char(int x, int y, char c, uint16_t color, int scale)
{
    if (c >= 'a' && c <= 'z')
        c = c - 'a' + 'A';

    const uint8_t *glyph = get_glyph(c);

    for (int row = 0; row < 7; row++) {
        for (int col = 0; col < 5; col++) {
            if (glyph[row] & (1 << (4 - col))) {
                fill_rect(
                    x + col * scale,
                    y + row * scale,
                    scale,
                    scale,
                    color
                );
            }
        }
    }
}

static void draw_text(int x, int y, const char *text,
                     uint16_t color, int scale)
{
    if (!text)
        return;

    while (*text) {
        draw_char(x, y, *text, color, scale);
        x += 6 * scale;
        text++;
    }
}

static void draw_number(int x, int y, uint32_t number,
                       uint16_t color, int scale)
{
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%lu",
             (unsigned long)number);
    draw_text(x, y, buffer, color, scale);
}

/* ---------------------------------------------------------
   UI HELPERS
--------------------------------------------------------- */

static void draw_header(const char *title)
{
    fill_rect(0, 0, W, 42, C_PANEL);
    fill_rect(0, 40, W, 2, C_BLUE);

    draw_text(14, 13, "RETROBOX OS", C_CYAN, 2);
    draw_text(250, 13, title, C_WHITE, 2);
}

static void draw_footer(const char *text)
{
    fill_rect(0, H - 26, W, 26, C_PANEL);
    draw_text(10, H - 18, text, C_GRAY, 1);
}

static void draw_card(int x, int y, int w, int h,
                      const char *title, const char *subtitle,
                      uint16_t color, bool selected)
{
    uint16_t border_color = selected ? C_WHITE : color;

    fill_rect(x, y, w, h, C_PANEL2);
    rect(x, y, w, h, border_color);

    fill_rect(x + 8, y + 8, w - 16, 6, color);

    draw_text(x + 12, y + 25, title, C_WHITE, 2);
    draw_text(x + 12, y + 52, subtitle, C_GRAY, 1);

    if (selected) {
        fill_rect(x + w - 16, y + 10, 8, 8, C_GREEN);
    }
}

/* ---------------------------------------------------------
   HOME DASHBOARD
--------------------------------------------------------- */

static void draw_dashboard(void)
{
    clear_screen(C_BG);

    draw_header("HOME");

    draw_text(18, 56, "YOUR GAMING SYSTEM", C_GRAY, 1);

    draw_card(16, 76, 144, 88,
              "GAMES", "PLAY", C_BLUE,
              selected_item == 0);

    draw_card(168, 76, 144, 88,
              "SYSTEMS", "LIBRARY", C_GREEN,
              selected_item == 1);

    draw_card(320, 76, 144, 88,
              "SEARCH", "FIND GAME", C_PURPLE,
              selected_item == 2);

    draw_card(16, 178, 144, 88,
              "FAVORITES", "SAVED LIST", C_ORANGE,
              selected_item == 3);

    draw_card(168, 178, 144, 88,
              "SETTINGS", "CONFIGURE", C_CYAN,
              selected_item == 4);

    draw_card(320, 178, 144, 88,
              "SAVES", "SAVE MANAGER", C_RED,
              selected_item == 5);

    draw_footer("JOYSTICK: MOVE     A: OPEN");
}

/* ---------------------------------------------------------
   GAMES PAGE
--------------------------------------------------------- */

static void draw_games(void)
{
    const char *games[] = {
        "SPACE DEFENDER",
        "SNAKE PLAYABLE",
        "BRICK BREAKER",
        "PIXEL RUNNER"
    };

    clear_screen(C_BG);
    draw_header("GAMES");

    for (int i = 0; i < 4; i++) {
        int y = 62 + i * 48;

        fill_rect(16, y, 448, 40, C_PANEL2);

        rect(16, y, 448, 40,
             page_selection == i ? C_WHITE : C_BLUE);

        draw_text(30, y + 14, games[i], C_WHITE, 2);

        if (i == 1)
            draw_text(350, y + 14, "READY", C_GREEN, 1);
        else
            draw_text(350, y + 14, "DEMO", C_GRAY, 1);
    }

    draw_footer("UP/DOWN: SELECT     A: PLAY     B: BACK");
}

/* ---------------------------------------------------------
   SYSTEMS PAGE
--------------------------------------------------------- */

static void draw_systems(void)
{
    const char *systems[] = {
        "ARCADE",
        "RETRO GAMES",
        "CLASSIC",
        "MODERN",
        "BUILT-IN GAMES",
        "SD CARD SYSTEM"
    };

    clear_screen(C_BG);
    draw_header("SYSTEMS");

    for (int i = 0; i < 6; i++) {
        int y = 54 + i * 38;

        fill_rect(18, y, 444, 32, C_PANEL2);

        rect(18, y, 444, 32,
             page_selection == i ? C_WHITE : C_GREEN);

        draw_text(30, y + 12, systems[i], C_WHITE, 1);
    }

    draw_footer("UP/DOWN: SELECT     B: BACK");
}

/* ---------------------------------------------------------
   SEARCH PAGE
--------------------------------------------------------- */

static void draw_search(void)
{
    clear_screen(C_BG);
    draw_header("SEARCH");

    fill_rect(20, 52, 440, 32, C_PANEL2);
    rect(20, 52, 440, 32, C_CYAN);

    draw_text(30, 64, "SEARCH:", C_WHITE, 1);
    draw_text(110, 64, search_text, C_GREEN, 1);

    const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    for (int i = 0; i < 26; i++) {
        int col = i % 7;
        int row = i / 7;

        int x = 30 + col * 60;
        int y = 98 + row * 42;

        fill_rect(x, y, 48, 32, C_PANEL2);

        rect(x, y, 48, 32,
             page_selection == i ? C_WHITE : C_BLUE);

        char letter[2] = {letters[i], '\0'};
        draw_text(x + 17, y + 12, letter, C_WHITE, 1);
    }

    draw_footer("A: ADD LETTER     B: BACK");
}

/* ---------------------------------------------------------
   FAVORITES PAGE
--------------------------------------------------------- */

static void draw_favorites(void)
{
    clear_screen(C_BG);
    draw_header("FAVORITES");

    fill_rect(20, 62, 440, 54, C_PANEL2);
    rect(20, 62, 440, 54, C_ORANGE);

    draw_text(34, 82, "FAVORITE GAMES", C_WHITE, 2);

    fill_rect(20, 130, 440, 100, C_PANEL2);
    rect(20, 130, 440, 100, C_BLUE);

    draw_text(34, 150, "NO FAVORITES YET", C_GRAY, 2);
    draw_text(34, 184, "FEATURE READY FOR", C_GRAY, 1);
    draw_text(34, 198, "GAME LIBRARY UPGRADE", C_GRAY, 1);

    draw_footer("B: BACK");
}

/* ---------------------------------------------------------
   SYSTEM INFORMATION
--------------------------------------------------------- */

static void draw_system_info(void)
{
    clear_screen(C_BG);
    draw_header("SYSTEM INFO");

    fill_rect(20, 58, 440, 48, C_PANEL2);
    rect(20, 58, 440, 48, C_BLUE);

    draw_text(34, 76, "ESP32-S3", C_CYAN, 2);

    fill_rect(20, 118, 440, 42, C_PANEL2);
    rect(20, 118, 440, 42, C_GREEN);

    draw_text(34, 134, "FREE HEAP:", C_WHITE, 1);
    draw_number(210, 134, info_heap, C_YELLOW, 1);
    draw_text(370, 134, "BYTES", C_GRAY, 1);

    fill_rect(20, 170, 440, 42, C_PANEL2);
    rect(20, 170, 440, 42, C_PURPLE);

    draw_text(34, 186, "FREE PSRAM:", C_WHITE, 1);
    draw_number(210, 186, info_psram, C_YELLOW, 1);
    draw_text(370, 186, "BYTES", C_GRAY, 1);

    fill_rect(20, 222, 440, 42, C_PANEL2);
    rect(20, 222, 440, 42, C_ORANGE);

    draw_text(34, 238, "UPTIME:", C_WHITE, 1);

    uint32_t hours = info_uptime / 3600;
    uint32_t minutes = (info_uptime % 3600) / 60;
    uint32_t seconds = info_uptime % 60;

    char uptime[24];
    snprintf(uptime, sizeof(uptime),
             "%02lu:%02lu:%02lu",
             (unsigned long)hours,
             (unsigned long)minutes,
             (unsigned long)seconds);

    draw_text(210, 238, uptime, C_YELLOW, 1);

    draw_footer("B: BACK");
}

/* ---------------------------------------------------------
   SETTINGS PAGE
--------------------------------------------------------- */

static void draw_settings(void)
{
    const char *rows[] = {
        "SOUND",
        "BRIGHTNESS",
        "JOYSTICK MODE",
        "SYSTEM INFORMATION"
    };

    clear_screen(C_BG);
    draw_header("SETTINGS");

    for (int i = 0; i < 4; i++) {
        int y = 64 + i * 48;

        fill_rect(18, y, 444, 40, C_PANEL2);

        rect(18, y, 444, 40,
             page_selection == i ? C_WHITE : C_CYAN);

        draw_text(32, y + 14, rows[i], C_WHITE, 1);

        if (i == 0)
            draw_text(350, y + 14,
                      sound_enabled ? "ON" : "OFF",
                      sound_enabled ? C_GREEN : C_RED, 1);

        if (i == 1)
            draw_text(350, y + 14,
                      brightness_high ? "HIGH" : "LOW",
                      C_YELLOW, 1);

        if (i == 2)
            draw_text(350, y + 14,
                      joystick_mode ? "ON" : "OFF",
                      C_GREEN, 1);

        if (i == 3)
            draw_text(350, y + 14, "OPEN", C_BLUE, 1);
    }

    draw_footer("A: CHANGE/OPEN     B: BACK");
}

/* ---------------------------------------------------------
   SAVE PAGE
--------------------------------------------------------- */

static void draw_saves(void)
{
    clear_screen(C_BG);
    draw_header("SAVE MANAGER");

    fill_rect(20, 64, 440, 50, C_PANEL2);
    rect(20, 64, 440, 50, C_GREEN);

    draw_text(34, 82, "GAME SAVE SYSTEM", C_WHITE, 2);

    fill_rect(20, 124, 440, 92, C_PANEL2);
    rect(20, 124, 440, 92, C_BLUE);

    draw_text(34, 144, "SD CARD REQUIRED", C_YELLOW, 2);
    draw_text(34, 180, "SAVE FEATURES WILL BE", C_GRAY, 1);
    draw_text(34, 194, "ACTIVATED LATER", C_GRAY, 1);

    draw_footer("B: BACK");
}

/* ---------------------------------------------------------
   PAGE DRAWER
--------------------------------------------------------- */

static void draw_page(void)
{
    if (system_info_view) {
        draw_system_info();
        return;
    }

    switch (current_page) {
        case 0:
            draw_games();
            break;

        case 1:
            draw_systems();
            break;

        case 2:
            draw_search();
            break;

        case 3:
            draw_favorites();
            break;

        case 4:
            draw_settings();
            break;

        case 5:
            draw_saves();
            break;

        default:
            draw_dashboard();
            break;
    }
}

/* ---------------------------------------------------------
   PUBLIC FUNCTIONS
--------------------------------------------------------- */

void dashboard_init(esp_lcd_panel_handle_t panel,
                   uint16_t *framebuffer)
{
    display = panel;
    screen = framebuffer;

    selected_item = 0;
    current_page = -1;
    page_selection = 0;

    system_info_view = false;

    sound_enabled = true;
    brightness_high = true;
    joystick_mode = true;

    search_text[0] = '\0';
    search_letter = 0;

    dashboard_show();
}

void dashboard_set_selection(int selection)
{
    if (selection < 0)
        selection = 0;

    if (selection >= DASHBOARD_ITEMS)
        selection = DASHBOARD_ITEMS - 1;

    selected_item = selection;

    if (current_page == -1)
        dashboard_show();
}

void dashboard_open_selected(void)
{
    current_page = selected_item;
    page_selection = 0;
    system_info_view = false;

    dashboard_show();
}

void dashboard_go_back(void)
{
    if (system_info_view) {
        system_info_view = false;
    } else {
        current_page = -1;
        page_selection = 0;
    }

    dashboard_show();
}

void dashboard_page_move(int direction)
{
    if (current_page == -1)
        return;

    if (system_info_view)
        return;

    int maximum = 0;

    switch (current_page) {
        case 0:
            maximum = 3;
            break;

        case 1:
            maximum = 5;
            break;

        case 2:
            maximum = 25;
            break;

        case 4:
            maximum = 3;
            break;

        default:
            maximum = 0;
            break;
    }

    page_selection += direction;

    if (page_selection < 0)
        page_selection = maximum;

    if (page_selection > maximum)
        page_selection = 0;

    dashboard_show();
}

int dashboard_page_get_selection(void)
{
    return page_selection;
}

bool dashboard_is_home(void)
{
    return (current_page == -1);
}

void dashboard_page_action(void)
{
    if (current_page == -1) {
        dashboard_open_selected();
        return;
    }

    if (system_info_view) {
        system_info_view = false;
        dashboard_show();
        return;
    }

    if (current_page == 2) {
        const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

        if (page_selection >= 0 && page_selection < 26) {
            char letter = letters[page_selection];

            int length = strlen(search_text);

            if (length < (int)sizeof(search_text) - 1) {
                search_text[length] = letter;
                search_text[length + 1] = '\0';
            }

            search_letter = page_selection;
        }
    }

    if (current_page == 4) {
        switch (page_selection) {
            case 0:
                sound_enabled = !sound_enabled;
                break;

            case 1:
                brightness_high = !brightness_high;
                break;

            case 2:
                joystick_mode = !joystick_mode;
                break;

            case 3:
                system_info_view = true;
                break;
        }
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

    if (current_page == 4 && system_info_view)
        dashboard_show();
}

void dashboard_show(void)
{
    if (display == NULL || screen == NULL)
        return;

    if (current_page == -1)
        draw_dashboard();
    else
        draw_page();

    esp_lcd_panel_draw_bitmap(
        display,
        0,
        0,
        W,
        H,
        screen
    );
}
