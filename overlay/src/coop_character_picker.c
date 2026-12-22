/* In-game Escape Pause Menu, Return-to-Map Confirm, Game Over Checkpoint Modal,
   and 2x Animated Select Character Color Picker.
   Unity-included from rayverse.c. */

#include "coop_internal.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    CHARACTER_NONE = 0,
    CHARACTER_ESCAPE = 1,
    CHARACTER_RETURN_TO_MAP = 2,
    CHARACTER_GAME_OVER = 3,
    CHARACTER_PICKER = 4,
    CHARACTER_OPTIONS = 5
} character_modal_t;

enum {
    CHARACTER_LEFT   = 1u << 0,
    CHARACTER_RIGHT  = 1u << 1,
    CHARACTER_UP     = 1u << 2,
    CHARACTER_DOWN   = 1u << 3,
    CHARACTER_ACCEPT = 1u << 4,
    CHARACTER_BACK   = 1u << 5
};

static character_modal_t character_modal = CHARACTER_NONE;
static u8 character_choice = 0u, character_menu_row = 0u;
static unsigned character_keys = 0u, character_mouse_press = 0u;
static bool character_blocks_input = false, character_first = false, character_waiting = false;
static bool character_dim_frame = false;
static rect_t character_color_panel = {0, 0, 0, 0};
static s64 character_preview_started = 0;
static s64 character_copied_at = 0;

static bool character_has_room_code(void) {
    return coop_is_host() && coop_online_is_session_online() &&
           coop_online_room_code()[0] != '\0';
}

static bool character_clipboard_copy(const char* text) {
    if (!text || !text[0]) return false;
#ifdef _WIN32
    if (!OpenClipboard(NULL)) return false;
    EmptyClipboard();
    size_t n = strlen(text) + 1u;
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, n);
    if (!mem) { CloseClipboard(); return false; }
    void* dst = GlobalLock(mem);
    if (dst) { memcpy(dst, text, n); GlobalUnlock(mem); SetClipboardData(CF_TEXT, mem); }
    CloseClipboard();
    return dst != NULL;
#else
    return SDL_SetClipboardText(text) == 0;
#endif
}

static u8 character_escape_resume_row(void) {
    return character_has_room_code() ? 2u : 0u;
}

static bool character_is_menu(character_modal_t modal) {
    return modal == CHARACTER_ESCAPE || modal == CHARACTER_RETURN_TO_MAP ||
           modal == CHARACTER_GAME_OVER;
}

static void character_set_modal(character_modal_t modal) {
#ifndef _WIN32
    if (modal != character_modal) {
        SDL_ShowCursor(character_is_menu(modal) || modal == CHARACTER_PICKER ? SDL_ENABLE : SDL_DISABLE);
    }
#endif
    character_modal = modal;
}

void coop_character_modal_reset(void) {
    character_set_modal(CHARACTER_NONE);
    character_keys = character_mouse_press = 0u;
    character_blocks_input = character_first = character_waiting = false;
    character_dim_frame = false;
}

bool coop_character_picker_visible(void) {
    return character_modal == CHARACTER_PICKER;
}

bool coop_character_is_options_open(void) {
    return character_modal == CHARACTER_OPTIONS;
}

bool coop_character_host_menu_open(void) {
    return coop_is_host() &&
           ((OptionGame && RaymanDansUneMapDuJeu) ||
            character_modal == CHARACTER_ESCAPE || character_modal == CHARACTER_RETURN_TO_MAP ||
            character_modal == CHARACTER_OPTIONS ||
            (character_modal == CHARACTER_PICKER && !character_first));
}

bool coop_character_game_paused(void) {
    if (!coop_is_active()) return false;
    return coop_character_host_menu_open() || coop_is_host_paused() ||
           coop_is_game_over_waiting();
}

bool coop_character_modal_blocks_input(void) {
    if (!coop_is_active()) return false;
    return character_blocks_input || coop_is_host_paused() ||
           coop_is_game_over_waiting();
}

void coop_character_options_return(bool world_map) {
    if (character_modal == CHARACTER_OPTIONS && !GoMenu && !OptionGame) {
        const bool leaving = fin_du_jeu || (!world_map && (new_world || new_level));
        character_keys |= CHARACTER_BACK;
        character_set_modal(leaving ? CHARACTER_NONE : CHARACTER_ESCAPE);
    }
}

static u8 character_menu_rows(bool world_map) {
    (void)world_map;
    if (character_modal == CHARACTER_RETURN_TO_MAP || character_modal == CHARACTER_GAME_OVER) return 2u;
    return character_has_room_code() ? 7u : 5u;
}

static int character_menu_step(void) {
    return (character_modal == CHARACTER_ESCAPE) ? 20 : 22;
}

static int character_menu_first_y(void) {
    if (character_modal == CHARACTER_RETURN_TO_MAP || character_modal == CHARACTER_GAME_OVER) return 102;
    return character_has_room_code() ? 48 : 68;
}

static int character_menu_left(void) {
    if (character_modal == CHARACTER_GAME_OVER) return 37;
    return (character_modal == CHARACTER_ESCAPE) ? 55 : 75;
}

bool coop_character_menu_click(int x, int y) {
    if (character_is_menu(character_modal)) {
        const int step = character_menu_step();
        const int top = character_menu_first_y() - 14;
        const int row = (y - top) / step;
        const int left = character_menu_left();
        if (x >= left && x < SCREEN_WIDTH - left && y >= top &&
            row >= 0 && row < (int)character_menu_rows(dans_la_map_monde != 0)) {
            character_menu_row = (u8)row;
            character_mouse_press = CHARACTER_ACCEPT;
        }
        return true;
    }
    if (character_modal == CHARACTER_PICKER) {
        if (y >= 78 && y < 114 && x >= 64 && x < 94) character_mouse_press = CHARACTER_LEFT;
        else if (y >= 78 && y < 114 && x >= 226 && x < 256) character_mouse_press = CHARACTER_RIGHT;
        else if (y >= 175 && y < 196 && x >= 64 && x < 256) character_mouse_press = CHARACTER_ACCEPT;
        return true;
    }
    return false;
}

static u8 character_step(u8 color, int direction, u8 occupied) {
    for (int i = 0; i < (int)COOP_MAX_PLAYERS; ++i) {
        color = (u8)((color + direction + (int)COOP_MAX_PLAYERS) % (int)COOP_MAX_PLAYERS);
        if ((occupied & (u8)(1u << color)) == 0u) break;
    }
    return color;
}

static void character_open_picker(u8 color, bool first) {
    character_set_modal(CHARACTER_PICKER);
    character_choice = color;
    character_first = first;
    character_waiting = false;
    character_preview_started = get_clock();
}

void coop_character_modal_tick(bool world_map) {
    if (!coop_is_active()) {
        if (character_modal != CHARACTER_NONE) coop_character_modal_reset();
        return;
    }
    const u8 color = coop_local_color();
    const bool game_over = !world_map && coop_is_game_over_waiting();
    if (!game_over && character_modal == CHARACTER_GAME_OVER) coop_character_modal_reset();
    if (ModeDemo || (!game_over && color >= COOP_MAX_PLAYERS)) {
        coop_character_modal_reset();
        return;
    }

    unsigned held = 0u;
    if (TOUCHE(SC_LEFT) || TOUCHE(SC_A))   held |= CHARACTER_LEFT;
    if (TOUCHE(SC_RIGHT) || TOUCHE(SC_D))  held |= CHARACTER_RIGHT;
    if (TOUCHE(SC_UP) || TOUCHE(SC_W))     held |= CHARACTER_UP;
    if (TOUCHE(SC_DOWN) || TOUCHE(SC_S))   held |= CHARACTER_DOWN;
    if (ValidButPressed())                 held |= CHARACTER_ACCEPT;
    if (TOUCHE(SC_ESCAPE))                 held |= CHARACTER_BACK;

    const unsigned press = (held & ~character_keys) | character_mouse_press;
    character_mouse_press = 0u;
    character_keys = held;
    character_blocks_input = (character_modal != CHARACTER_NONE) ||
                             (character_blocks_input && held != 0u);

    if (game_over) {
        if (coop_is_host()) {
            if (character_modal != CHARACTER_GAME_OVER) {
                character_set_modal(CHARACTER_GAME_OVER);
                character_menu_row = 0u;
            } else {
                if (press & (CHARACTER_UP | CHARACTER_DOWN)) character_menu_row ^= 1u;
                if (press & CHARACTER_ACCEPT) {
                    coop_choose_continue(character_menu_row == 0u);
                    character_set_modal(CHARACTER_NONE);
                }
            }
        } else {
            character_set_modal(CHARACTER_NONE);
        }
        character_blocks_input = true;
        return;
    }

    if (nb_fade != 0 || (!world_map && (GoMenu || gele || dead_time != 64 || get_casse_brique_ON()))) {
        if (coop_is_host()) coop_set_host_paused(coop_character_host_menu_open());
        return;
    }

    if (character_modal == CHARACTER_NONE) {
        if (ray.animations && coop_character_picker_should_auto_open()) {
            coop_character_picker_mark_opened();
            character_open_picker(color, true);
        } else if (press & CHARACTER_BACK) {
            character_set_modal(CHARACTER_ESCAPE);
            character_menu_row = character_escape_resume_row();
        }
        character_blocks_input |= (character_modal != CHARACTER_NONE);
        if (coop_is_host()) coop_set_host_paused(coop_character_host_menu_open());
        return;
    }

    if (character_is_menu(character_modal)) {
        const u8 rows = character_menu_rows(world_map);
        if (press & CHARACTER_UP)   character_menu_row = (u8)((character_menu_row + rows - 1u) % rows);
        if (press & CHARACTER_DOWN) character_menu_row = (u8)((character_menu_row + 1u) % rows);
        if (character_modal == CHARACTER_RETURN_TO_MAP) {
            if ((press & CHARACTER_BACK) || ((press & CHARACTER_ACCEPT) && character_menu_row == 0u)) {
                character_set_modal(CHARACTER_ESCAPE);
                character_menu_row = (u8)(character_menu_rows(world_map) - 1u);
            } else if (press & CHARACTER_ACCEPT) {
                character_set_modal(CHARACTER_NONE);
                if (coop_is_host()) {
                    coop_set_host_paused(false);
                    coop_host_return_to_map();
                } else {
                    coop_menu_close();
                    ExitMenu = 1;
                    fin_du_jeu = 1;
                    new_world = 1;
                }
            }
            if (coop_is_host()) coop_set_host_paused(coop_character_host_menu_open());
            return;
        }
        if (press & CHARACTER_BACK) {
            character_set_modal(CHARACTER_NONE);
        } else if (press & CHARACTER_ACCEPT) {
            const u8 base = character_escape_resume_row();
            if (base > 0u && character_menu_row == 0u) {
                if (character_clipboard_copy(coop_online_room_code())) {
                    character_copied_at = get_clock();
                }
            } else if (base > 0u && character_menu_row == 1u) {
                coop_config_set_censor_code(!coop_config_censor_code());
            } else if (character_menu_row == base + 1u) {
                character_open_picker(color, false);
            } else if (character_menu_row == base + 2u) {
                character_set_modal(CHARACTER_OPTIONS);
                GoMenu = world_map ? 2 : 1;
            } else if (character_menu_row == base + 3u) {
                coop_config_set_online_accepted(!coop_config_online_accepted());
            } else if (character_menu_row == base + 4u) {
                if (world_map) {
                    character_set_modal(CHARACTER_NONE);
                    coop_menu_close();
                    PROC_EXIT = 1;
                } else {
                    character_set_modal(CHARACTER_RETURN_TO_MAP);
                    character_menu_row = 0u;
                }
            } else {
                character_set_modal(CHARACTER_NONE);
            }
        }
        if (coop_is_host()) coop_set_host_paused(coop_character_host_menu_open());
        return;
    }

    if (character_modal == CHARACTER_OPTIONS) {
        if (coop_is_host()) coop_set_host_paused(coop_character_host_menu_open());
        return;
    }

    if (character_waiting) {
        if (coop_color_request_pending()) {
            if (coop_is_host()) coop_set_host_paused(coop_character_host_menu_open());
            return;
        }
        character_waiting = false;
        if (coop_local_color() == character_choice) {
            character_set_modal(character_first ? CHARACTER_NONE : CHARACTER_ESCAPE);
            if (coop_is_host()) coop_set_host_paused(coop_character_host_menu_open());
            return;
        }
    }

    const u8 occupied = (u8)(coop_occupied_color_mask() & ~(1u << color));
    if (occupied & (1u << character_choice)) character_choice = color;
    if (press & CHARACTER_LEFT)  character_choice = character_step(character_choice, -1, occupied);
    if (press & CHARACTER_RIGHT) character_choice = character_step(character_choice, 1, occupied);
    if (press & CHARACTER_BACK) {
        if (!character_first) {
            character_set_modal(CHARACTER_ESCAPE);
            if (coop_is_host()) coop_set_host_paused(coop_character_host_menu_open());
            return;
        }
        character_choice = color;
    } else if (!(press & CHARACTER_ACCEPT)) {
        if (coop_is_host()) coop_set_host_paused(coop_character_host_menu_open());
        return;
    }

    coop_request_color(character_choice);
    character_waiting = coop_color_request_pending();
    if (!character_waiting) {
        character_set_modal(character_first ? CHARACTER_NONE : CHARACTER_ESCAPE);
    }
    if (coop_is_host()) coop_set_host_paused(coop_character_host_menu_open());
}

uint8_t coop_character_gray(int shade) {
    int best_distance = INT_MAX;
    u8 best = 0u;
    int shift = use_rgb8_palettes ? 0 : 2;
    for (int i = 1; i < 256; ++i) {
        const rgb_t rgb = current_rvb.colors[i];
        const int r = ((int)rgb.r << shift) - shade;
        const int g = ((int)rgb.g << shift) - shade;
        const int b = ((int)rgb.b << shift) - shade;
        const int distance = r * r + g * g + b * b;
        if (distance < best_distance) {
            best_distance = distance;
            best = (u8)i;
        }
    }
    return best;
}

static void character_arrow(int x, int y, int direction, u8 ink) {
    for (int i = -5; i <= 5; ++i) {
        const int offset = direction * (5 - abs(i));
        u8* pixel = draw_buffer + (y + i) * SCREEN_WIDTH + x + offset;
        pixel[0] = pixel[1] = ink;
    }
}

static void character_draw_panel(s16 x, s16 y, s16 height, s16 width) {
    DrawBlackBorderBox(x, y, height, width, 1);
    character_color_panel = (rect_t){ x, y, width + 1, height + 1 };
}

void coop_character_blit_frame(void* source_ptr, void* palette_ptr,
                               void* target_ptr) {
    image_t* source = (image_t*)source_ptr;
    rgb_palette_t* palette = (rgb_palette_t*)palette_ptr;
    surface_t* target = (surface_t*)target_ptr;
    const bool dim = character_dim_frame && !OptionGame;
    character_dim_frame = false;
    if (!dim) {
        surface_blit_palettized_image(source, palette, NULL, target, NULL);
        return;
    }

    rgb_palette_t gray;
    for (int i = 0; i < 256; ++i) {
        const rgb_t rgb = palette->colors[i];
        const u8 shade = (u8)((rgb.r * 3u + rgb.g * 6u + rgb.b) / 10u);
        gray.colors[i] = (rgb_t){ shade, shade, shade };
    }
    surface_blit_palettized_image(source, &gray, NULL, target, NULL);
    if (character_color_panel.w > 0) {
        surface_blit_palettized_image(source, palette, &character_color_panel,
                                      target, &character_color_panel);
    }
}

void coop_character_modal_draw(bool world_map) {
    if (!coop_is_active()) {
        character_dim_frame = false;
        character_color_panel.w = 0;
        return;
    }
    character_dim_frame = coop_character_game_paused();
    character_color_panel.w = 0;

    if (character_is_menu(character_modal)) {
        const bool game_over = character_modal == CHARACTER_GAME_OVER;
        const bool confirming = character_modal == CHARACTER_RETURN_TO_MAP;
        const bool leave_only = world_map || !coop_is_host();
        const bool has_code = (character_modal == CHARACTER_ESCAPE) && character_has_room_code();
        const char* online_row = coop_config_online_accepted()
                                     ? "/online coop: on/"
                                     : "/online coop: off/";
        const char* censor_row = coop_config_censor_code()
                                     ? "/censor code: on/"
                                     : "/censor code: off/";
        const char* pause_rows_online[7] = {
            "/copy code/",
            censor_row,
            "/resume/",
            "/select character/",
            "/options/",
            online_row,
            leave_only ? "/leave session/" : "/return to map/"
        };
        const char* pause_rows_local[5] = {
            "/resume/",
            "/select character/",
            "/options/",
            online_row,
            leave_only ? "/leave session/" : "/return to map/"
        };
        const char* confirm_rows[2] = {"/cancel/", leave_only ? "/leave/" : "/return/"};
        const char* game_over_rows[2] = {"/yes/", "/return to home screen/"};
        const char* const* rows = game_over ? game_over_rows :
                                  confirming ? confirm_rows :
                                  has_code ? pause_rows_online : pause_rows_local;
        const u8 count = character_menu_rows(world_map);
        const int step = character_menu_step();
        const int first_y = character_menu_first_y();
        const int left = character_menu_left();
        const int panel_y = (character_modal == CHARACTER_ESCAPE)
                                ? (has_code ? 12 : 48)
                                : 61;
        const int panel_h = (first_y - panel_y) + step * count - 6;
        character_draw_panel((s16)left, (s16)panel_y, (s16)panel_h,
                             (s16)(SCREEN_WIDTH - 2 * left));
        if (has_code) {
            bool recently_copied = (character_copied_at != 0 &&
                                    get_seconds_elapsed(character_copied_at, get_clock()) < 2.0f);
            char code_line[40];
            if (recently_copied) {
                snprintf(code_line, sizeof(code_line), "/code copied!/");
            } else if (coop_config_censor_code()) {
                snprintf(code_line, sizeof(code_line), "/code: ******/");
            } else {
                char lower_code[16];
                const char* src = coop_online_room_code();
                size_t k = 0u;
                for (; src[k] != '\0' && k + 1u < sizeof(lower_code); ++k) {
                    char ch = src[k];
                    lower_code[k] = (ch >= 'A' && ch <= 'Z') ? (char)(ch - 'A' + 'a') : ch;
                }
                lower_code[k] = '\0';
                snprintf(code_line, sizeof(code_line), "/code: %s/", lower_code);
            }
            display_text(code_line, 160, 29, 2, recently_copied ? 1 : 0);
        }
        if (confirming) display_text(leave_only ? "/leave session?/" : "/return to map?/", 160, 80, 2, 0);
        if (game_over)  display_text("/load last checkpoint?/", 160, 80, 2, 0);
        for (u8 i = 0u; i < count; ++i) {
            const s16 y = (s16)(first_y + i * step);
            if (i == character_menu_row) character_arrow(left + 11, y - 4, 1, coop_character_gray(220));
            display_text(rows[i], 160, y, 2, 0);
        }
    } else if (!world_map && !coop_is_host() && coop_is_game_over_waiting()) {
        character_draw_panel(37, 162, 22, 246);
        display_text("/host is taking a decision/", 160, 177, 2, 0);
    } else if (coop_character_picker_visible()) {
        static const char* const names[COOP_MAX_PLAYERS] = {
            "classic", "ice", "forest", "silver",
            "sunflower", "ocean", "charcoal", "fire"
        };
        const u32 elapsed = (u32)(1000.0f * get_seconds_elapsed(character_preview_started, get_clock()));
        char label[32];
        snprintf(label, sizeof(label), "/color %u %s/", (unsigned)character_choice + 1u,
                 names[character_choice % COOP_MAX_PLAYERS]);
        character_draw_panel(63, 4, 192, 194);
        display_text("/select character/", 160, 19, 2, 0);
        const u8 panel = coop_character_gray(75);
        for (int y = 27; y < 172; ++y) {
            memset(draw_buffer + y * SCREEN_WIDTH + 83, panel, 154);
        }
        (void)coop_render_character_preview(character_choice, 160, 165, elapsed);
        const u8 occupied = (u8)(coop_occupied_color_mask() & ~(1u << coop_local_color()));
        const u8 ink = coop_character_gray(
            character_waiting || character_step(character_choice, 1, occupied) == character_choice
                ? 95 : 225);
        character_arrow(76, 96, -1, ink);
        character_arrow(244, 96, 1, ink);
        display_text(character_waiting ? "/choosing.../" : label, 160, 188, 2, 0);
    } else if (character_modal == CHARACTER_NONE && !OptionGame && coop_is_host_paused()) {
        character_draw_panel(65, 162, 22, 190);
        display_text("/host paused the game/", 160, 177, 2, 0);
    }
}
