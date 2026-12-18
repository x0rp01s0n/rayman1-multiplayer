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

enum { LOBBY_HOST, LOBBY_JOIN, LOBBY_SETTINGS, LOBBY_EXIT, LOBBY_ROWS };
enum {
    LOBBY_ADDRESS, LOBBY_ACTIONS, LOBBY_FIRST_SERVER,
    LOBBY_VISIBLE_SERVERS = 5, LOBBY_ROW_TOP = 75, LOBBY_ROW_HEIGHT = 18,
    LOBBY_SERVER_LIMIT = LOBBY_RECENT_LIMIT + LOBBY_FAVORITE_LIMIT + COOP_LAN_MAX_HOSTS
};

typedef struct {
    char address[LOBBY_ENDPOINT_SIZE];
    bool pinned, local;
} lobby_server_t;

static display_item_t lobby_title[LOBBY_ROWS];
static lobby_server_t lobby_rows[LOBBY_SERVER_LIMIT];
static int lobby_count, lobby_scroll, lobby_choice;
static char lobby_target[LOBBY_ENDPOINT_SIZE];
static const char* lobby_message;
static u32 lobby_connect_started;
static bool lobby_editing, lobby_connecting, lobby_side, lobby_clicked;

static void lobby_command(void);

static lobby_server_t* lobby_selected_server(void) {
    int i = lobby_choice - LOBBY_FIRST_SERVER;
    return i >= 0 && i < lobby_count ? lobby_rows + i : NULL;
}

static int lobby_back_row(void) {
    return LOBBY_FIRST_SERVER + lobby_count;
}

static void lobby_scroll_into_view(void) {
    int i = lobby_choice - LOBBY_FIRST_SERVER;
    if (i >= 0 && i < lobby_count) {
        lobby_scroll = MAX(i - LOBBY_VISIBLE_SERVERS + 1, MIN(lobby_scroll, i));
    }
    lobby_scroll = MIN(lobby_scroll, MAX(0, lobby_count - LOBBY_VISIBLE_SERVERS));
}

static void lobby_add_row(const char* address, bool pinned, bool local) {
    for (int i = 0; i < lobby_count; ++i) {
        if (lobby_servers_equal(lobby_rows[i].address, address)) {
            lobby_rows[i].pinned |= pinned;
            lobby_rows[i].local |= local;
            return;
        }
    }
    lobby_server_t* row = lobby_rows + lobby_count++;
    strcpy(row->address, address);
    row->pinned = pinned;
    row->local = local;
}

static void lobby_rebuild_rows(void) {
    const lobby_server_t* current = lobby_selected_server();
    char selected[LOBBY_ENDPOINT_SIZE] = {0};
    bool at_back = lobby_choice == lobby_back_row();
    if (current) strcpy(selected, current->address);
    lobby_count = 0;
    for (int i = 0; i < LOBBY_FAVORITE_LIMIT && lobby_favorites[i][0]; ++i) {
        lobby_add_row(lobby_favorites[i], true, false);
    }
    for (size_t i = 0; i < lobby_lan_count(); ++i) lobby_add_row(lobby_lan_address(i), false, true);
    for (int i = 0; i < LOBBY_RECENT_LIMIT && lobby_recent[i][0]; ++i) {
        lobby_add_row(lobby_recent[i], false, false);
    }
    if (at_back) lobby_choice = lobby_back_row();
    if (selected[0]) {
        lobby_choice = LOBBY_ACTIONS;
        for (int i = 0; i < lobby_count; ++i) {
            if (lobby_servers_equal(selected, lobby_rows[i].address)) lobby_choice = LOBBY_FIRST_SERVER + i;
        }
        if (lobby_choice == LOBBY_ACTIONS) lobby_side = false;
    }
    lobby_scroll_into_view();
}

static void lobby_focus(int choice, bool side) {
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

static bool lobby_click_coords(int x, int y, int clicks) {
    if (!lobby_editing && lobby_credit_hit(x, y)) {
        lobby_open_credit_url();
    } else if (!lobby_editing) {
        for (int i = 0; i < LOBBY_ROWS; ++i) {
            const display_item_t* item = lobby_title + i;
            if (x >= item->centered_x_pos - 5 && x <= item->centered_x_pos + item->width + 5 &&
                y >= item->centered_y_pos - 4 && y <= item->ypos + 4) {
                positiony = i;
                lobby_clicked = true;
            }
        }
    } else if (x >= 18 && x < 303 && y >= 32 && y < 50) {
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
    } else if (x >= 18 && x < 303 && y >= LOBBY_ROW_TOP &&
               y < LOBBY_ROW_TOP + LOBBY_VISIBLE_SERVERS * LOBBY_ROW_HEIGHT) {
        int i = lobby_scroll + (y - LOBBY_ROW_TOP) / LOBBY_ROW_HEIGHT;
        if (i < lobby_count) {
            lobby_focus(LOBBY_FIRST_SERVER + i, x >= 267);
            lobby_clicked = lobby_side || clicks >= 2;
        }
    } else if (x >= 245 && y >= 166 && y < 185) {
        lobby_focus(lobby_back_row(), false);
        lobby_clicked = true;
    }
    return true;
}

#ifdef _WIN32
bool coop_lobby_input(const void* sdl_event) {
    (void)sdl_event;
    return false;
}

bool coop_lobby_win32_input(unsigned int msg, uintptr_t wparam, intptr_t lparam) {
    if (pDO_COMMANDE != lobby_command || sortie_options || lobby_connecting) return false;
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
    if (!lobby_editing) return false;
    if (msg == WM_MOUSEWHEEL) {
        s16 wheel = (s16)((wparam >> 16) & 0xFFFF);
        if (wheel != 0) {
            int delta = wheel > 0 ? -1 : 1;
            lobby_focus(MAX(LOBBY_ADDRESS, MIN(lobby_back_row(), lobby_choice + delta)), false);
            return true;
        }
        return false;
    }
    if (msg == WM_CHAR) {
        unsigned int ch = (unsigned int)wparam;
        if (ch >= 32u && ch < 127u) {
            char buf[2] = { (char)ch, '\0' };
            if (lobby_choice == LOBBY_ADDRESS || ch != ' ') {
                lobby_focus(LOBBY_ADDRESS, false);
                lobby_insert_text(buf);
            }
            return true;
        }
        return false;
    }
    if (msg != WM_KEYDOWN && msg != WM_KEYUP) return false;
    bool down = (msg == WM_KEYDOWN);
    bool repeat = ((lparam & (1 << 30)) != 0);
    bool extend = (GetKeyState(VK_SHIFT) < 0);
    bool shortcut = (GetKeyState(VK_CONTROL) < 0);
    unsigned int vk = (unsigned int)wparam;
    bool vertical = (vk == VK_UP || vk == VK_DOWN);
    bool horizontal = (vk == VK_LEFT || vk == VK_RIGHT);
    if (vertical || horizontal) {
        if (!down) return false;
        if (horizontal && lobby_choice == LOBBY_ADDRESS) {
            lobby_edit_key_code(vk == VK_LEFT ? LOBBY_KEY_LEFT : LOBBY_KEY_RIGHT, true, extend, shortcut);
            lobby_message = NULL;
        } else if (!repeat && nb_fade == 0) {
            if (vertical) {
                int count = lobby_back_row() + 1;
                int step = (vk == VK_UP) ? -1 : 1;
                lobby_focus((lobby_choice + step + count) % count, false);
                PlaySnd_old(68);
            } else if (lobby_choice == LOBBY_ACTIONS || lobby_selected_server()) {
                lobby_side = (vk == VK_RIGHT);
            }
        }
        return true;
    }
    if (vk == VK_TAB) {
        if (down && !repeat) {
            if (lobby_choice == LOBBY_ADDRESS) lobby_focus(LOBBY_ACTIONS, true);
            else if (lobby_choice == LOBBY_ACTIONS || lobby_selected_server()) lobby_side = !lobby_side;
        }
        return true;
    }
    if (lobby_choice != LOBBY_ADDRESS) return false;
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
        default: return false;
    }
    if (!lobby_edit_key_code(code, down, extend, shortcut)) return false;
    lobby_message = NULL;
    return true;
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
    if (pDO_COMMANDE != lobby_command || sortie_options || lobby_connecting) return false;
    if (event->type == SDL_MOUSEBUTTONDOWN && nb_fade == 0) return lobby_click(&event->button);
    if (!lobby_editing) return false;
    if (event->type == SDL_MOUSEWHEEL && event->wheel.y) {
        int delta = event->wheel.y > 0 ? -1 : 1;
        if (event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED) delta = -delta;
        lobby_focus(MAX(LOBBY_ADDRESS, MIN(lobby_back_row(), lobby_choice + delta)), false);
        return true;
    }
    if (event->type == SDL_TEXTINPUT) {
        if (lobby_choice == LOBBY_ADDRESS || strcmp(event->text.text, " ")) {
            lobby_focus(LOBBY_ADDRESS, false);
            lobby_insert_text(event->text.text);
        }
        return true;
    }
    if (event->type != SDL_KEYDOWN && event->type != SDL_KEYUP) return false;
    SDL_Scancode key = event->key.keysym.scancode;
    bool vertical = key == SDL_SCANCODE_UP || key == SDL_SCANCODE_DOWN;
    bool horizontal = key == SDL_SCANCODE_LEFT || key == SDL_SCANCODE_RIGHT;
    if (vertical || horizontal) {
        if (event->type == SDL_KEYUP) return false;
        if (horizontal && lobby_choice == LOBBY_ADDRESS) {
            lobby_edit_key(&event->key);
            lobby_message = NULL;
        } else if (!event->key.repeat && nb_fade == 0) {
            if (vertical) {
                int count = lobby_back_row() + 1;
                int step = key == SDL_SCANCODE_UP ? -1 : 1;
                lobby_focus((lobby_choice + step + count) % count, false);
                PlaySnd_old(68);
            } else if (lobby_choice == LOBBY_ACTIONS || lobby_selected_server()) {
                lobby_side = key == SDL_SCANCODE_RIGHT;
            }
        }
        return true;
    }
    if (key == SDL_SCANCODE_TAB) {
        if (event->type == SDL_KEYDOWN && !event->key.repeat) {
            if (lobby_choice == LOBBY_ADDRESS) lobby_focus(LOBBY_ACTIONS, true);
            else if (lobby_choice == LOBBY_ACTIONS || lobby_selected_server()) lobby_side = !lobby_side;
        }
        return true;
    }
    if (lobby_choice != LOBBY_ADDRESS) return false;
    if (!lobby_edit_key(&event->key)) return false;
    lobby_message = NULL;
    return true;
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

static void lobby_draw(void) {
    DISPLAY_FOND_MENU();
    if (lobby_connecting) {
        display_text("/connecting/", 160, 67, 1, 0);
        DrawBlackBoxNormal(draw_buffer, 18, 88, 18, 284);
        lobby_draw_text(lobby_target, 24, 102, 272, false);
    } else if (lobby_editing) {
        display_text("/join game/", 160, 25, 1, 0);
        if (lobby_choice == LOBBY_ADDRESS) PlasmaBox(18, 33, 284, 15, 1);
        DrawBlackBoxNormal(draw_buffer, 18, 32, 18, 284);
        lobby_draw_text(lobby_address, 24, 46, 272, lobby_choice == LOBBY_ADDRESS);
        if (!lobby_address[0]) display_text("/host address/", 160, 46, 2, 0);
        lobby_button("/connect/", 88, 66, lobby_choice == LOBBY_ACTIONS && !lobby_side);
        lobby_button("/add server/", 232, 66, lobby_choice == LOBBY_ACTIONS && lobby_side);

        DrawBlackBoxNormal(draw_buffer, 18, LOBBY_ROW_TOP, LOBBY_VISIBLE_SERVERS * LOBBY_ROW_HEIGHT, 284);
        if (!lobby_count) display_text("/no servers yet/", 160, 124, 2, 0);
        for (int i = lobby_scroll; i < MIN(lobby_count, lobby_scroll + LOBBY_VISIBLE_SERVERS); ++i) {
            int y = LOBBY_ROW_TOP + (i - lobby_scroll) * LOBBY_ROW_HEIGHT;
            bool selected = lobby_choice == i + LOBBY_FIRST_SERVER;
            if (selected) PlasmaBox(lobby_side ? 271 : 21, y + 3, lobby_side ? 27 : 244, 12, 1);
            const lobby_server_t* row = lobby_rows + i;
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
        lobby_button("/back/", 267, 181, lobby_choice == lobby_back_row());
        if (lobby_count > LOBBY_VISIBLE_SERVERS && !lobby_message) {
            char count[24];
            snprintf(count, sizeof(count), "/%d:%d/", lobby_scroll + 1, lobby_count);
            display_text(count, 47, 181, 2, 0);
        }
    } else {
        for (int i = 0; i < LOBBY_ROWS; ++i) {
            display_item_t* item = lobby_title + i;
            if (positiony == i) display_box_text_plasma(item, 1);
            else display_text(item->text, item->xpos, item->ypos, item->font_size, item->color);
        }
        lobby_draw_credit();
    }
    if (lobby_message) display_text(lobby_message, lobby_editing ? 124 : 160, 181, 2, 1);
}

static void lobby_join(const char* address) {
    lobby_message = NULL;
    if (!*address) {
        lobby_focus(LOBBY_ADDRESS, false);
        return;
    }
    if (!coop_menu_open(false, address, 0u)) {
        lobby_message = "/could not open address/";
        return;
    }
    strcpy(lobby_target, address);
    lobby_connect_started = lobby_ticks_ms();
    lobby_connecting = true;
}

static void lobby_pin(const char* address, bool toggle) {
    if (!*address) {
        lobby_focus(LOBBY_ADDRESS, false);
    } else if (!toggle && lobby_servers_is_favorite(address)) {
        lobby_message = "/already pinned/";
    } else if (lobby_servers_toggle_favorite(address)) {
        lobby_rebuild_rows();
        lobby_message = lobby_servers_is_favorite(address) ? "/server pinned/" : "/server unpinned/";
    } else {
        lobby_message = "/favorites full/";
    }
}

static void lobby_close_browser(void) {
    lobby_lan_close();
    lobby_editing = false;
    lobby_message = NULL;
#ifndef _WIN32
    SDL_StopTextInput();
#endif
}

static void lobby_activate(void) {
    lobby_message = NULL;
    if (lobby_editing) {
        lobby_server_t* row = lobby_selected_server();
        if (lobby_choice == lobby_back_row()) lobby_close_browser();
        else if (row && lobby_side) {
            char address[LOBBY_ENDPOINT_SIZE];
            strcpy(address, row->address);
            lobby_pin(address, true);
        } else if (lobby_choice == LOBBY_ACTIONS && lobby_side) lobby_pin(lobby_address, false);
        else lobby_join(row ? row->address : lobby_address);
        return;
    }
    switch (positiony) {
        case LOBBY_HOST:
            if (coop_menu_open(true, NULL, 0u)) {
                menuEtape = 3;
                sortie_options = 1;
            } else {
                lobby_message = "/could not host game/";
            }
            break;
        case LOBBY_JOIN:
            lobby_editing = true;
            lobby_scroll = 0;
            lobby_focus(LOBBY_ADDRESS, false);
            lobby_lan_start_search(lobby_ticks_ms());
            lobby_rebuild_rows();
#ifndef _WIN32
            SDL_StartTextInput();
#endif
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
        if (lobby_connecting) {
            coop_menu_close();
            lobby_connecting = false;
        } else if (lobby_editing) lobby_close_browser();
        else MENU_RETURN = 1;
    } else if (lobby_connecting) {
        if (coop_is_connected()) {
            lobby_servers_record(lobby_target);
            lobby_connecting = false;
            lobby_close_browser();
            menuEtape = 3;
            sortie_options = 1;
        } else if (lobby_ticks_ms() - lobby_connect_started >= 8000u) {
            coop_menu_close();
            lobby_connecting = false;
            lobby_message = "/host did not answer/";
        }
    } else if (lobby_clicked || (button_released && ValidButPressed())) {
        PlaySnd_old(69);
        lobby_activate();
    } else if (!lobby_editing && button_released && (upjoy() || downjoy())) {
        int step = upjoy() ? -1 : 1;
        positiony = (positiony + step + LOBBY_ROWS) % LOBBY_ROWS;
        PlaySnd_old(68);
    }
    lobby_clicked = false;
    if (lobby_editing) button_released = !ValidButPressed();
    else TestButtonReleased();
}

static void lobby_end(void) {
#ifndef _WIN32
    SDL_ShowCursor(SDL_DISABLE);
#endif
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
    lobby_message = NULL;
#ifndef _WIN32
    SDL_ShowCursor(SDL_ENABLE);
#endif
}

void coop_lobby_network_frame(void) {
    if (!coop_menu_enabled()) return;
    lobby_lan_update(coop_is_host(), lobby_ticks_ms());
    if (lobby_editing) lobby_rebuild_rows();
}
