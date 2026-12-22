static bool controls_menu_open;
static bool options_mouse_active;
static int options_clicked_row = -1;
static int options_clicked_music = -1;
static int options_clicked_sound;
static int options_clicked_yes_no = -1;

enum {
    OPTIONS_MUSIC_ROW,
    OPTIONS_SOUND_ROW,
    OPTIONS_CONTROLS_ROW,
    OPTIONS_DISPLAY_ROW,
    OPTIONS_QUIT_ROW,
};

static const char* options_display_label(void) {
#ifdef _WIN32
    bool fullscreen = !(GetWindowLong(global_app_state.win32.window, GWL_STYLE) & WS_OVERLAPPEDWINDOW);
#else
    bool fullscreen = SDL_GetWindowFlags(global_app_state.sdl.window) & SDL_WINDOW_FULLSCREEN;
#endif
    return fullscreen ? "/fullscreen/" : "/windowed/";
}

static const char* options_online_label(void) {
    return coop_config_online_accepted() ? "/online coop: on/" : "/online coop: off/";
}

static void options_toggle_display(void) {
#ifdef _WIN32
    toggle_fullscreen(global_app_state.win32.window);
#else
    toggle_fullscreen(global_app_state.sdl.window);
#endif
}

static s16 options_sound_bar_x(void) {
    return menu_to_display[OPTIONS_SOUND_ROW].xpos +
           calc_largmax_text(menu_to_display[OPTIONS_SOUND_ROW].text, -1, 8, 1, 2) + 16;
}

static void controls_key(s16 x, s16 y, s16 width, const char* label) {
    DrawBlackBorderBox(x, y, 15, width, 1);
    if (label) display_text(label, x + width / 2, y + 12, 2, 1);
}

static void controls_direction(s16 x, s16 y, int dx, int dy, u8 ink) {
    controls_key(x - 9, y - 7, 18, NULL);
    for (int i = -4; i <= 4; ++i) {
        draw_buffer[(y + dy * i) * SCREEN_WIDTH + x + dx * i] = ink;
    }
    for (int i = 1; i <= 3; ++i) {
        int tip_x = x + dx * (4 - i);
        int tip_y = y + dy * (4 - i);
        draw_buffer[(tip_y + dx * i) * SCREEN_WIDTH + tip_x - dy * i] = ink;
        draw_buffer[(tip_y - dx * i) * SCREEN_WIDTH + tip_x + dy * i] = ink;
    }
}

static void options_volume_button(s16 x, s16 y, bool plus) {
    const u8 ink = coop_character_gray(235);
    controls_key(x - 8, y - 7, 16, NULL);
    for (int i = -3; i <= 3; ++i) {
        draw_buffer[y * SCREEN_WIDTH + x + i] = ink;
        if (plus) draw_buffer[(y + i) * SCREEN_WIDTH + x] = ink;
    }
}

static void controls_select(int preset) {
    if (preset != (int)coop_input_get_preset()) {
        coop_input_set_preset((coop_control_preset_t)preset);
        PlaySnd_old(68);
    }
}

static void controls_cycle(int step) {
    controls_select(((int)coop_input_get_preset() + step + 3) % 3);
}

static void controls_draw(void) {
    static const char* const names[] = {"/classic/", "/modern/", "/both/"};
    static const char* const actions[] = {"jump", "fist", "action", "run"};
    static const char* const classic[] = {"/ctrl/", "/alt/", "/x/", "/x/"};
    static const char* const modern[] = {"/h/", "/j/", "/k/", "/l/"};
    static const char* const aliases[] = {"/space/", "/q/", "/e/", "/shift/"};
    const coop_control_preset_t preset = coop_input_get_preset();
    const u8 ink = coop_character_gray(235);

    display_text("/controls/", 160, 24, 1, 1);
    for (int i = 0; i < 3; ++i) {
        s16 x = 70 + 90 * i;
        bool selected = i == (int)preset;
        DrawBlackBorderBox(x - 38, 31, 16, 76, selected ? 0 : 1);
        display_text(names[i], x, 44, 2, selected ? 1 : 5);
    }
    controls_direction(17, 39, -1, 0, ink);
    controls_direction(303, 39, 1, 0, ink);
    DrawBlackBorderBox(9, 52, 126, 145, 1);
    DrawBlackBorderBox(166, 52, 126, 145, 1);
    display_text(names[COOP_CONTROL_CLASSIC], 81, 66, 2, preset == COOP_CONTROL_MODERN ? 5 : 1);
    display_text(names[COOP_CONTROL_MODERN], 238, 66, 2, preset == COOP_CONTROL_CLASSIC ? 5 : 1);

    controls_direction(81, 77, 0, -1, ink);
    controls_direction(61, 93, -1, 0, ink);
    controls_direction(81, 93, 0, 1, ink);
    controls_direction(101, 93, 1, 0, ink);
    controls_key(229, 70, 18, "/w/");
    controls_key(209, 86, 18, "/a/");
    controls_key(229, 86, 18, "/s/");
    controls_key(249, 86, 18, "/d/");

    for (int i = 0; i < 4; ++i) {
        s16 y = 106 + 17 * i;
        controls_key(18, y, 43, classic[i]);
        display_text(actions[i], 81, y + 12, 2, 1);
        controls_key(175, y, 18, modern[i]);
        if (aliases[i]) controls_key(196, y, 46, aliases[i]);
        display_text(actions[i], 248, y + 12, 2, 1);
    }
    DrawBlackBorderBox(110, 181, 18, 100, 1);
    controls_key(120, 183, 30, "/esc/");
    display_text("back", 163, 195, 2, 1);
}

static void controls_command(void) {
    if (SelectButPressed()) {
        RESET_TOUCHE(SC_ESCAPE);
        controls_menu_open = false;
    } else if (button_released) {
        if (ValidButPressed()) {
            controls_menu_open = false;
        } else if (leftjoy() != rightjoy()) {
            controls_cycle(leftjoy() ? -1 : 1);
        }
    }
    TestButtonReleased();
}

bool coop_options_click(int x, int y) {
    if (!options_mouse_active || nb_fade || sortie_options) return false;
    if (msg_box_being_displayed) {
        if (pCOMMANDE_BOX == DO_YESNOBIS) {
            const display_item_t* item = dialog_display_item_ptr;
            const s16 bottom = item->centered_y_pos + item->height;
            if (y >= bottom - 15 && y <= bottom + 3 &&
                x >= item->xpos - 47 && x <= item->xpos + 57) {
                options_clicked_yes_no = x > item->xpos;
            }
        }
        return true;
    }
    if (controls_menu_open) {
        if (y >= 31 && y < 47) {
            for (int i = 0; i < 3; ++i) {
                const int center = 70 + 90 * i;
                if (x >= center - 38 && x < center + 38) controls_select(i);
            }
            if (x >= 8 && x < 26) controls_cycle(-1);
            if (x >= 294 && x < 312) controls_cycle(1);
        } else if (y >= 52 && y < 178) {
            if (x >= 9 && x < 154) controls_select(COOP_CONTROL_CLASSIC);
            if (x >= 166 && x < 311) controls_select(COOP_CONTROL_MODERN);
        } else if (y >= 181 && y < 199 && x >= 110 && x < 210) {
            controls_menu_open = false;
        }
        return true;
    }

    for (int i = first_option; i <= option_exit; ++i) {
        const display_item_t* item = menu_to_display + i;
        if (y < item->ypos - 17 || y > item->ypos + 4) continue;
        if (i == OPTIONS_SOUND_ROW) {
            const int bar = options_sound_bar_x();
            if (x < bar - 20 || x > bar + 20 * ecart_barre + 20) continue;
            options_clicked_sound = x < bar + 10 * ecart_barre ? -1 : 1;
        } else if (i == OPTIONS_MUSIC_ROW) {
            if (x < basex || x > SCREEN_WIDTH - basex) continue;
            const int on = item->xpos + calc_largmax_text(item->text, -1, 8, 1, 2) + 16;
            const int off = on + calc_largmax_text("on", -1, 8, 1, 2) + 16;
            options_clicked_music = x < on - 4 ? -1 : x < off - 4 ? 1 : 0;
        } else if (x < item->centered_x_pos - 10 || x > item->centered_x_pos + item->width + 10) {
            continue;
        }
        options_clicked_row = i;
        break;
    }
    return true;
}
