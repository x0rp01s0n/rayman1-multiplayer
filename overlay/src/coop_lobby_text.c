static char lobby_address[LOBBY_ENDPOINT_SIZE];
static size_t lobby_caret, lobby_anchor, lobby_text_left;

static size_t lobby_char_after(const char* text, size_t i) {
    if (text[i]) {
        do ++i; while (((unsigned char)text[i] & 0xc0) == 0x80);
    }
    return i;
}

static size_t lobby_char_before(const char* text, size_t i) {
    if (i) {
        do --i; while (i && ((unsigned char)text[i] & 0xc0) == 0x80);
    }
    return i;
}

static void lobby_replace_text(size_t start, size_t end, const char* text, size_t size) {
    memmove(lobby_address + start + size, lobby_address + end,
            strlen(lobby_address + end) + 1);
    if (size) memcpy(lobby_address + start, text, size);
    lobby_anchor = lobby_caret = start + size;
}

static void lobby_insert_text(const char* text) {
    char input[LOBBY_ENDPOINT_SIZE];
    size_t start = MIN(lobby_caret, lobby_anchor), end = MAX(lobby_caret, lobby_anchor);
    size_t room = sizeof(lobby_address) - 1 - (strlen(lobby_address) - (end - start));
    size_t used = 0;
    for (size_t i = 0; text[i];) {
        size_t next = lobby_char_after(text, i);
        if ((unsigned char)text[i] >= 32 && text[i] != 127) {
            if (next - i > room - used) break;
            memcpy(input + used, text + i, next - i);
            used += next - i;
        }
        i = next;
    }
    if (used) lobby_replace_text(start, end, input, used);
}

enum {
    LOBBY_KEY_NONE = 0,
    LOBBY_KEY_LEFT,
    LOBBY_KEY_RIGHT,
    LOBBY_KEY_HOME,
    LOBBY_KEY_END,
    LOBBY_KEY_BACKSPACE,
    LOBBY_KEY_DELETE,
    LOBBY_KEY_A,
    LOBBY_KEY_C,
    LOBBY_KEY_X,
    LOBBY_KEY_V,
    LOBBY_KEY_SPACE
};

static bool lobby_clipboard_set(const char* text) {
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

static void lobby_clipboard_paste(void) {
#ifdef _WIN32
    if (!OpenClipboard(NULL)) return;
    HANDLE h = GetClipboardData(CF_TEXT);
    if (h) {
        const char* paste = (const char*)GlobalLock(h);
        if (paste) { lobby_insert_text(paste); GlobalUnlock(h); }
    }
    CloseClipboard();
#else
    char* paste = SDL_GetClipboardText();
    if (paste) lobby_insert_text(paste);
    SDL_free(paste);
#endif
}

static bool lobby_edit_key_code(int code, bool down, bool extend, bool shortcut) {
    size_t start = MIN(lobby_caret, lobby_anchor), end = MAX(lobby_caret, lobby_anchor);
    switch (code) {
        case LOBBY_KEY_LEFT:
            if (down) lobby_caret = !extend && start != end ? start : lobby_char_before(lobby_address, lobby_caret);
            break;
        case LOBBY_KEY_RIGHT:
            if (down) lobby_caret = !extend && start != end ? end : lobby_char_after(lobby_address, lobby_caret);
            break;
        case LOBBY_KEY_HOME:
            if (down) lobby_caret = 0;
            break;
        case LOBBY_KEY_END:
            if (down) lobby_caret = strlen(lobby_address);
            break;
        case LOBBY_KEY_BACKSPACE:
        case LOBBY_KEY_DELETE:
            if (down) {
                if (start == end && code == LOBBY_KEY_BACKSPACE) {
                    start = lobby_char_before(lobby_address, start);
                } else if (start == end) {
                    end = lobby_char_after(lobby_address, end);
                }
                lobby_replace_text(start, end, NULL, 0);
            }
            return true;
        case LOBBY_KEY_A:
            if (!shortcut) return false;
            if (down) {
                lobby_anchor = 0;
                lobby_caret = strlen(lobby_address);
            }
            return true;
        case LOBBY_KEY_C:
        case LOBBY_KEY_X:
            if (!shortcut) return false;
            if (down && start != end) {
                char selected[LOBBY_ENDPOINT_SIZE];
                memcpy(selected, lobby_address + start, end - start);
                selected[end - start] = '\0';
                if (lobby_clipboard_set(selected) && code == LOBBY_KEY_X) {
                    lobby_replace_text(start, end, NULL, 0);
                }
            }
            return true;
        case LOBBY_KEY_V:
            if (!shortcut) return false;
            if (down) lobby_clipboard_paste();
            return true;
        case LOBBY_KEY_SPACE:
            return true; // text event delivers the space, not a menu confirm
        default:
            return false;
    }
    if (down && !extend) lobby_anchor = lobby_caret;
    return true;
}

#ifndef _WIN32
static bool lobby_edit_key(const SDL_KeyboardEvent* key) {
    int code = LOBBY_KEY_NONE;
    switch (key->keysym.scancode) {
        case SDL_SCANCODE_LEFT:      code = LOBBY_KEY_LEFT; break;
        case SDL_SCANCODE_RIGHT:     code = LOBBY_KEY_RIGHT; break;
        case SDL_SCANCODE_HOME:      code = LOBBY_KEY_HOME; break;
        case SDL_SCANCODE_END:       code = LOBBY_KEY_END; break;
        case SDL_SCANCODE_BACKSPACE: code = LOBBY_KEY_BACKSPACE; break;
        case SDL_SCANCODE_DELETE:    code = LOBBY_KEY_DELETE; break;
        case SDL_SCANCODE_A:         code = LOBBY_KEY_A; break;
        case SDL_SCANCODE_C:         code = LOBBY_KEY_C; break;
        case SDL_SCANCODE_X:         code = LOBBY_KEY_X; break;
        case SDL_SCANCODE_V:         code = LOBBY_KEY_V; break;
        case SDL_SCANCODE_SPACE:     code = LOBBY_KEY_SPACE; break;
        default: return false;
    }
    return lobby_edit_key_code(code, key->type == SDL_KEYDOWN,
                               (key->keysym.mod & KMOD_SHIFT) != 0,
                               (key->keysym.mod & (KMOD_CTRL | KMOD_GUI)) != 0);
}
#endif

static char lobby_lower(unsigned char ch) {
    if (ch >= 128) return '?';
    return ch >= 'A' && ch <= 'Z' ? ch + 'a' - 'A' : ch;
}

static int lobby_text_width(unsigned char ch) {
    if (ch == ' ') return 5;
    s32 glyph = deter_num_let(lobby_lower(ch), "");
    if (glyph <= 0 || glyph >= alpha_sprite_count || ch == ']') return 7;
    const sprite_t* sprite = alpha->sprites + glyph;
    return MAX(1, (sprite->sprite_pos & 0xf) + sprite->inner_width - 1);
}

static void lobby_draw_mark(int x, int y, const u8 rows[7], u8 color) {
    for (int row = 0; row < 7; ++row) {
        for (int col = 0; col < 5; ++col) {
            if (rows[row] & (16 >> col)) draw_pixel_to_buffer(draw_buffer, x + col, y + row, color);
        }
    }
}

static void lobby_text_char(unsigned char ch, int x, int y) {
    // the game font doesn't carry every character that can show up in an address
    static const u8 marks[128][7] = {
        ['"'] = {10, 10, 10}, ['$'] = {4, 15, 20, 14, 5, 30, 4},
        ['&'] = {12, 18, 12, 20, 18, 18, 13},
        ['('] = {2, 4, 8, 8, 8, 4, 2}, [')'] = {8, 4, 2, 2, 2, 4, 8},
        ['+'] = {0, 4, 4, 31, 4, 4}, [','] = {0, 0, 0, 0, 0, 4, 8},
        ['-'] = {0, 0, 0, 31}, ['/'] = {1, 1, 2, 4, 8, 16, 16},
        [';'] = {0, 4, 0, 0, 0, 4, 8}, ['<'] = {2, 4, 8, 16, 8, 4, 2},
        ['='] = {0, 0, 31, 0, 31}, ['>'] = {8, 4, 2, 1, 2, 4, 8},
        ['@'] = {14, 17, 23, 21, 23, 16, 14}, ['['] = {14, 8, 8, 8, 8, 8, 14},
        ['\\'] = {16, 16, 8, 4, 2, 1, 1}, [']'] = {14, 2, 2, 2, 2, 2, 14},
        ['_'] = {0, 0, 0, 0, 0, 0, 31}, ['`'] = {8, 4},
        ['{'] = {6, 8, 8, 16, 8, 8, 6}, ['}'] = {12, 2, 2, 1, 2, 2, 12},
    };
    if (ch == ' ') return;
    char glyph[] = { lobby_lower(ch), '\0' };
    if (ch < 128 && ch != ']' && deter_num_let(glyph[0], "") != 0) {
        display_text(glyph, x, y, 2, 0);
    } else if (ch >= 128) {
        display_text("?", x, y, 2, 0);
    } else {
        lobby_draw_mark(x, y - 9, marks[ch], 0x0f);
    }
}

static void lobby_draw_text(const char* text, int x, int y, int width, bool edit) {
    size_t start = MIN(lobby_caret, lobby_anchor), end = MAX(lobby_caret, lobby_anchor);
    size_t left = 0;
    if (edit) {
        left = MIN(lobby_text_left, lobby_caret);
        int used = 0;
        for (size_t i = left; i < lobby_caret; i = lobby_char_after(text, i)) {
            used += lobby_text_width(text[i]);
        }
        while (used >= width) {
            used -= lobby_text_width(text[left]);
            left = lobby_char_after(text, left);
        }
        lobby_text_left = left;
    }
    int right = x + width;
    int caret_x = -1;
    for (size_t i = left; ; i = lobby_char_after(text, i)) {
        if (edit && i == lobby_caret) caret_x = x;
        if (!text[i]) break;
        int advance = lobby_text_width(text[i]);
        if (x + advance >= right) break;
        if (edit && i >= start && i < end) PlasmaBox(x + 2, y - 11, MAX(1, advance - 5), 10, 0);
        lobby_text_char(text[i], x, y);
        x += advance;
    }
    if (caret_x >= 0) draw_vertical_line_to_draw_buffer(caret_x, y - 13, 14, 0x0f);
}
