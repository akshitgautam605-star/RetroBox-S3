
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
static bool snake_favorite = false;

static uint32_t info_heap = 0;
static uint32_t info_psram = 0;
static uint32_t info_uptime = 0;

static bool sound_enabled = true;
static bool brightness_high = true;
static bool joystick_mode = true;

static char search_text[32] = "";

/* =========================================================
   DRAWING
========================================================= */

static void fill_rect(int x, int y, int w, int h,
                      uint16_t color)
{
    if (!screen) return;

    if (x < 0) {
        w += x;
        x = 0;
    }

    if (y < 0) {
        h += y;
        y = 0;
    }

    if (x + w > W) w = W - x;
    if (y + h > H) h = H - y;

    if (w <= 0 || h <= 0) return;

    for (int yy = y; yy < y + h; yy++) {
        for (int xx = x; xx < x + w; xx++) {
            screen[yy * W + xx] = color;
        }
    }
}

static void rect(int x, int y, int w, int h,
                 uint16_t color)
{
    fill_rect(x, y, w, 2, color);
    fill_rect(x, y + h - 2, w, 2, color);
    fill_rect(x, y, 2, h, color);
    fill_rect(x + w - 2, y, 2, h, color);
}

static void clear_screen(uint16_t color)
{
    if (!screen) return;

    for (int i = 0; i < W * H; i++) {
        screen[i] = color;
    }
}

/* =========================================================
   5x7 FONT
========================================================= */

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

static void draw_char(int x, int y, char c,
                      uint16_t color, int scale)
{
    if (c >= 'a' && c <= 'z') {
        c = c - 'a' + 'A';
    }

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
    if (!text) return;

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

    snprintf(
        buffer,
        sizeof(buffer),
        "%lu",
        (unsigned long)number
    );

    draw_text(x, y, buffer, color, scale);
}

/* =========================================================
   UI HELPERS
========================================================= */

static void draw_header(const char *title)
{
    fill_rect(0, 0, W, 42, C_PANEL);
    fill_rect(0, 40, W, 2, C_CYAN);

    draw_text(14, 13, "RETROBOX OS 4", C_CYAN, 2);
    draw_text(310, 13, title, C_WHITE, 2);
}

static void draw_footer(const char *text)
{
    fill_rect(0, H - 26, W, 26, C_PANEL);
    draw_text(10, H - 18, text, C_GRAY, 1);
}

static void draw_card(int x, int y, int w, int h,
                      const char *title,
                      const char *subtitle,
                      uint16_t color,
                      bool selected)
{
    fill_rect(x, y, w, h, C_PANEL2);

    rect(
        x, y, w, h,
        selected ? C_WHITE : color
    );

    fill_rect(x + 8, y + 8, w - 16, 5, color);

    draw_text(x + 12, y + 24, title, C_WHITE, 2);
    draw_text(x + 12, y + 52, subtitle, C_GRAY, 1);

    if (selected) {
        fill_rect(x + w - 17, y + 10, 7, 7, C_GREEN);
    }
}

/* =========================================================
   HOME
========================================================= */

static void draw_dashboard(void)
{
    clear_screen(C_BG);
    draw_header("HOME");

    draw_text(18, 56, "SELECT A SECTION", C_GRAY, 1);

    draw_card(
        16, 76, 144, 88,
        "GAMES", "PLAY",
        C_BLUE, selected_item == 0
    );

    draw_card(
        168, 76, 144, 88,
        "SYSTEMS", "LIBRARY",
        C_GREEN, selected_item == 1
    );

    draw_card(
        320, 76, 144, 88,
        "SEARCH", "FIND GAME",
        C_PURPLE, selected_item == 2
    );

    draw_card(
        16, 178, 144, 88,
        "FAVORITES", "MY GAMES",
        C_ORANGE, selected_item == 3
    );

    draw_card(
        168, 178, 144, 88,
        "SETTINGS", "CONFIGURE",
        C_CYAN, selected_item == 4
    );

    draw_card(
        320, 178, 144, 88,
        "SAVES", "SD CARD",
        C_RED, selected_item == 5
    );

    draw_footer("JOYSTICK: MOVE     A: OPEN");
}

/* =========================================================
   GAMES
========================================================= */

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

    draw_text(
        18, 52,
        "BUILT-IN GAME COLLECTION",
        C_GRAY, 1
    );

    for (int i = 0; i < 4; i++) {
        int y = 68 + i * 46;

        fill_rect(16, y, 448, 38, C_PANEL2);

        rect(
            16, y, 448, 38,
            page_selection == i ? C_WHITE : C_BLUE
        );

        draw_text(30, y + 13, games[i], C_WHITE, 1);

        draw_text(
            350, y + 13,
            i == 1 ? "READY" : "COMING",
            i == 1 ? C_GREEN : C_GRAY,
            1
        );

        if (i == 1 && snake_favorite) {
            draw_text(420, y + 13, "*", C_YELLOW, 1);
        }
    }

    draw_footer("UP/DOWN SELECT   A PLAY   B BACK");
}

/* =========================================================
   SYSTEMS
========================================================= */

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

        rect(
            18, y, 444, 32,
            page_selection == i ? C_WHITE : C_GREEN
        );

        draw_text(30, y + 12, systems[i], C_WHITE, 1);

        if (i == 5) {
            draw_text(350, y + 12, "SD LATER", C_YELLOW, 1);
        }
    }

    draw_footer("UP/DOWN SELECT   B BACK");
}

/* =========================================================
   SEARCH
========================================================= */

static void draw_search(void)
{
    clear_screen(C_BG);
    draw_header("SEARCH");

    fill_rect(20, 52, 440, 34, C_PANEL2);
    rect(20, 52, 440, 34, C_CYAN);

    draw_text(30, 65, "SEARCH:", C_WHITE, 1);
    draw_text(110, 65, search_text, C_GREEN, 1);

    const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    for (int i = 0; i < 26; i++) {
        int col = i % 7;
        int row = i / 7;

        int x = 30 + col * 60;
        int y = 96 + row * 36;

        fill_rect(x, y, 48, 30, C_PANEL2);

        rect(
            x, y, 48, 30,
            page_selection == i ? C_WHITE : C_BLUE
        );

        char letter[2] = {letters[i], '\0'};

        draw_text(x + 17, y + 11, letter, C_WHITE, 1);
    }

    const char *buttons[] = {
        "SPACE", "DELETE", "CLEAR"
    };

    for (int i = 0; i < 3; i++) {
        int x = 30 + i * 145;
        int index = 26 + i;

        fill_rect(x, 246, 130, 30, C_PANEL2);

        rect(
            x, 246, 130, 30,
            page_selection == index ? C_WHITE : C_PURPLE
        );

        draw_text(x + 10, 257, buttons[i], C_WHITE, 1);
    }

    draw_footer("A ADD/EDIT   B BACK");
}

/* =========================================================
   FAVORITES
========================================================= */

static void draw_favorites(void)
{
    clear_screen(C_BG);
    draw_header("FAVORITES");

    fill_rect(20, 58, 440, 42, C_PANEL2);
    rect(20, 58, 440, 42, C_ORANGE);

    draw_text(34, 73, "YOUR FAVORITE GAMES", C_WHITE, 1);

    if (snake_favorite) {
        fill_rect(20, 112, 440, 48, C_PANEL2);

        rect(
            20, 112, 440, 48,
            page_selection == 0 ? C_WHITE : C_GREEN
        );

        draw_text(34, 130, "SNAKE PLAYABLE", C_GREEN, 1);
        draw_text(340, 130, "FAVORITE", C_YELLOW, 1);
    } else {
        fill_rect(20, 112, 440, 90, C_PANEL2);
        rect(20, 112, 440, 90, C_BLUE);

        draw_text(34, 134, "NO FAVORITES YET", C_GRAY, 2);
        draw_text(34, 170, "ADD SNAKE FROM GAMES", C_GRAY, 1);
    }

    draw_footer("B BACK");
}

/* =========================================================
   SYSTEM INFORMATION
========================================================= */

static void draw_system_info(void)
{
    clear_screen(C_BG);
    draw_header("SYSTEM INFO");

    fill_rect(20, 58, 440, 48, C_PANEL2);
    rect(20, 58, 440, 48, C_BLUE);

    draw_text(34, 76, "ESP32-S3 N16R8", C_CYAN, 2);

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

    snprintf(
        uptime,
        sizeof(uptime),
        "%02lu:%02lu:%02lu",
        (unsigned long)hours,
        (unsigned long)minutes,
        (unsigned long)seconds
    );

    draw_text(210, 238, uptime, C_YELLOW, 1);

    draw_footer("B BACK");
}

/* =========================================================
   SETTINGS
========================================================= */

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

        rect(
            18, y, 444, 40,
            page_selection == i ? C_WHITE : C_CYAN
        );

        draw_text(32, y + 14, rows[i], C_WHITE, 1);

        if (i == 0) {
            draw_text(
                350, y + 14,
                sound_enabled ? "ON" : "OFF",
                sound_enabled ? C_GREEN : C_RED,
                1
            );
        }

        if (i == 1) {
            draw_text(
                350, y + 14,
                brightness_high ? "HIGH" : "LOW",
                C_YELLOW, 1
            );
        }

        if (i == 2) {
            draw_text(
                350, y + 14,
                joystick_mode ? "ON" : "OFF",
                C_GREEN, 1
            );
        }

        if (i == 3) {
            draw_text(350, y + 14, "OPEN", C_BLUE, 1);
        }
    }

    draw_footer("A CHANGE/OPEN   B BACK");
}

/* =========================================================
   SAVES
========================================================= */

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
    draw_text(34, 180, "SAVE FEATURES COMING", C_GRAY, 1);

    draw_footer("B BACK");
}

/* =========================================================
   PAGE RENDERER
========================================================= */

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

/* =========================================================
   INITIALIZATION
========================================================= */

void dashboard_init(
    esp_lcd_panel_handle_t panel,
    uint16_t *framebuffer
)
{
    display = panel;
    screen = framebuffer;

    selected_item = 0;
    current_page = -1;
    page_selection = 0;

    system_info_view = false;
    snake_favorite = false;

    sound_enabled = true;
    brightness_high = true;
    joystick_mode = true;

    search_text[0] = '\0';

    dashboard_show();
}

/* =========================================================
   HOME SELECTION
========================================================= */

void dashboard_set_selection(int selection)
{
    if (selection < 0) selection = 0;

    if (selection >= DASHBOARD_ITEMS) {
        selection = DASHBOARD_ITEMS - 1;
    }

    selected_item = selection;

    if (current_page == -1) {
        dashboard_show();
    }
}

/* =========================================================
   OPEN / BACK
========================================================= */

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

bool dashboard_is_home(void)
{
    return current_page == -1;
}

/* =========================================================
   PAGE NAVIGATION
========================================================= */

void dashboard_page_move(int direction)
{
    if (current_page == -1 || system_info_view) {
        return;
    }

    int maximum = 0;

    switch (current_page) {
        case 0:
            maximum = 3;
            break;

        case 1:
            maximum = 5;
            break;

        case 2:
            maximum = 28;
            break;

        case 3:
            maximum = 0;
            break;

        case 4:
            maximum = 3;
            break;

        default:
            maximum = 0;
            break;
    }

    page_selection += direction;

    if (page_selection < 0) {
        page_selection = maximum;
    }

    if (page_selection > maximum) {
        page_selection = 0;
    }

    dashboard_show();
}

int dashboard_page_get_selection(void)
{
    return page_selection;
}

/* =========================================================
   PAGE ACTION
========================================================= */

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

    /* SEARCH */
    if (current_page == 2) {
        int length = strlen(search_text);

        if (page_selection >= 0 && page_selection <= 25) {
            char letter = 'A' + page_selection;

            if (length < (int)sizeof(search_text) - 1) {
                search_text[length] = letter;
                search_text[length + 1] = '\0';
            }
        } else if (page_selection == 26) {
            if (length < (int)sizeof(search_text) - 1) {
                search_text[length] = ' ';
                search_text[length + 1] = '\0';
            }
        } else if (page_selection == 27) {
            if (length > 0) {
                search_text[length - 1] = '\0';
            }
        } else if (page_selection == 28) {
            search_text[0] = '\0';
        }
    }

    /* FAVORITES */
    if (current_page == 3) {
        snake_favorite = !snake_favorite;
    }

    /* SETTINGS */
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

            default:
                break;
        }
    }

    dashboard_show();
}

/* =========================================================
   SYSTEM INFORMATION UPDATE
========================================================= */

void dashboard_set_system_info(
    uint32_t heap,
    uint32_t psram,
    uint32_t uptime_seconds
)
{
    info_heap = heap;
    info_psram = psram;
    info_uptime = uptime_seconds;

    if (current_page == 4 && system_info_view) {
        dashboard_show();
    }
}

/* =========================================================
   RETROBOX OS 4.0 ADDITIONAL API
========================================================= */

bool dashboard_is_snake_favorite(void)
{
    return snake_favorite;
}

void dashboard_toggle_snake_favorite(void)
{
    snake_favorite = !snake_favorite;
    dashboard_show();
}

void dashboard_clear_search(void)
{
    search_text[0] = '\0';
    dashboard_show();
}

const char *dashboard_get_search_text(void)
{
    return search_text;
}

bool dashboard_sound_enabled(void)
{
    return sound_enabled;
}

bool dashboard_brightness_high(void)
{
    return brightness_high;
}

bool dashboard_joystick_enabled(void)
{
    return joystick_mode;
}

/* =========================================================
   DISPLAY
========================================================= */

void dashboard_show(void)
{
    if (!display || !screen) {
        return;
    }

    if (current_page == -1) {
        draw_dashboard();
    } else {
        draw_page();
    }

    esp_lcd_panel_draw_bitmap(
        display,
        0,
        0,
        W,
        H,
        screen
    );
}
