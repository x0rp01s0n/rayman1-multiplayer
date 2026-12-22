#include "coop_lan.c"
#include "coop_lobby_servers.c"
#include "coop_lobby_text.c"
#ifdef _WIN32
#include <shellapi.h>
#endif

/* Credit in the bottom-left corner, in a dark red from the menu background (the © Ubisoft
   line sits bottom right). Clicking it opens the project page. */
#define LOBBY_CREDIT_URL "https://github.com/x0rp01s0n/rayman1-multiplayer"
enum { LOBBY_CREDIT_X = 5, LOBBY_CREDIT_Y = 188, LOBBY_CREDIT_COLOR = 206 };
static const char lobby_credit[] = "MOD MADE BY NULL234";

/* Compact 4x6 pixel font (5px cell advance) for multi-line notices on 320x200. */
static const u8* lobby_small_glyph(char ch) {
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    static const struct { char c; u8 rows[6]; } glyphs[] = {
        {'A', { 6, 9,15, 9, 9, 0}}, {'B', {14, 9,14, 9,14, 0}},
        {'C', { 7, 8, 8, 8, 7, 0}}, {'D', {14, 9, 9, 9,14, 0}},
        {'E', {15, 8,14, 8,15, 0}}, {'F', {15, 8,14, 8, 8, 0}},
        {'G', { 7, 8,11, 9, 7, 0}}, {'H', { 9, 9,15, 9, 9, 0}},
        {'I', {14, 4, 4, 4,14, 0}}, {'J', { 7, 2, 2,10, 4, 0}},
        {'K', { 9,10,12,10, 9, 0}}, {'L', { 8, 8, 8, 8,15, 0}},
        {'M', { 9,15,15, 9, 9, 0}}, {'N', { 9,13,11, 9, 9, 0}},
        {'O', { 6, 9, 9, 9, 6, 0}}, {'P', {14, 9,14, 8, 8, 0}},
        {'Q', { 6, 9, 9,11, 7, 0}}, {'R', {14, 9,14,10, 9, 0}},
        {'S', { 7, 8, 6, 1,14, 0}}, {'T', {14, 4, 4, 4, 4, 0}},
        {'U', { 9, 9, 9, 9, 6, 0}}, {'V', { 9, 9, 9, 6, 6, 0}},
        {'W', { 9, 9,15,15, 9, 0}}, {'X', { 9, 9, 6, 9, 9, 0}},
        {'Y', { 9, 9, 6, 4, 4, 0}}, {'Z', {15, 2, 4, 8,15, 0}},
        {'0', { 6, 9,11,13, 6, 0}}, {'1', { 4,12, 4, 4,14, 0}},
        {'2', {14, 1, 6, 8,15, 0}}, {'3', {14, 1, 6, 1,14, 0}},
        {'4', { 9, 9,15, 1, 1, 0}}, {'5', {15, 8,14, 1,14, 0}},
        {'6', { 7, 8,14, 9, 6, 0}}, {'7', {15, 1, 2, 4, 4, 0}},
        {'8', { 6, 9, 6, 9, 6, 0}}, {'9', { 6, 9, 7, 1,14, 0}},
        {'.', { 0, 0, 0, 0, 4, 0}}, {',', { 0, 0, 0, 4, 4, 8}},
        {':', { 0, 4, 0, 4, 0, 0}}, {';', { 0, 4, 0, 4, 4, 8}},
        {'-', { 0, 0,14, 0, 0, 0}}, {'/', { 1, 2, 4, 8, 8, 0}},
        {'!', { 4, 4, 4, 0, 4, 0}}, {'?', { 6, 9, 2, 0, 2, 0}},
        {'[', {12, 8, 8, 8,12, 0}}, {']', { 6, 2, 2, 2, 6, 0}},
        {'(', { 2, 4, 4, 4, 2, 0}}, {')', { 8, 4, 4, 4, 8, 0}},
        {'*', { 0,10, 4,10, 0, 0}}, {'#', {10,15,10,15,10, 0}},
        {'_', { 0, 0, 0, 0,15, 0}}, {'=', { 0,15, 0,15, 0, 0}},
    };
    for (size_t i = 0; i < sizeof(glyphs) / sizeof(glyphs[0]); ++i) {
        if (glyphs[i].c == ch) return glyphs[i].rows;
    }
    return NULL;
}

static void lobby_draw_small_text(int x, int y, const char* text, u8 color) {
    if (!text) return;
    int cx = x;
    for (const char* p = text; *p; ++p, cx += 5) {
        if (*p == ' ') continue;
        const u8* rows = lobby_small_glyph(*p);
        if (!rows) continue;
        for (int r = 0; r < 6; ++r) {
            for (int c = 0; c < 4; ++c) {
                if (rows[r] & (8 >> c)) {
                    int px = cx + c;
                    int py = y + r;
                    if (px >= 0 && px < SCREEN_WIDTH && py >= 0 && py < SCREEN_HEIGHT) {
                        draw_pixel_to_buffer(draw_buffer, px, py, color);
                    }
                }
            }
        }
    }
}

static void lobby_draw_small_centered(int y, const char* text, u8 color) {
    if (!text) return;
    int w = (int)strlen(text) * 5 - 1;
    lobby_draw_small_text((SCREEN_WIDTH - w) / 2, y, text, color);
}

static const u8* lobby_credit_glyph(char ch) {
    static const u8 glyphs[][8] = {
        {'M', 17, 27, 21, 21, 17, 17, 17}, {'O', 14, 17, 17, 17, 17, 17, 14},
        {'D', 30, 17, 17, 17, 17, 17, 30}, {'A', 14, 17, 17, 31, 17, 17, 17},
        {'E', 31, 16, 16, 30, 16, 16, 31}, {'B', 30, 17, 17, 30, 17, 17, 30},
        {'Y', 17, 17, 10, 4, 4, 4, 4},     {'N', 17, 25, 21, 19, 17, 17, 17},
        {'U', 17, 17, 17, 17, 17, 17, 14}, {'L', 16, 16, 16, 16, 16, 16, 31},
        {'2', 14, 17, 1, 2, 4, 8, 31},     {'3', 30, 1, 1, 14, 1, 1, 30},
        {'4', 2, 6, 10, 18, 31, 2, 2},
    };
    for (size_t i = 0; i < sizeof(glyphs) / sizeof(glyphs[0]); ++i) {
        if (glyphs[i][0] == (u8)ch) return glyphs[i] + 1;
    }
    return NULL;
}

static int lobby_credit_width(void) {
    return (int)(sizeof(lobby_credit) - 1) * 6 - 1;
}

static void lobby_draw_credit(void) {
    int x = LOBBY_CREDIT_X;
    for (const char* c = lobby_credit; *c; ++c, x += 6) {
        const u8* rows = lobby_credit_glyph(*c);
        if (rows != NULL) lobby_draw_mark(x, LOBBY_CREDIT_Y, rows, LOBBY_CREDIT_COLOR);
    }
}

static bool lobby_credit_hit(int x, int y) {
    return x >= LOBBY_CREDIT_X - 3 && x <= LOBBY_CREDIT_X + lobby_credit_width() + 3 &&
           y >= LOBBY_CREDIT_Y - 3 && y <= LOBBY_CREDIT_Y + 10;
}

static void lobby_open_credit_url(void) {
#ifdef _WIN32
    ShellExecuteA(NULL, "open", LOBBY_CREDIT_URL, NULL, NULL, SW_SHOWNORMAL);
#else
    SDL_OpenURL(LOBBY_CREDIT_URL);
#endif
}

typedef enum {
    LOBBY_SCREEN_TITLE = 0,
    LOBBY_SCREEN_HOST = 1,
    LOBBY_SCREEN_CREATING = 2,
    LOBBY_SCREEN_JOIN = 3,
    LOBBY_SCREEN_OPTIN_JOIN = 4,
    LOBBY_SCREEN_CONNECTING = 5,
    LOBBY_SCREEN_PASSWORD = 6
} lobby_screen_t;

typedef enum {
    HOST_MODE_LAN = 0,
    HOST_MODE_PRIVATE = 1,
    HOST_MODE_PUBLIC = 2
} host_mode_t;

enum { LOBBY_HOST, LOBBY_JOIN, LOBBY_SETTINGS, LOBBY_EXIT, LOBBY_ROWS };
enum {
    LOBBY_ADDRESS = 0,
    LOBBY_ACTIONS = 1,
    LOBBY_ENABLE_ONLINE = 2, /* active when !onlineCoopAccepted */
    LOBBY_FIRST_SERVER = 3,
    LOBBY_VISIBLE_SERVERS_FULL = 5,
    LOBBY_VISIBLE_SERVERS_OPTIN = 2,
    LOBBY_ROW_TOP_FULL = 75,
    LOBBY_ROW_TOP_OPTIN = 128,
    LOBBY_ROW_HEIGHT = 18,
    LOBBY_SERVER_LIMIT = 32 + LOBBY_RECENT_LIMIT + LOBBY_FAVORITE_LIMIT + COOP_LAN_MAX_HOSTS
};

enum {
    HOST_ROW_ONLINE = 0,
    HOST_ROW_PUBLIC = 1,
    HOST_ROW_NAME = 2,
    HOST_ROW_PASSWORD = 3,
    HOST_ROW_ACCEPT = 4,
    HOST_ROW_ACTIONS = 5,
    HOST_ROW_COUNT = 6
};

enum {
    PW_ROW_INPUT = 0,
    PW_ROW_ACTIONS = 1,
    PW_ROW_COUNT = 2
};

enum {
    OPTIN_ROW_ACCEPT = 0,
    OPTIN_ROW_ACTIONS = 1,
    OPTIN_ROW_COUNT = 2
};

typedef struct {
    char address[LOBBY_ENDPOINT_SIZE];
    char label[64];
    char meta[32];
    bool pinned;
    bool local;
    bool online;
    bool has_password;
} lobby_server_t;

static display_item_t lobby_title[LOBBY_ROWS];
static lobby_server_t lobby_rows[LOBBY_SERVER_LIMIT];
static int lobby_count, lobby_scroll, lobby_choice;
static int lobby_footer_col; /* 0 = refresh, 1 = disable online, 2 = back */
static char lobby_target[LOBBY_ENDPOINT_SIZE];
static char lobby_err_buf[80];
static const char* lobby_message;
static u32 lobby_connect_started;
static lobby_screen_t lobby_screen = LOBBY_SCREEN_TITLE;
static bool lobby_side, lobby_clicked;

/* Host setup & Opt-in join state */
static bool lobby_host_online = false;
static bool lobby_host_public = false;
static int lobby_host_row = 0;
static bool lobby_host_side = false; /* false = Start, true = Back */
static bool lobby_host_optin_checked = false;
static char lobby_saved_join_addr[LOBBY_ENDPOINT_SIZE];
static char lobby_host_name[64];
static char lobby_host_password[48];
static int lobby_host_text_field = 0; /* 0 = none, 1 = name, 2 = password */

static int lobby_optin_row = 0;
static bool lobby_optin_side = false; /* false = Join, true = Back */
static bool lobby_optin_checked = false;
static char lobby_pending_code[16];

/* Password prompt state */
static int lobby_pw_row = 0;
static bool lobby_pw_side = false; /* false = Join, true = Back */
static char lobby_pw_target[LOBBY_ENDPOINT_SIZE];
static char lobby_pw_saved_join_addr[LOBBY_ENDPOINT_SIZE];

/* Save Select screen mouse & click-to-copy banner state */
static bool s_save_mouse_active = false;
static int s_save_mouse_action = 0;
static u32 s_save_code_copied_ms = 0u;

void coop_save_mouse_set_active(bool active) {
    s_save_mouse_active = active;
    s_save_mouse_action = 0;
    if (!active) s_save_code_copied_ms = 0u;
}

int coop_save_consume_action(void) {
    int a = s_save_mouse_action;
    s_save_mouse_action = 0;
    return a;
}

static u32 lobby_ticks_ms(void);

static bool lobby_save_click_coords(int x, int y, int clicks) {
    if (!s_save_mouse_active || nb_fade != 0 || msg_box_being_displayed) return false;
    /* Top-left BACK button */
    if (x >= 4 && x < 40 && y >= 0 && y < 16) {
        MENU_RETURN = 1;
        PlaySnd_old(77);
        return true;
    }
    /* Top Online Room Code (Click to Copy) banner */
    if (coop_is_host() && coop_online_is_session_online() &&
        coop_online_room_code()[0] != '\0' &&
        x >= 44 && x < 316 && y >= 0 && y < 16) {
        if (lobby_clipboard_set(coop_online_room_code())) {
            s_save_code_copied_ms = lobby_ticks_ms();
            PlaySnd_old(68);
        }
        return true;
    }
    /* Bottom action buttons: COPY / ERASE / START */
    if (y >= debut_sortie - 22 && y <= debut_sortie + 6) {
        TempsDemo = 0;
        if (x < 105) {
            positionx2 = 1;
            s_save_mouse_action = 1;
        } else if (x < 210) {
            positionx2 = 2;
            s_save_mouse_action = 2;
        } else {
            positionx2 = 3;
            s_save_mouse_action = 3;
        }
        return true;
    }
    /* Save slot rows (1..NBRE_SAVE) */
    int row_step = ecarty + 23;
    int top_y = debut_options - 22;
    if (row_step > 0 && y >= top_y && y < top_y + NBRE_SAVE * row_step) {
        int slot = (y - top_y) / row_step + 1;
        if (slot >= 1 && slot <= NBRE_SAVE) {
            positiony = (s16)slot;
            TempsDemo = 0;
            PlaySnd_old(68);
            if (clicks >= 2) {
                positionx2 = 3;
                s_save_mouse_action = 3;
            }
            return true;
        }
    }
    return false;
}

static void lobby_command(void);

static int lobby_visible_servers(void) {
    return coop_config_online_accepted() ? LOBBY_VISIBLE_SERVERS_FULL : LOBBY_VISIBLE_SERVERS_OPTIN;
}

static int lobby_row_top(void) {
    return coop_config_online_accepted() ? LOBBY_ROW_TOP_FULL : LOBBY_ROW_TOP_OPTIN;
}

static lobby_server_t* lobby_selected_server(void) {
    int i = lobby_choice - LOBBY_FIRST_SERVER;
    return i >= 0 && i < lobby_count ? lobby_rows + i : NULL;
}

static int lobby_footer_row(void) {
    return LOBBY_FIRST_SERVER + lobby_count;
}

static bool lobby_text_input_focused(void) {
    if (lobby_screen == LOBBY_SCREEN_JOIN && lobby_choice == LOBBY_ADDRESS) return true;
    if (lobby_screen == LOBBY_SCREEN_PASSWORD && lobby_pw_row == PW_ROW_INPUT) return true;
    if (lobby_screen == LOBBY_SCREEN_HOST &&
        ((lobby_host_row == HOST_ROW_NAME && lobby_host_online) ||
         lobby_host_row == HOST_ROW_PASSWORD)) return true;
    return false;
}

static void lobby_scroll_into_view(void) {
    int vis = lobby_visible_servers();
    int i = lobby_choice - LOBBY_FIRST_SERVER;
    if (i >= 0 && i < lobby_count) {
        lobby_scroll = MAX(i - vis + 1, MIN(lobby_scroll, i));
    }
    lobby_scroll = MIN(lobby_scroll, MAX(0, lobby_count - vis));
}

static bool lobby_contains_ci(const char* haystack, const char* needle) {
    if (!needle || !needle[0]) return true;
    if (!haystack || !haystack[0]) return false;
    for (const char* h = haystack; *h; ++h) {
        const char* p = h;
        const char* q = needle;
        while (*p && *q) {
            char a = *p >= 'A' && *p <= 'Z' ? (char)(*p - 'A' + 'a') : *p;
            char b = *q >= 'A' && *q <= 'Z' ? (char)(*q - 'A' + 'a') : *q;
            if (a != b) break;
            ++p;
            ++q;
        }
        if (*q == '\0') return true;
    }
    return false;
}

static void lobby_add_row(const char* address, const char* label, const char* meta,
                          bool pinned, bool local, bool online, bool has_password) {
    if (lobby_count >= LOBBY_SERVER_LIMIT) return;
    if (lobby_screen == LOBBY_SCREEN_JOIN && lobby_address[0] != '\0') {
        if (!lobby_contains_ci(address, lobby_address) &&
            !lobby_contains_ci(label, lobby_address) &&
            !lobby_contains_ci(meta, lobby_address)) {
            return;
        }
    }
    if (!online) {
        for (int i = 0; i < lobby_count; ++i) {
            if (!lobby_rows[i].online && lobby_servers_equal(lobby_rows[i].address, address)) {
                lobby_rows[i].pinned |= pinned;
                lobby_rows[i].local |= local;
                return;
            }
        }
    }
    lobby_server_t* row = lobby_rows + lobby_count++;
    memset(row, 0, sizeof(*row));
    snprintf(row->address, sizeof(row->address), "%s", address);
    snprintf(row->label, sizeof(row->label), "%s", label ? label : address);
    if (meta) snprintf(row->meta, sizeof(row->meta), "%s", meta);
    row->pinned = pinned;
    row->local = local;
    row->online = online;
    row->has_password = has_password;
}

static void lobby_rebuild_rows(void) {
    const lobby_server_t* current = lobby_selected_server();
    char selected[LOBBY_ENDPOINT_SIZE] = {0};
    bool at_footer = (lobby_choice == lobby_footer_row());
    if (current) snprintf(selected, sizeof(selected), "%s", current->address);
    lobby_count = 0;

    if (coop_config_online_accepted()) {
        size_t n = coop_online_room_count();
        for (size_t i = 0; i < n; ++i) {
            char code[16], name[56], desc[108];
            uint8_t cur = 0u, maxp = 0u;
            if (coop_online_room_info(i, code, sizeof(code), name, sizeof(name),
                                      desc, sizeof(desc), &cur, &maxp)) {
                char meta[32];
                bool has_pw = (strncmp(desc, "PW=1", 4) == 0);
                snprintf(meta, sizeof(meta), "%u/%u", (unsigned)cur, (unsigned)maxp);
                lobby_add_row(code, name[0] ? name : code, meta, false, false, true, has_pw);
            }
        }
    }
    for (int i = 0; i < LOBBY_FAVORITE_LIMIT && lobby_favorites[i][0]; ++i) {
        lobby_add_row(lobby_favorites[i], lobby_favorites[i], NULL, true, false, false, false);
    }
    for (size_t i = 0; i < lobby_lan_count(); ++i) {
        const char* addr = lobby_lan_address(i);
        lobby_add_row(addr, addr, NULL, false, true, false, false);
    }
    for (int i = 0; i < LOBBY_RECENT_LIMIT && lobby_recent[i][0]; ++i) {
        lobby_add_row(lobby_recent[i], lobby_recent[i], NULL, false, false, false, false);
    }

    if (at_footer) {
        lobby_choice = lobby_footer_row();
    } else if (selected[0]) {
        lobby_choice = LOBBY_ACTIONS;
        for (int i = 0; i < lobby_count; ++i) {
            if (strcmp(selected, lobby_rows[i].address) == 0) {
                lobby_choice = LOBBY_FIRST_SERVER + i;
                break;
            }
        }
        if (lobby_choice == LOBBY_ACTIONS) lobby_side = false;
    }
    if (lobby_choice == LOBBY_ENABLE_ONLINE && coop_config_online_accepted()) {
        lobby_choice = (lobby_count > 0) ? LOBBY_FIRST_SERVER : lobby_footer_row();
    }
    lobby_scroll_into_view();
}

static void lobby_focus(int choice, bool side) {
    if (choice == LOBBY_ENABLE_ONLINE && coop_config_online_accepted()) {
        choice = (lobby_choice < LOBBY_ENABLE_ONLINE)
                     ? ((lobby_count > 0) ? LOBBY_FIRST_SERVER : lobby_footer_row())
                     : LOBBY_ACTIONS;
    }
    lobby_choice = choice;
    lobby_side = side;
    lobby_message = NULL;
    lobby_scroll_into_view();
}

static u32 lobby_ticks_ms(void) {
#ifdef _WIN32
    return (u32)GetTickCount();
#else
    return SDL_GetTicks();
#endif
}

static void lobby_set_text_buffer(const char* text) {
    snprintf(lobby_address, sizeof(lobby_address), "%s", text ? text : "");
    lobby_caret = lobby_anchor = strlen(lobby_address);
    lobby_text_left = 0u;
}

static void lobby_host_flush_field(void) {
    if (lobby_host_text_field == 1) {
        snprintf(lobby_host_name, sizeof(lobby_host_name), "%s", lobby_address);
    } else if (lobby_host_text_field == 2) {
        snprintf(lobby_host_password, sizeof(lobby_host_password), "%s", lobby_address);
    }
}

static void lobby_host_focus_row(int new_row) {
    lobby_host_flush_field();
    lobby_host_row = new_row;
    if (new_row == HOST_ROW_NAME && lobby_host_online) {
        lobby_host_text_field = 1;
        lobby_set_text_buffer(lobby_host_name);
    } else if (new_row == HOST_ROW_PASSWORD) {
        lobby_host_text_field = 2;
        lobby_set_text_buffer(lobby_host_password);
    } else {
        lobby_host_text_field = 0;
    }
}

static void lobby_open_host_screen(void) {
    snprintf(lobby_saved_join_addr, sizeof(lobby_saved_join_addr), "%s", lobby_address);
    snprintf(lobby_host_name, sizeof(lobby_host_name), "%s", coop_config_room_name());
    lobby_host_password[0] = '\0';
    lobby_host_text_field = 0;
    lobby_host_online = coop_config_online_accepted();
    lobby_host_public = false;
    lobby_host_row = HOST_ROW_ONLINE;
    lobby_host_side = false;
    lobby_host_optin_checked = coop_config_online_accepted();
    lobby_message = NULL;
    lobby_screen = LOBBY_SCREEN_HOST;
#ifndef _WIN32
    SDL_StartTextInput();
#endif
}

static void lobby_close_host_screen(void) {
    lobby_host_flush_field();
    if (lobby_host_name[0]) coop_config_set_room_name(lobby_host_name);
    lobby_host_text_field = 0;
    lobby_set_text_buffer(lobby_saved_join_addr);
    lobby_screen = LOBBY_SCREEN_TITLE;
    lobby_message = NULL;
#ifndef _WIN32
    SDL_StopTextInput();
#endif
}

static void lobby_open_password_prompt(const char* target, const char* msg) {
    if (lobby_screen == LOBBY_SCREEN_JOIN) {
        snprintf(lobby_pw_saved_join_addr, sizeof(lobby_pw_saved_join_addr), "%s", lobby_address);
    }
    snprintf(lobby_pw_target, sizeof(lobby_pw_target), "%s", target ? target : "");
    lobby_set_text_buffer("");
    lobby_pw_row = PW_ROW_INPUT;
    lobby_pw_side = false;
    lobby_message = msg;
    lobby_screen = LOBBY_SCREEN_PASSWORD;
#ifndef _WIN32
    SDL_StartTextInput();
#endif
}

static void lobby_close_password_prompt(void) {
    coop_set_session_password("");
    lobby_set_text_buffer(lobby_pw_saved_join_addr);
    lobby_screen = LOBBY_SCREEN_JOIN;
    lobby_message = NULL;
}

static void lobby_open_browser(void) {
    lobby_screen = LOBBY_SCREEN_JOIN;
    lobby_scroll = 0;
    lobby_footer_col = coop_config_online_accepted() ? 2 : 2;
    lobby_focus(LOBBY_ADDRESS, false);
    lobby_lan_start_search(lobby_ticks_ms());
    if (coop_config_online_accepted()) {
        coop_online_browser_refresh();
    }
    lobby_rebuild_rows();
#ifndef _WIN32
    SDL_StartTextInput();
#endif
}

static void lobby_close_browser(void) {
    lobby_lan_close();
    coop_online_browser_close();
    lobby_screen = LOBBY_SCREEN_TITLE;
    lobby_message = NULL;
#ifndef _WIN32
    SDL_StopTextInput();
#endif
}

static void lobby_enable_online_and_refresh(void) {
    coop_config_set_online_accepted(true);
    coop_online_browser_refresh();
    lobby_rebuild_rows();
    lobby_message = "/online server list enabled/";
}

static void lobby_disable_online(void) {
    coop_config_set_online_accepted(false);
    lobby_rebuild_rows();
    lobby_message = "/online coop disabled/";
}

static void lobby_step_host_row(int delta) {
    int next = lobby_host_row;
    for (int tries = 0; tries < HOST_ROW_COUNT; ++tries) {
        next = (next + delta + HOST_ROW_COUNT) % HOST_ROW_COUNT;
        if (!lobby_host_online &&
            (next == HOST_ROW_PUBLIC ||
             next == HOST_ROW_NAME ||
             next == HOST_ROW_ACCEPT)) {
            continue;
        }
        if (next == HOST_ROW_ACCEPT && coop_config_online_accepted()) continue;
        break;
    }
    lobby_host_focus_row(next);
    lobby_message = NULL;
}

static bool lobby_click_coords(int x, int y, int clicks) {
    if (lobby_screen == LOBBY_SCREEN_TITLE) {
        if (lobby_credit_hit(x, y)) {
            lobby_open_credit_url();
            return true;
        }
        for (int i = 0; i < LOBBY_ROWS; ++i) {
            const display_item_t* item = lobby_title + i;
            if (x >= item->centered_x_pos - 5 && x <= item->centered_x_pos + item->width + 5 &&
                y >= item->centered_y_pos - 4 && y <= item->ypos + 4) {
                positiony = i;
                lobby_clicked = true;
            }
        }
        return true;
    }

    if (lobby_screen == LOBBY_SCREEN_HOST) {
        if (x >= 18 && x < 303 && y >= 35 && y < 51) {
            lobby_host_focus_row(HOST_ROW_ONLINE);
            lobby_host_online = !lobby_host_online;
            if (!lobby_host_online) lobby_host_public = false;
            PlaySnd_old(68);
            lobby_message = NULL;
        } else if (lobby_host_online && x >= 18 && x < 303 && y >= 51 && y < 68) {
            lobby_host_focus_row(HOST_ROW_PUBLIC);
            lobby_host_public = !lobby_host_public;
            PlaySnd_old(68);
            lobby_message = NULL;
        } else if (lobby_host_online && x >= 18 && x < 186 && y >= 78 && y < 99) {
            lobby_host_focus_row(HOST_ROW_NAME);
            lobby_message = NULL;
        } else if (x >= (lobby_host_online ? 190 : 18) && x < 303 && y >= 78 && y < 99) {
            lobby_host_focus_row(HOST_ROW_PASSWORD);
            lobby_message = NULL;
        } else if (lobby_host_online && !coop_config_online_accepted() &&
                   x >= 18 && x < 303 && y >= 131 && y < 150) {
            lobby_host_focus_row(HOST_ROW_ACCEPT);
            lobby_host_optin_checked = !lobby_host_optin_checked;
            PlaySnd_old(68);
            lobby_message = NULL;
        } else if (y >= 154 && y < 178) {
            lobby_host_focus_row(HOST_ROW_ACTIONS);
            lobby_host_side = (x >= 190);
            lobby_clicked = true;
        }
        return true;
    }

    if (lobby_screen == LOBBY_SCREEN_PASSWORD) {
        if (x >= 18 && x < 303 && y >= 82 && y < 104) {
            lobby_pw_row = PW_ROW_INPUT;
            lobby_message = NULL;
        } else if (y >= 132 && y < 164) {
            lobby_pw_row = PW_ROW_ACTIONS;
            lobby_pw_side = (x >= 175);
            lobby_clicked = true;
        }
        return true;
    }

    if (lobby_screen == LOBBY_SCREEN_OPTIN_JOIN) {
        if (x >= 18 && x < 303 && y >= 112 && y < 138) {
            lobby_optin_row = OPTIN_ROW_ACCEPT;
            lobby_optin_checked = !lobby_optin_checked;
            PlaySnd_old(68);
            lobby_message = NULL;
        } else if (y >= 146 && y < 174) {
            lobby_optin_row = OPTIN_ROW_ACTIONS;
            lobby_optin_side = (x >= 175);
            lobby_clicked = true;
        }
        return true;
    }

    if (lobby_screen == LOBBY_SCREEN_JOIN) {
        int rtop = lobby_row_top();
        int rvis = lobby_visible_servers();
        if (x >= 18 && x < 303 && y >= 32 && y < 50) {
            size_t i = lobby_choice == LOBBY_ADDRESS ? lobby_text_left : 0;
            lobby_focus(LOBBY_ADDRESS, false);
            int pos = 24;
            while (lobby_address[i]) {
                int width = lobby_text_width(lobby_address[i]);
                if (x < pos + (width + 1) / 2) break;
                pos += width;
                i = lobby_char_after(lobby_address, i);
            }
            lobby_caret = lobby_anchor = i;
        } else if (x >= 18 && x < 303 && y >= 52 && y < 72) {
            lobby_focus(LOBBY_ACTIONS, x >= SCREEN_WIDTH / 2);
            lobby_clicked = true;
        } else if (!coop_config_online_accepted() && x >= 18 && x < 303 && y >= 106 && y < 126) {
            lobby_focus(LOBBY_ENABLE_ONLINE, false);
            lobby_clicked = true;
        } else if (x >= 18 && x < 303 && y >= rtop && y < rtop + rvis * LOBBY_ROW_HEIGHT) {
            int i = lobby_scroll + (y - rtop) / LOBBY_ROW_HEIGHT;
            if (i < lobby_count) {
                bool can_pin = !lobby_rows[i].online;
                lobby_focus(LOBBY_FIRST_SERVER + i, can_pin && x >= 267);
                lobby_clicked = lobby_side || clicks >= 2;
            }
        } else if (y >= 166 && y < 190) {
            lobby_focus(lobby_footer_row(), false);
            if (coop_config_online_accepted()) {
                if (x < 102) lobby_footer_col = 0;
                else if (x < 224) lobby_footer_col = 1;
                else lobby_footer_col = 2;
            } else {
                lobby_footer_col = 2;
            }
            lobby_clicked = true;
        }
        return true;
    }

    return true;
}

static void lobby_step_join_vertical(int step) {
    int last = lobby_footer_row();
    int cur = lobby_choice;
    for (int tries = 0; tries <= last + 1; ++tries) {
        cur = (cur + step + (last + 1)) % (last + 1);
        if (cur == LOBBY_ENABLE_ONLINE && coop_config_online_accepted()) continue;
        break;
    }
    lobby_focus(cur, false);
    if (cur == last) lobby_footer_col = 2;
    PlaySnd_old(68);
}

static bool lobby_handle_nav_key(int dir_v, int dir_h, bool repeat, bool down,
                                 bool extend, bool shortcut, int edit_code) {
    if (lobby_screen == LOBBY_SCREEN_HOST) {
        if (dir_v != 0) {
            if (down && !repeat && nb_fade == 0) {
                lobby_step_host_row(dir_v);
                PlaySnd_old(68);
            }
            return true;
        }
        if (dir_h != 0) {
            if (!down) return true;
            if ((lobby_host_row == HOST_ROW_NAME && lobby_host_online) ||
                lobby_host_row == HOST_ROW_PASSWORD) {
                lobby_edit_key_code(dir_h < 0 ? LOBBY_KEY_LEFT : LOBBY_KEY_RIGHT, true, extend, shortcut);
                lobby_message = NULL;
            } else if (!repeat && nb_fade == 0) {
                if (lobby_host_row == HOST_ROW_ONLINE) {
                    lobby_host_online = !lobby_host_online;
                    if (!lobby_host_online) lobby_host_public = false;
                    PlaySnd_old(68);
                } else if (lobby_host_row == HOST_ROW_PUBLIC && lobby_host_online) {
                    lobby_host_public = !lobby_host_public;
                    PlaySnd_old(68);
                } else if (lobby_host_row == HOST_ROW_ACCEPT && lobby_host_online && !coop_config_online_accepted()) {
                    lobby_host_optin_checked = !lobby_host_optin_checked;
                    PlaySnd_old(68);
                } else if (lobby_host_row == HOST_ROW_ACTIONS) {
                    lobby_host_side = (dir_h > 0);
                }
            }
            return true;
        }
        if (edit_code != LOBBY_KEY_NONE && lobby_text_input_focused()) {
            if (lobby_edit_key_code(edit_code, down, extend, shortcut)) {
                lobby_message = NULL;
                return true;
            }
        }
        return false;
    }

    if (lobby_screen == LOBBY_SCREEN_PASSWORD) {
        if (dir_v != 0) {
            if (down && !repeat && nb_fade == 0) {
                lobby_pw_row = (lobby_pw_row + 1) % PW_ROW_COUNT;
                PlaySnd_old(68);
            }
            return true;
        }
        if (dir_h != 0) {
            if (!down) return true;
            if (lobby_pw_row == PW_ROW_INPUT) {
                lobby_edit_key_code(dir_h < 0 ? LOBBY_KEY_LEFT : LOBBY_KEY_RIGHT, true, extend, shortcut);
                lobby_message = NULL;
            } else if (!repeat && nb_fade == 0) {
                lobby_pw_side = (dir_h > 0);
            }
            return true;
        }
        if (edit_code != LOBBY_KEY_NONE && lobby_pw_row == PW_ROW_INPUT) {
            if (lobby_edit_key_code(edit_code, down, extend, shortcut)) {
                lobby_message = NULL;
                return true;
            }
        }
        return false;
    }

    if (lobby_screen == LOBBY_SCREEN_OPTIN_JOIN) {
        if (dir_v != 0) {
            if (down && !repeat && nb_fade == 0) {
                lobby_optin_row = (lobby_optin_row + 1) % OPTIN_ROW_COUNT;
                PlaySnd_old(68);
            }
            return true;
        }
        if (dir_h != 0) {
            if (down && !repeat && nb_fade == 0 && lobby_optin_row == OPTIN_ROW_ACTIONS) {
                lobby_optin_side = (dir_h > 0);
            }
            return true;
        }
        return false;
    }

    if (lobby_screen == LOBBY_SCREEN_JOIN) {
        if (dir_v != 0) {
            if (down && !repeat && nb_fade == 0) {
                lobby_step_join_vertical(dir_v);
            }
            return true;
        }
        if (dir_h != 0) {
            if (!down) return false;
            if (lobby_choice == LOBBY_ADDRESS) {
                lobby_edit_key_code(dir_h < 0 ? LOBBY_KEY_LEFT : LOBBY_KEY_RIGHT, true, extend, shortcut);
                lobby_message = NULL;
            } else if (!repeat && nb_fade == 0) {
                if (lobby_choice == LOBBY_ACTIONS) {
                    lobby_side = (dir_h > 0);
                } else if (lobby_selected_server() && !lobby_selected_server()->online) {
                    lobby_side = (dir_h > 0);
                } else if (lobby_choice == lobby_footer_row() && coop_config_online_accepted()) {
                    lobby_footer_col = (lobby_footer_col + (dir_h > 0 ? 1 : 2)) % 3;
                }
            }
            return true;
        }
        if (edit_code != LOBBY_KEY_NONE && lobby_choice == LOBBY_ADDRESS) {
            if (lobby_edit_key_code(edit_code, down, extend, shortcut)) {
                lobby_message = NULL;
                return true;
            }
        }
        return false;
    }

    return false;
}

#ifdef _WIN32
bool coop_lobby_input(const void* sdl_event) {
    (void)sdl_event;
    return false;
}

bool coop_lobby_win32_input(unsigned int msg, uintptr_t wparam, intptr_t lparam) {
    if (s_save_mouse_active && (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONDBLCLK) && nb_fade == 0) {
        int w = global_app_state.client_width;
        int h = global_app_state.client_height;
        if (w > 0 && h > 0) {
            int cx = (int)(s16)(lparam & 0xFFFF);
            int cy = (int)(s16)((lparam >> 16) & 0xFFFF);
            int x = cx * SCREEN_WIDTH / w;
            int y = cy * SCREEN_HEIGHT / h;
            if (lobby_save_click_coords(x, y, msg == WM_LBUTTONDBLCLK ? 2 : 1)) return true;
        }
    }
    if (pDO_COMMANDE != lobby_command || sortie_options ||
        lobby_screen == LOBBY_SCREEN_CONNECTING || lobby_screen == LOBBY_SCREEN_CREATING) {
        return false;
    }
    if ((msg == WM_LBUTTONDOWN || msg == WM_LBUTTONDBLCLK) && nb_fade == 0) {
        int w = global_app_state.client_width;
        int h = global_app_state.client_height;
        if (w <= 0 || h <= 0) return false;
        int cx = (int)(s16)(lparam & 0xFFFF);
        int cy = (int)(s16)((lparam >> 16) & 0xFFFF);
        int x = cx * SCREEN_WIDTH / w;
        int y = cy * SCREEN_HEIGHT / h;
        return lobby_click_coords(x, y, msg == WM_LBUTTONDBLCLK ? 2 : 1);
    }
    if (lobby_screen == LOBBY_SCREEN_TITLE) return false;
    if (msg == WM_MOUSEWHEEL && lobby_screen == LOBBY_SCREEN_JOIN) {
        s16 wheel = (s16)((wparam >> 16) & 0xFFFF);
        if (wheel != 0) {
            lobby_step_join_vertical(wheel > 0 ? -1 : 1);
            return true;
        }
        return false;
    }
    if (msg == WM_CHAR) {
        unsigned int ch = (unsigned int)wparam;
        if (ch >= 32u && ch < 127u) {
            if (lobby_screen == LOBBY_SCREEN_JOIN) {
                if (lobby_choice == LOBBY_ADDRESS || ch != ' ') {
                    char buf[2] = { (char)ch, '\0' };
                    lobby_focus(LOBBY_ADDRESS, false);
                    lobby_insert_text(buf);
                }
                return true;
            }
            if (lobby_screen == LOBBY_SCREEN_PASSWORD) {
                if (lobby_pw_row == PW_ROW_INPUT || ch != ' ') {
                    char buf[2] = { (char)ch, '\0' };
                    lobby_pw_row = PW_ROW_INPUT;
                    if (strlen(lobby_address) < 32u) lobby_insert_text(buf);
                }
                return true;
            }
            if (lobby_screen == LOBBY_SCREEN_HOST &&
                ((lobby_host_row == HOST_ROW_NAME && lobby_host_online) ||
                 lobby_host_row == HOST_ROW_PASSWORD)) {
                char buf[2] = { (char)ch, '\0' };
                size_t limit = (lobby_host_row == HOST_ROW_PASSWORD) ? 32u : 48u;
                if (strlen(lobby_address) < limit) lobby_insert_text(buf);
                return true;
            }
        }
        return false;
    }
    if (msg != WM_KEYDOWN && msg != WM_KEYUP) return false;
    bool down = (msg == WM_KEYDOWN);
    bool repeat = ((lparam & (1 << 30)) != 0);
    bool extend = (GetKeyState(VK_SHIFT) < 0);
    bool shortcut = (GetKeyState(VK_CONTROL) < 0);
    unsigned int vk = (unsigned int)wparam;
    int dir_v = (vk == VK_UP) ? -1 : (vk == VK_DOWN) ? 1 : 0;
    int dir_h = (vk == VK_LEFT) ? -1 : (vk == VK_RIGHT) ? 1 : 0;
    if (vk == VK_TAB && lobby_screen == LOBBY_SCREEN_JOIN) {
        if (down && !repeat) {
            if (lobby_choice == LOBBY_ADDRESS) lobby_focus(LOBBY_ACTIONS, true);
            else if (lobby_choice == LOBBY_ACTIONS || (lobby_selected_server() && !lobby_selected_server()->online)) {
                lobby_side = !lobby_side;
            }
        }
        return true;
    }
    int code = LOBBY_KEY_NONE;
    switch (vk) {
        case VK_HOME:   code = LOBBY_KEY_HOME; break;
        case VK_END:    code = LOBBY_KEY_END; break;
        case VK_BACK:   code = LOBBY_KEY_BACKSPACE; break;
        case VK_DELETE: code = LOBBY_KEY_DELETE; break;
        case 'A':       code = LOBBY_KEY_A; break;
        case 'C':       code = LOBBY_KEY_C; break;
        case 'X':       code = LOBBY_KEY_X; break;
        case 'V':       code = LOBBY_KEY_V; break;
        case VK_SPACE:  code = LOBBY_KEY_SPACE; break;
        default: break;
    }
    return lobby_handle_nav_key(dir_v, dir_h, repeat, down, extend, shortcut, code);
}
#else
static bool lobby_click(const SDL_MouseButtonEvent* click) {
    if (click->button != SDL_BUTTON_LEFT) return false;
    int w, h;
    SDL_GetWindowSize(global_app_state.sdl.window, &w, &h);
    if (w <= 0 || h <= 0) return false;
    int x = click->x * SCREEN_WIDTH / w, y = click->y * SCREEN_HEIGHT / h;
    return lobby_click_coords(x, y, click->clicks);
}

bool coop_lobby_input(const void* sdl_event) {
    const SDL_Event* event = (const SDL_Event*)sdl_event;
    if (s_save_mouse_active && event->type == SDL_MOUSEBUTTONDOWN &&
        event->button.button == SDL_BUTTON_LEFT && nb_fade == 0) {
        int w, h;
        SDL_GetWindowSize(global_app_state.sdl.window, &w, &h);
        if (w > 0 && h > 0) {
            int x = event->button.x * SCREEN_WIDTH / w;
            int y = event->button.y * SCREEN_HEIGHT / h;
            if (lobby_save_click_coords(x, y, event->button.clicks)) return true;
        }
    }
    if (pDO_COMMANDE != lobby_command || sortie_options ||
        lobby_screen == LOBBY_SCREEN_CONNECTING || lobby_screen == LOBBY_SCREEN_CREATING) {
        return false;
    }
    if (event->type == SDL_MOUSEBUTTONDOWN && nb_fade == 0) return lobby_click(&event->button);
    if (lobby_screen == LOBBY_SCREEN_TITLE) return false;
    if (event->type == SDL_MOUSEWHEEL && event->wheel.y && lobby_screen == LOBBY_SCREEN_JOIN) {
        int delta = event->wheel.y > 0 ? -1 : 1;
        if (event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED) delta = -delta;
        lobby_step_join_vertical(delta);
        return true;
    }
    if (event->type == SDL_TEXTINPUT) {
        if (lobby_screen == LOBBY_SCREEN_JOIN) {
            if (lobby_choice == LOBBY_ADDRESS || strcmp(event->text.text, " ") != 0) {
                lobby_focus(LOBBY_ADDRESS, false);
                lobby_insert_text(event->text.text);
            }
            return true;
        }
        if (lobby_screen == LOBBY_SCREEN_PASSWORD) {
            if (lobby_pw_row == PW_ROW_INPUT || strcmp(event->text.text, " ") != 0) {
                lobby_pw_row = PW_ROW_INPUT;
                if (strlen(lobby_address) < 32u) lobby_insert_text(event->text.text);
            }
            return true;
        }
        if (lobby_screen == LOBBY_SCREEN_HOST &&
            ((lobby_host_row == HOST_ROW_NAME && lobby_host_online) ||
             lobby_host_row == HOST_ROW_PASSWORD)) {
            size_t limit = (lobby_host_row == HOST_ROW_PASSWORD) ? 32u : 48u;
            if (strlen(lobby_address) < limit) lobby_insert_text(event->text.text);
            return true;
        }
        return false;
    }
    if (event->type != SDL_KEYDOWN && event->type != SDL_KEYUP) return false;
    bool down = (event->type == SDL_KEYDOWN);
    bool repeat = event->key.repeat != 0;
    bool extend = (event->key.keysym.mod & KMOD_SHIFT) != 0;
    bool shortcut = (event->key.keysym.mod & (KMOD_CTRL | KMOD_GUI)) != 0;
    SDL_Scancode key = event->key.keysym.scancode;
    int dir_v = (key == SDL_SCANCODE_UP) ? -1 : (key == SDL_SCANCODE_DOWN) ? 1 : 0;
    int dir_h = (key == SDL_SCANCODE_LEFT) ? -1 : (key == SDL_SCANCODE_RIGHT) ? 1 : 0;
    if (key == SDL_SCANCODE_TAB && lobby_screen == LOBBY_SCREEN_JOIN) {
        if (down && !repeat) {
            if (lobby_choice == LOBBY_ADDRESS) lobby_focus(LOBBY_ACTIONS, true);
            else if (lobby_choice == LOBBY_ACTIONS || (lobby_selected_server() && !lobby_selected_server()->online)) {
                lobby_side = !lobby_side;
            }
        }
        return true;
    }
    int code = LOBBY_KEY_NONE;
    switch (key) {
        case SDL_SCANCODE_HOME:      code = LOBBY_KEY_HOME; break;
        case SDL_SCANCODE_END:       code = LOBBY_KEY_END; break;
        case SDL_SCANCODE_BACKSPACE: code = LOBBY_KEY_BACKSPACE; break;
        case SDL_SCANCODE_DELETE:    code = LOBBY_KEY_DELETE; break;
        case SDL_SCANCODE_A:         code = LOBBY_KEY_A; break;
        case SDL_SCANCODE_C:         code = LOBBY_KEY_C; break;
        case SDL_SCANCODE_X:         code = LOBBY_KEY_X; break;
        case SDL_SCANCODE_V:         code = LOBBY_KEY_V; break;
        case SDL_SCANCODE_SPACE:     code = LOBBY_KEY_SPACE; break;
        default: break;
    }
    return lobby_handle_nav_key(dir_v, dir_h, repeat, down, extend, shortcut, code);
}
#endif

static void lobby_init_button(display_item_t* item, const char* label, int x, int y, int size) {
    memset(item, 0, sizeof(*item));
    strcpy(item->text, label);
    item->xpos = x;
    item->ypos = y;
    item->font_size = size;
    INIT_TXT_BOX(item);
}

static void lobby_button(const char* label, int x, int y, bool selected) {
    if (selected) {
        display_item_t item;
        lobby_init_button(&item, label, x, y, 2);
        display_box_text_plasma(&item, 1);
    } else {
        display_text(label, x, y, 2, 0);
    }
}

static void lobby_draw_optin_notice(int box_y) {
    lobby_draw_small_centered(box_y + 4,  "ONLINE CO-OP USES A COMMUNITY RENDEZVOUS/RELAY SERVER", 0x0f);
    lobby_draw_small_centered(box_y + 12, "AND DIRECT P2P; YOUR IP MAY BE VISIBLE TO PLAYERS IN", 0x0f);
    lobby_draw_small_centered(box_y + 20, "THE SAME LOBBY. ONLY JOIN LOBBIES YOU TRUST.", 0x0f);
}

static void lobby_draw(void) {
    DISPLAY_FOND_MENU();

    if (lobby_screen == LOBBY_SCREEN_CREATING) {
        display_text("/creating room/", 160, 67, 1, 0);
        DrawBlackBoxNormal(draw_buffer, 18, 88, 18, 284);
        lobby_draw_text(lobby_target, 24, 102, 272, false);
        lobby_draw_small_centered(120, "PRESS ESC TO CANCEL", 0x0f);
        return;
    }

    if (lobby_screen == LOBBY_SCREEN_CONNECTING) {
        display_text("/connecting/", 160, 67, 1, 0);
        DrawBlackBoxNormal(draw_buffer, 18, 88, 18, 284);
        lobby_draw_text(lobby_target, 24, 102, 272, false);
        lobby_draw_small_centered(120, "PRESS ESC TO CANCEL", 0x0f);
        return;
    }

    if (lobby_screen == LOBBY_SCREEN_HOST) {
        display_text("/host game/", 160, 22, 1, 0);

        /* Two crisp pixel-font checkboxes for LAN vs Online & Private vs Public */
        DrawBlackBoxNormal(draw_buffer, 18, 34, 34, 284);
        if (lobby_host_row == HOST_ROW_ONLINE) PlasmaBox(21, 37, 278, 12, 1);
        lobby_draw_small_text(26, 40,
            lobby_host_online
                ? "[X] ONLINE CO-OP (VIA RELAY/P2P, NO VPN)"
                : "[ ] ONLINE CO-OP (OFF = LAN / DIRECT-IP ONLY)",
            0x0f);

        if (lobby_host_online) {
            if (lobby_host_row == HOST_ROW_PUBLIC) PlasmaBox(21, 52, 278, 12, 1);
            lobby_draw_small_text(26, 55,
                lobby_host_public
                    ? "[X] PUBLIC LOBBY (VISIBLE IN SERVER BROWSER)"
                    : "[ ] PUBLIC LOBBY (OFF = PRIVATE ROOM CODE)",
                0x0f);
        } else {
            lobby_draw_small_text(26, 55,
                "    ENABLE ONLINE CO-OP FOR PUBLIC/PRIVATE",
                0x0f);
        }

        if (lobby_host_online) {
            const char* name_txt = (lobby_host_text_field == 1) ? lobby_address : lobby_host_name;
            const char* pw_txt = (lobby_host_text_field == 2) ? lobby_address : lobby_host_password;
            char pw_mask[48];
            size_t pw_len = strlen(pw_txt);
            if (pw_len >= sizeof(pw_mask)) pw_len = sizeof(pw_mask) - 1u;
            memset(pw_mask, '*', pw_len);
            pw_mask[pw_len] = '\0';

            /* Lobby Name (left) + optional Password (right) */
            DrawBlackBoxNormal(draw_buffer, 18, 70, 9, 56);
            lobby_draw_small_text(21, 72, "LOBBY NAME", 0x0f);
            if (lobby_host_row == HOST_ROW_NAME) PlasmaBox(18, 81, 166, 15, 1);
            DrawBlackBoxNormal(draw_buffer, 18, 80, 18, 166);
            lobby_draw_text(name_txt, 24, 94, 154, lobby_host_row == HOST_ROW_NAME);
            if (!name_txt[0]) display_text("/lobby name/", 101, 94, 2, 0);

            DrawBlackBoxNormal(draw_buffer, 190, 70, 9, 46);
            lobby_draw_small_text(193, 72, "PASSWORD", 0x0f);
            if (lobby_host_row == HOST_ROW_PASSWORD) PlasmaBox(190, 81, 112, 15, 1);
            DrawBlackBoxNormal(draw_buffer, 190, 80, 18, 112);
            lobby_draw_text(pw_mask, 196, 94, 100, lobby_host_row == HOST_ROW_PASSWORD);
            if (!pw_mask[0]) display_text("/optional/", 246, 94, 2, 0);

            /* Disclaimer / status box */
            DrawBlackBoxNormal(draw_buffer, 18, 102, 48, 284);
            if (!coop_config_online_accepted()) {
                lobby_draw_optin_notice(102);
                if (lobby_host_row == HOST_ROW_ACCEPT) PlasmaBox(21, 134, 278, 12, 1);
                lobby_draw_small_text(26, 137,
                    lobby_host_optin_checked
                        ? "[X] I ACCEPT THE ONLINE CO-OP DISCLAIMER"
                        : "[ ] I ACCEPT THE ONLINE CO-OP DISCLAIMER",
                    0x0f);
            } else if (lobby_host_public) {
                lobby_draw_small_centered(114, "PUBLIC LOBBY: VISIBLE IN THE SERVER BROWSER.", 0x0f);
                lobby_draw_small_centered(126, "PLAYERS CAN JOIN VIA BROWSER OR 6-CHAR CODE.", 0x0f);
            } else {
                lobby_draw_small_centered(114, "PRIVATE ONLINE LOBBY.", 0x0f);
                lobby_draw_small_centered(126, "SHARE THE 6-CHAR CODE FROM THE PAUSE MENU.", 0x0f);
            }
        } else {
            const char* pw_txt = (lobby_host_text_field == 2) ? lobby_address : lobby_host_password;
            char pw_mask[48];
            size_t pw_len = strlen(pw_txt);
            if (pw_len >= sizeof(pw_mask)) pw_len = sizeof(pw_mask) - 1u;
            memset(pw_mask, '*', pw_len);
            pw_mask[pw_len] = '\0';

            DrawBlackBoxNormal(draw_buffer, 18, 70, 9, 96);
            lobby_draw_small_text(21, 72, "PASSWORD (OPTIONAL)", 0x0f);
            if (lobby_host_row == HOST_ROW_PASSWORD) PlasmaBox(18, 81, 284, 15, 1);
            DrawBlackBoxNormal(draw_buffer, 18, 80, 18, 284);
            lobby_draw_text(pw_mask, 24, 94, 272, lobby_host_row == HOST_ROW_PASSWORD);
            if (!pw_mask[0]) display_text("/optional/", 160, 94, 2, 0);

            DrawBlackBoxNormal(draw_buffer, 18, 102, 48, 284);
            lobby_draw_small_centered(116, "LOCAL NETWORK / DIRECT-IP ONLY.", 0x0f);
            lobby_draw_small_centered(128, "NO CONNECTION TO ANY ONLINE SERVER.", 0x0f);
        }

        lobby_button("/start hosting/", 102, 168,
                     lobby_host_row == HOST_ROW_ACTIONS && !lobby_host_side);
        lobby_button("/back/", 248, 168,
                     lobby_host_row == HOST_ROW_ACTIONS && lobby_host_side);
        if (lobby_message) display_text(lobby_message, 160, 188, 2, 1);
        return;
    }

    if (lobby_screen == LOBBY_SCREEN_PASSWORD) {
        char pw_mask[48];
        size_t pw_len = strlen(lobby_address);
        if (pw_len >= sizeof(pw_mask)) pw_len = sizeof(pw_mask) - 1u;
        memset(pw_mask, '*', pw_len);
        pw_mask[pw_len] = '\0';

        display_text("/lobby password/", 160, 36, 1, 0);
        DrawBlackBoxNormal(draw_buffer, 18, 56, 20, 284);
        char line[64];
        snprintf(line, sizeof(line), "TARGET: %.40s", lobby_pw_target);
        lobby_draw_small_centered(63, line, 0x0f);

        if (lobby_pw_row == PW_ROW_INPUT) PlasmaBox(18, 85, 284, 15, 1);
        DrawBlackBoxNormal(draw_buffer, 18, 84, 18, 284);
        lobby_draw_text(pw_mask, 24, 98, 272, lobby_pw_row == PW_ROW_INPUT);
        if (!pw_mask[0]) display_text("/enter password/", 160, 98, 2, 0);

        lobby_button("/join/", 106, 148,
                     lobby_pw_row == PW_ROW_ACTIONS && !lobby_pw_side);
        lobby_button("/back/", 238, 148,
                     lobby_pw_row == PW_ROW_ACTIONS && lobby_pw_side);
        if (lobby_message) display_text(lobby_message, 160, 178, 2, 1);
        return;
    }

    if (lobby_screen == LOBBY_SCREEN_OPTIN_JOIN) {
        display_text("/online coop/", 160, 30, 1, 0);
        DrawBlackBoxNormal(draw_buffer, 18, 48, 88, 284);
        lobby_draw_optin_notice(56);
        char line[48];
        snprintf(line, sizeof(line), "JOINING ROOM CODE: %s", lobby_pending_code);
        lobby_draw_small_centered(92, line, 0x0f);
        if (lobby_optin_row == OPTIN_ROW_ACCEPT) PlasmaBox(21, 114, 278, 12, 1);
        lobby_draw_small_text(26, 117,
            lobby_optin_checked
                ? "[X] I ACCEPT THE ONLINE CO-OP DISCLAIMER"
                : "[ ] I ACCEPT THE ONLINE CO-OP DISCLAIMER",
            0x0f);
        lobby_button("/join room/", 106, 162,
                     lobby_optin_row == OPTIN_ROW_ACTIONS && !lobby_optin_side);
        lobby_button("/back/", 238, 162,
                     lobby_optin_row == OPTIN_ROW_ACTIONS && lobby_optin_side);
        if (lobby_message) display_text(lobby_message, 160, 186, 2, 1);
        return;
    }

    if (lobby_screen == LOBBY_SCREEN_JOIN) {
        bool online_ok = coop_config_online_accepted();
        int rtop = lobby_row_top();
        int rvis = lobby_visible_servers();

        display_text("/join game/", 160, 25, 1, 0);
        if (lobby_choice == LOBBY_ADDRESS) PlasmaBox(18, 33, 284, 15, 1);
        DrawBlackBoxNormal(draw_buffer, 18, 32, 18, 284);
        lobby_draw_text(lobby_address, 24, 46, 272, lobby_choice == LOBBY_ADDRESS);
        if (!lobby_address[0]) display_text("/search, room code or ip/", 160, 46, 2, 0);
        lobby_button("/connect/", 88, 66, lobby_choice == LOBBY_ACTIONS && !lobby_side);
        lobby_button("/add server/", 232, 66, lobby_choice == LOBBY_ACTIONS && lobby_side);

        if (!online_ok) {
            DrawBlackBoxNormal(draw_buffer, 18, 74, 51, 284);
            lobby_draw_optin_notice(76);
            lobby_button("/enable online server list/", 160, 120,
                         lobby_choice == LOBBY_ENABLE_ONLINE);
        }

        DrawBlackBoxNormal(draw_buffer, 18, rtop, rvis * LOBBY_ROW_HEIGHT, 284);
        if (!lobby_count) {
            const char* empty_msg =
                online_ok && coop_online_browser_loading() ? "/loading online rooms.../" :
                online_ok && coop_online_browser_error()[0] ? "/could not reach relay/" :
                                                              "/no servers yet/";
            display_text(empty_msg, 160, rtop + (rvis * LOBBY_ROW_HEIGHT) / 2 + 4, 2, 0);
        }
        for (int i = lobby_scroll; i < MIN(lobby_count, lobby_scroll + rvis); ++i) {
            int y = rtop + (i - lobby_scroll) * LOBBY_ROW_HEIGHT;
            bool selected = (lobby_choice == i + LOBBY_FIRST_SERVER);
            const lobby_server_t* row = lobby_rows + i;
            if (selected) {
                bool on_pin = (!row->online && lobby_side);
                PlasmaBox(on_pin ? 271 : 21, y + 3, on_pin ? 27 : 244, 12, 1);
            }
            if (row->online) {
                lobby_draw_text(row->label, 26, y + 14, row->has_password ? 182 : 198, false);
                if (row->has_password) lobby_draw_small_text(212, y + 6, "PW", 0x0f);
                lobby_draw_small_text(228, y + 6, "ONL", 0x0f);
                lobby_draw_small_text(250, y + 6, row->meta, 0x0f);
            } else {
                lobby_draw_text(row->address, 26, y + 14, row->local ? 192 : 235, false);
                if (row->local) {
                    static const u8 monitor[7] = {31, 17, 17, 31, 4, 14};
                    lobby_draw_mark(220, y + 5, monitor, 0x0f);
                    display_text("lan", 229, y + 14, 2, 0);
                }
                static const u8 filled[7] = {4, 4, 31, 14, 14, 10, 17};
                static const u8 outline[7] = {4, 4, 27, 10, 14, 10, 17};
                lobby_draw_mark(282, y + 6, row->pinned ? filled : outline, 0x0f);
            }
        }

        if (online_ok) {
            bool on_footer = (lobby_choice == lobby_footer_row());
            lobby_button("/refresh/", 56, 181, on_footer && lobby_footer_col == 0);
            lobby_button("/disable online/", 164, 181, on_footer && lobby_footer_col == 1);
            lobby_button("/back/", 274, 181, on_footer && lobby_footer_col == 2);
        } else {
            lobby_button("/back/", 267, 181, lobby_choice == lobby_footer_row());
            if (lobby_count > rvis && !lobby_message) {
                char count[24];
                snprintf(count, sizeof(count), "/%d:%d/", lobby_scroll + 1, lobby_count);
                display_text(count, 47, 181, 2, 0);
            }
        }
        if (lobby_message) display_text(lobby_message, online_ok ? 160 : 124, 195, 2, 1);
        return;
    }

    /* Title screen */
    for (int i = 0; i < LOBBY_ROWS; ++i) {
        display_item_t* item = lobby_title + i;
        if (positiony == i) display_box_text_plasma(item, 1);
        else display_text(item->text, item->xpos, item->ypos, item->font_size, item->color);
    }
    lobby_draw_credit();
    if (lobby_message) display_text(lobby_message, 160, 181, 2, 1);
}

static void lobby_begin_online_join(const char* code) {
    if (!coop_start_client_online(code)) {
        snprintf(lobby_err_buf, sizeof(lobby_err_buf), "/%s/",
                 coop_online_error_message()[0] ? coop_online_error_message() : "could not join room");
        lobby_message = lobby_err_buf;
        return;
    }
    snprintf(lobby_target, sizeof(lobby_target), "%s", code);
    lobby_connect_started = lobby_ticks_ms();
    lobby_screen = LOBBY_SCREEN_CONNECTING;
}

static void lobby_join(const char* address) {
    lobby_message = NULL;
    if (!*address) {
        lobby_focus(LOBBY_ADDRESS, false);
        return;
    }
    if (coop_online_is_room_code(address)) {
        if (!coop_config_online_accepted()) {
            snprintf(lobby_pending_code, sizeof(lobby_pending_code), "%s", address);
            lobby_optin_row = OPTIN_ROW_ACCEPT;
            lobby_optin_side = false;
            lobby_optin_checked = false;
            lobby_screen = LOBBY_SCREEN_OPTIN_JOIN;
            return;
        }
        lobby_begin_online_join(address);
        return;
    }
    if (!coop_menu_open(false, address, 0u)) {
        lobby_message = "/could not open address/";
        return;
    }
    snprintf(lobby_target, sizeof(lobby_target), "%s", address);
    lobby_connect_started = lobby_ticks_ms();
    lobby_screen = LOBBY_SCREEN_CONNECTING;
}

static void lobby_pin(const char* address, bool toggle) {
    if (!*address) {
        lobby_focus(LOBBY_ADDRESS, false);
    } else if (coop_online_is_room_code(address)) {
        lobby_message = "/room codes cannot be pinned/";
    } else if (!toggle && lobby_servers_is_favorite(address)) {
        lobby_message = "/already pinned/";
    } else if (lobby_servers_toggle_favorite(address)) {
        lobby_rebuild_rows();
        lobby_message = lobby_servers_is_favorite(address) ? "/server pinned/" : "/server unpinned/";
    } else {
        lobby_message = "/favorites full/";
    }
}

static void lobby_activate_host(void) {
    if (lobby_host_row == HOST_ROW_ONLINE) {
        lobby_host_online = !lobby_host_online;
        if (!lobby_host_online) lobby_host_public = false;
        return;
    }
    if (lobby_host_row == HOST_ROW_PUBLIC) {
        if (lobby_host_online) lobby_host_public = !lobby_host_public;
        return;
    }
    if (lobby_host_row == HOST_ROW_NAME || lobby_host_row == HOST_ROW_PASSWORD) {
        lobby_step_host_row(1);
        return;
    }
    if (lobby_host_row == HOST_ROW_ACCEPT) {
        lobby_host_optin_checked = !lobby_host_optin_checked;
        return;
    }
    /* HOST_ROW_ACTIONS */
    if (lobby_host_side) {
        lobby_close_host_screen();
        return;
    }
    lobby_host_flush_field();
    coop_set_session_password(lobby_host_password);
    if (!lobby_host_online) {
        lobby_close_host_screen();
        if (coop_menu_open(true, NULL, 0u)) {
            menuEtape = 3;
            sortie_options = 1;
        } else {
            lobby_message = "/could not host game/";
        }
        return;
    }
    if (!coop_config_online_accepted()) {
        if (!lobby_host_optin_checked) {
            lobby_host_focus_row(HOST_ROW_ACCEPT);
            lobby_message = "/accept disclaimer first/";
            return;
        }
        coop_config_set_online_accepted(true);
    }
    if (!coop_start_host_online(lobby_host_public, lobby_host_name)) {
        snprintf(lobby_err_buf, sizeof(lobby_err_buf), "/%s/",
                 coop_online_error_message()[0] ? coop_online_error_message() : "could not host online");
        lobby_message = lobby_err_buf;
        return;
    }
    snprintf(lobby_target, sizeof(lobby_target), "%s", coop_config_room_name());
    lobby_connect_started = lobby_ticks_ms();
    lobby_screen = LOBBY_SCREEN_CREATING;
}

static void lobby_activate(void) {
    lobby_message = NULL;

    if (lobby_screen == LOBBY_SCREEN_HOST) {
        lobby_activate_host();
        return;
    }

    if (lobby_screen == LOBBY_SCREEN_OPTIN_JOIN) {
        if (lobby_optin_row == OPTIN_ROW_ACCEPT) {
            lobby_optin_checked = !lobby_optin_checked;
            return;
        }
        if (lobby_optin_side) {
            lobby_screen = LOBBY_SCREEN_JOIN;
            return;
        }
        if (!lobby_optin_checked) {
            lobby_message = "/accept online coop first/";
            return;
        }
        coop_config_set_online_accepted(true);
        lobby_begin_online_join(lobby_pending_code);
        return;
    }

    if (lobby_screen == LOBBY_SCREEN_PASSWORD) {
        if (lobby_pw_row == PW_ROW_ACTIONS && lobby_pw_side) {
            lobby_close_password_prompt();
            return;
        }
        coop_set_session_password(lobby_address);
        char target[LOBBY_ENDPOINT_SIZE];
        snprintf(target, sizeof(target), "%s", lobby_pw_target);
        lobby_set_text_buffer(lobby_pw_saved_join_addr);
        lobby_join(target);
        return;
    }

    if (lobby_screen == LOBBY_SCREEN_JOIN) {
        lobby_server_t* row = lobby_selected_server();
        if (lobby_choice == LOBBY_ENABLE_ONLINE && !coop_config_online_accepted()) {
            lobby_enable_online_and_refresh();
        } else if (lobby_choice == lobby_footer_row()) {
            if (coop_config_online_accepted() && lobby_footer_col == 0) {
                coop_online_browser_refresh();
                lobby_message = "/refreshing.../";
            } else if (coop_config_online_accepted() && lobby_footer_col == 1) {
                lobby_disable_online();
            } else {
                lobby_close_browser();
            }
        } else if (row && !row->online && lobby_side) {
            char address[LOBBY_ENDPOINT_SIZE];
            snprintf(address, sizeof(address), "%s", row->address);
            lobby_pin(address, true);
        } else if (lobby_choice == LOBBY_ACTIONS && lobby_side) {
            lobby_pin(lobby_address, false);
        } else if (row && row->online && row->has_password) {
            lobby_open_password_prompt(row->address, NULL);
        } else {
            coop_set_session_password("");
            lobby_join(row ? row->address : lobby_address);
        }
        return;
    }

    /* Title screen */
    switch (positiony) {
        case LOBBY_HOST:
            lobby_open_host_screen();
            break;
        case LOBBY_JOIN:
            lobby_open_browser();
            break;
        case LOBBY_SETTINGS:
            menuEtape = 4;
            sortie_options = 1;
            break;
        case LOBBY_EXIT:
            MENU_RETURN = 1;
            break;
    }
}

static void lobby_command(void) {
    if (SelectButPressed()) {
        RESET_TOUCHE(SC_ESCAPE);
        if (lobby_screen == LOBBY_SCREEN_CREATING) {
            coop_menu_close();
            lobby_screen = LOBBY_SCREEN_HOST;
            lobby_message = "/cancelled/";
        } else if (lobby_screen == LOBBY_SCREEN_CONNECTING) {
            coop_menu_close();
            lobby_screen = LOBBY_SCREEN_JOIN;
        } else if (lobby_screen == LOBBY_SCREEN_PASSWORD) {
            lobby_close_password_prompt();
        } else if (lobby_screen == LOBBY_SCREEN_OPTIN_JOIN) {
            lobby_screen = LOBBY_SCREEN_JOIN;
        } else if (lobby_screen == LOBBY_SCREEN_HOST) {
            lobby_close_host_screen();
        } else if (lobby_screen == LOBBY_SCREEN_JOIN) {
            lobby_close_browser();
        } else {
            MENU_RETURN = 1;
        }
    } else if (lobby_screen == LOBBY_SCREEN_CREATING) {
        if (coop_online_is_room_ready()) {
            lobby_set_text_buffer(lobby_saved_join_addr);
#ifndef _WIN32
            SDL_StopTextInput();
#endif
            lobby_screen = LOBBY_SCREEN_TITLE;
            menuEtape = 3;
            sortie_options = 1;
        } else if (coop_client_reject_reason() == COOP_WELCOME_BAD_PASSWORD ||
                   coop_client_reject_reason() == COOP_WELCOME_NEED_PASSWORD) {
            uint8_t reason = coop_client_reject_reason();
            coop_menu_close();
            lobby_open_password_prompt(
                lobby_target,
                reason == COOP_WELCOME_BAD_PASSWORD ? "/wrong password/" : "/password required/");
        } else if (coop_online_has_error()) {
            snprintf(lobby_err_buf, sizeof(lobby_err_buf), "/%s/",
                     coop_online_error_message()[0] ? coop_online_error_message() : "could not create room");
            coop_menu_close();
            lobby_screen = LOBBY_SCREEN_HOST;
            lobby_message = lobby_err_buf;
        } else if (lobby_ticks_ms() - lobby_connect_started >= 10000u) {
            coop_menu_close();
            lobby_screen = LOBBY_SCREEN_HOST;
            lobby_message = "/relay did not answer/";
        }
    } else if (lobby_screen == LOBBY_SCREEN_CONNECTING) {
        if (coop_is_connected()) {
            if (!coop_online_is_room_code(lobby_target)) {
                lobby_servers_record(lobby_target);
            }
            lobby_close_browser();
            menuEtape = 3;
            sortie_options = 1;
        } else if (coop_client_reject_reason() == COOP_WELCOME_BAD_PASSWORD ||
                   coop_client_reject_reason() == COOP_WELCOME_NEED_PASSWORD) {
            uint8_t reason = coop_client_reject_reason();
            coop_menu_close();
            lobby_open_password_prompt(
                lobby_target,
                reason == COOP_WELCOME_BAD_PASSWORD ? "/wrong password/" : "/password required/");
        } else if (coop_online_has_error()) {
            snprintf(lobby_err_buf, sizeof(lobby_err_buf), "/%s/",
                     coop_online_error_message()[0] ? coop_online_error_message() : "could not join room");
            coop_menu_close();
            lobby_screen = LOBBY_SCREEN_JOIN;
            lobby_message = lobby_err_buf;
        } else if (lobby_ticks_ms() - lobby_connect_started >= 10000u) {
            coop_menu_close();
            lobby_screen = LOBBY_SCREEN_JOIN;
            lobby_message = "/host did not answer/";
        }
    } else if (lobby_clicked || (button_released && ValidButPressed())) {
        PlaySnd_old(69);
        lobby_activate();
    } else if (lobby_screen == LOBBY_SCREEN_TITLE && button_released && (upjoy() || downjoy())) {
        int step = upjoy() ? -1 : 1;
        positiony = (positiony + step + LOBBY_ROWS) % LOBBY_ROWS;
        PlaySnd_old(68);
    }
    lobby_clicked = false;
    if (lobby_screen != LOBBY_SCREEN_TITLE) button_released = !ValidButPressed();
    else TestButtonReleased();
}

static void lobby_end(void) {
#ifndef _WIN32
    SDL_ShowCursor(SDL_DISABLE);
#endif
    coop_online_browser_close();
    END_GENERAL_SCREEN();
    pDO_COMMANDE = NULL;
}

static void lobby_init(void) {
    const char* labels[LOBBY_ROWS] = { "/host game/", "/join game/", "/settings/", "/exit/" };
    for (int i = 0; i < LOBBY_ROWS; ++i) {
        lobby_init_button(lobby_title + i, labels[i], 160, 35 + 42 * i, 1);
        lobby_title[i].is_fond = 1;
    }
    lobby_servers_load();
    pINIT_AFFICHE_SCREEN = NULL;
    pINIT_SCROLL = NULL;
    pDO_COMMANDE = lobby_command;
    pEND_SCREEN = lobby_end;
    pAFFICHE_SCREEN = lobby_draw;
    positiony = 0;
    option_exit = -1;
    button_released = 0;
    sortie_options = 0;
    lobby_screen = LOBBY_SCREEN_TITLE;
    lobby_message = NULL;
#ifndef _WIN32
    SDL_ShowCursor(SDL_ENABLE);
#endif
}

void coop_draw_save_room_code_banner(void) {
    /* Clickable BACK button top-left */
    DrawBlackBoxNormal(draw_buffer, 4, 2, 11, 34);
    lobby_draw_small_text(11, 5, "BACK", 0x0f);

    if (!coop_is_host() || !coop_online_is_session_online()) return;
    const char* code = coop_online_room_code();
    if (!code || !code[0]) return;
    bool copied = (s_save_code_copied_ms != 0u &&
                   lobby_ticks_ms() - s_save_code_copied_ms < 2000u);
    char line[64];
    if (copied) {
        snprintf(line, sizeof(line), "CODE COPIED TO CLIPBOARD!");
    } else if (coop_config_censor_code()) {
        snprintf(line, sizeof(line), "ROOM CODE: ****** (CLICK TO COPY)");
    } else {
        snprintf(line, sizeof(line), "ROOM CODE: %s (CLICK TO COPY)", code);
    }
    if (copied) PlasmaBox(44, 2, 272, 11, 1);
    else DrawBlackBoxNormal(draw_buffer, 44, 2, 11, 272);
    int w = (int)strlen(line) * 5 - 1;
    lobby_draw_small_text(44 + (272 - w) / 2, 5, line, 0x0f);
}

void coop_lobby_network_frame(void) {
    if (!coop_menu_enabled()) return;
    if (coop_is_active()) {
        coop_pump_idle();
    }
    lobby_lan_update(coop_is_host(), lobby_ticks_ms());
    if (lobby_screen == LOBBY_SCREEN_JOIN) {
        if (coop_config_online_accepted()) {
            coop_online_browser_tick();
        }
        lobby_rebuild_rows();
    }
}
