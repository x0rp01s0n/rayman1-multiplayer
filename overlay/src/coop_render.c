/* Clean Remote/Local Player, Fist, Grapple Tether, Bubble & HUD Renderer for Rayman 1 Co-op.
   Unity-included from rayverse.c after vanilla engine modules. */

#include "coop_internal.h"

#include <stdlib.h>
#include <string.h>

typedef struct coop_render_rect_t {
    int32_t x;
    int32_t y;
    uint16_t width;
    uint16_t height;
} coop_render_rect_t;

typedef enum coop_tint_t {
    COOP_TINT_NORMAL = 0,
    COOP_TINT_TURQUOISE = 1,
    COOP_TINT_NEUTRAL = 2,
} coop_tint_t;

enum {
    COOP_SCARF_COLOR_FIRST = 9,
    COOP_TUNIC_COLOR_FIRST = 54,
    COOP_CLOTHING_SHADES = 6,
    COOP_MARKER_WIDTH = 5,
    COOP_MARKER_HEIGHT = 7,
    COOP_MARKER_LANE_X = 6,
    COOP_MARKER_LANE_Y = 9,
    COOP_MARKER_DRAW_WIDTH = COOP_MARKER_WIDTH + 1,
    COOP_MARKER_DRAW_HEIGHT = COOP_MARKER_HEIGHT + 1,
};

enum {
    BUBBLE_FILM = 0,
    BUBBLE_EDGE = 1,
    BUBBLE_PEARL = 2,
    BUBBLE_LILAC = 3,
    BUBBLE_GLINT = 4,
    BUBBLE_PAINT_COUNT = 5,
};

static const u8 s_digit_glyphs[COOP_MAX_PLAYERS][COOP_MARKER_HEIGHT] = {
    {0x04u, 0x0Cu, 0x04u, 0x04u, 0x04u, 0x04u, 0x0Eu}, /* 1 */
    {0x0Eu, 0x11u, 0x01u, 0x06u, 0x08u, 0x10u, 0x1Fu}, /* 2 */
    {0x1Eu, 0x01u, 0x01u, 0x0Eu, 0x01u, 0x01u, 0x1Eu}, /* 3 */
    {0x06u, 0x0Au, 0x12u, 0x12u, 0x1Fu, 0x02u, 0x02u}, /* 4 */
    {0x1Fu, 0x10u, 0x10u, 0x1Eu, 0x01u, 0x01u, 0x1Eu}, /* 5 */
    {0x0Eu, 0x10u, 0x10u, 0x1Eu, 0x11u, 0x11u, 0x0Eu}, /* 6 */
    {0x1Fu, 0x01u, 0x02u, 0x04u, 0x08u, 0x08u, 0x08u}, /* 7 */
    {0x0Eu, 0x11u, 0x11u, 0x0Eu, 0x11u, 0x11u, 0x0Eu}, /* 8 */
};

static rgb_palette_t s_level_palette;
static bool s_level_palette_valid = false;
static u8 s_captured_pal_id = 0xFFu;

static u8 s_body_remaps[COOP_MAX_PLAYERS][256];
static u8 s_scarf_remaps[COOP_MAX_PLAYERS][256];
static u8 s_orange_scarf_alt[256];
static u8 s_ghost_plat_remap[256];
static u8 s_ghost_tint_remaps[COOP_MAX_PLAYERS][256];
static u8 s_shadow_tint_remaps[COOP_MAX_PLAYERS][256];
static u32 s_remap_signature = 0u;
static bool s_remap_valid = false;

static u8 s_bubble_paint[BUBBLE_PAINT_COUNT][256];
static u32 s_bubble_signature = 0u;
static bool s_bubble_valid = false;

static u32 coop_palette_signature(const rgb_palette_t* pal) {
    const u8* bytes = (const u8*)pal->colors;
    u32 sig = UINT32_C(2166136261);
    for (u32 i = 0u; i < (u32)sizeof(pal->colors); ++i) {
        sig ^= bytes[i];
        sig *= UINT32_C(16777619);
    }
    return sig;
}

static void coop_color_to_rgb8(rgb_t c, int* out_r, int* out_g, int* out_b) {
    if (use_rgb8_palettes) {
        *out_r = (int)c.r;
        *out_g = (int)c.g;
        *out_b = (int)c.b;
    } else {
        *out_r = (int)c.r << 2;
        *out_g = (int)c.g << 2;
        *out_b = (int)c.b << 2;
    }
}

static void coop_find_palette_color(const rgb_palette_t* palette,
                                    int target_r, int target_g, int target_b,
                                    coop_tint_t tint, u8* result) {
    s32 best_index = *result;
    s32 best_dist = INT32_MAX;
    const s32 limit = (tint == COOP_TINT_TURQUOISE) ? 256 : 160;

    for (s32 idx = 1; idx < limit; ++idx) {
        int cr, cg, cb;
        coop_color_to_rgb8(palette->colors[idx], &cr, &cg, &cb);
        const int low = MIN(cg, cb);
        const int high = MAX(cg, cb);
        if (tint == COOP_TINT_TURQUOISE && (cr >= low || low * 4 < high * 3)) {
            continue;
        }
        if (tint == COOP_TINT_NEUTRAL && MAX(cr, high) - MIN(cr, low) > 20) {
            continue;
        }
        s32 dr = cr - target_r;
        s32 dg = cg - target_g;
        s32 db = cb - target_b;
        s32 dist = dr * dr + dg * dg + db * db;
        if (dist < best_dist) {
            best_dist = dist;
            best_index = idx;
        }
    }
    *result = (u8)best_index;
}

void coop_render_capture_level_palette(void) {
    u8 pid = current_pal_id < LEN(rvb) ? current_pal_id : 0u;
    s_level_palette = rvb[pid];
    s_captured_pal_id = pid;
    s_level_palette_valid = true;
    s_remap_valid = false;
    s_bubble_valid = false;
}

static const rgb_palette_t* coop_player_palette_source(void) {
    if (RaymanDansUneMapDuJeu) {
        u8 pid = current_pal_id < LEN(rvb) ? current_pal_id : 0u;
        if (!s_level_palette_valid || (pid != s_captured_pal_id && fade == 65)) {
            s_level_palette = rvb[pid];
            s_captured_pal_id = pid;
            s_level_palette_valid = true;
        }
        return &s_level_palette;
    }
    return &current_rvb;
}

/* Player tunic hues: index 0 is vanilla Rayman's purple, 1..7 the selectable colours */
static const u8 s_player_hues[COOP_MAX_PLAYERS][3] = {
    {150u,  70u, 200u}, /* 0: Purple (vanilla) */
    {126u, 224u, 205u}, /* 1: Turquoise / Cyan */
    { 36u, 138u,  39u}, /* 2: Emerald Green */
    {176u, 180u, 185u}, /* 3: Silver / White */
    {230u, 205u,  45u}, /* 4: Gold / Yellow */
    { 55u,  95u, 230u}, /* 5: Blue */
    { 61u,  61u,  64u}, /* 6: Charcoal / Dark */
    {245u, 112u,   5u}, /* 7: Orange */
};

static void coop_build_player_remap(const rgb_palette_t* palette, u8 color,
                                    u8* body, u8* scarf, u8* scarf_alt) {
    static const coop_tint_t tints[COOP_MAX_PLAYERS - 1u] = {
        COOP_TINT_TURQUOISE,
        COOP_TINT_NORMAL,
        COOP_TINT_NEUTRAL,
        COOP_TINT_NORMAL,
        COOP_TINT_NORMAL,
        COOP_TINT_NEUTRAL,
        COOP_TINT_NORMAL,
    };
    static const rgb_t scarf_shades[COOP_MAX_PLAYERS - 1u][COOP_CLOTHING_SHADES] = {
        {{ 54,116,111}, { 92,171,160}, {145,221,210}, {152,240,234}, {171,248,240}, {199,252,242}},
        {{ 20, 68, 16}, { 20, 88, 16}, { 31,105, 24}, { 44,128, 35}, { 68,151, 53}, {100,168, 80}},
        {{ 84, 76, 72}, {132,120,112}, {176,164,160}, {220,212,208}, {244,236,232}, {252,252,252}},
        {{132, 88,  0}, {172,126,  0}, {228,178,  0}, {252,218,  0}, {252,252,  0}, {252,252,196}},
        {{  8, 36,120}, { 12, 60,156}, { 16, 88,192}, { 20,124,232}, { 28,152,236}, { 44,212,252}},
        {{ 24, 23, 22}, { 64, 56, 52}, { 84, 76, 72}, {108, 96, 92}, {132,120,112}, {152,140,136}},
        {{120, 64,  0}, {175, 76,  0}, {192,132, 16}, {252,164,  0}, {252,164,  0}, {252,196, 63}},
    };

    for (s32 i = 0; i < 256; ++i) {
        body[i] = (u8)i;
    }
    if (color == 0u || color >= COOP_MAX_PLAYERS) {
        memcpy(scarf, body, 256u);
        return;
    }

    const u8* hue = s_player_hues[color];
    const coop_tint_t tint = tints[color - 1u];

    /* Remap all 6 purple tunic shades (palette indices 54..59) */
    for (s32 i = COOP_TUNIC_COLOR_FIRST; i < COOP_TUNIC_COLOR_FIRST + COOP_CLOTHING_SHADES; ++i) {
        int r, g, b;
        coop_color_to_rgb8(palette->colors[i], &r, &g, &b);
        if (b <= 36 || r <= 30 || r <= g + 8 || b <= g + 8) {
            continue;
        }
        const int brightness = (r + g + b) / 3;
        coop_find_palette_color(palette,
            MIN(255, ((int)hue[0] * brightness) / 128),
            MIN(255, ((int)hue[1] * brightness) / 128),
            MIN(255, ((int)hue[2] * brightness) / 128),
            tint, &body[i]);
    }

    /* Remap all 6 red scarf shades (palette indices 9..14) on body/scarf layers only */
    memcpy(scarf, body, 256u);
    for (s32 shade = 0; shade < COOP_CLOTHING_SHADES; ++shade) {
        const rgb_t col = scarf_shades[color - 1u][shade];
        coop_find_palette_color(palette, col.r, col.g, col.b, tint,
                                &scarf[COOP_SCARF_COLOR_FIRST + shade]);
    }
    if (scarf_alt != NULL) {
        memcpy(scarf_alt, scarf, 256u);
        coop_find_palette_color(palette, 168,  4, 0, COOP_TINT_NORMAL, &scarf_alt[11]);
        coop_find_palette_color(palette, 204, 16, 0, COOP_TINT_NORMAL, &scarf_alt[12]);
        coop_find_palette_color(palette, 244, 28, 0, COOP_TINT_NORMAL, &scarf_alt[13]);
    }
}

static void coop_ensure_palette_remap(void) {
    const rgb_palette_t* pal = coop_player_palette_source();
    u32 sig = coop_palette_signature(pal);
    if (s_remap_valid && sig == s_remap_signature) {
        return;
    }
    for (u8 c = 0u; c < COOP_MAX_PLAYERS; ++c) {
        coop_build_player_remap(pal, c, s_body_remaps[c], s_scarf_remaps[c],
                                c == 7u ? s_orange_scarf_alt : NULL);
    }
    /* Desaturated light-grey tint table for teammates' departed start-clouds/platforms */
    s_ghost_plat_remap[0] = 0u;
    for (s32 i = 1; i < 256; ++i) {
        int r, g, b;
        coop_color_to_rgb8(pal->colors[i], &r, &g, &b);
        int lum = (r * 30 + g * 59 + b * 11) / 100;
        int gr = MIN(255, (lum * 7 + 205 * 3) / 10);
        int gg = MIN(255, (lum * 7 + 215 * 3) / 10);
        int gb = MIN(255, (lum * 7 + 230 * 3) / 10);
        s_ghost_plat_remap[i] = (u8)i;
        coop_find_palette_color(pal, gr, gg, gb, COOP_TINT_NEUTRAL, &s_ghost_plat_remap[i]);
    }
    /* Same faded ghost look, tinted in each player's colour (teammate's frying pan) */
    for (u8 c = 0u; c < COOP_MAX_PLAYERS; ++c) {
        const u8* hue = s_player_hues[c];
        s_ghost_tint_remaps[c][0] = 0u;
        for (s32 i = 1; i < 256; ++i) {
            int r, g, b;
            coop_color_to_rgb8(pal->colors[i], &r, &g, &b);
            int lum = (r * 30 + g * 59 + b * 11) / 100;
            int tr = MIN(255, (lum * hue[0]) / 128 + 40);
            int tg = MIN(255, (lum * hue[1]) / 128 + 40);
            int tb = MIN(255, (lum * hue[2]) / 128 + 40);
            s_ghost_tint_remaps[c][i] = (u8)i;
            coop_find_palette_color(pal, (tr * 7 + 215 * 3) / 10, (tg * 7 + 215 * 3) / 10,
                                    (tb * 7 + 215 * 3) / 10, COOP_TINT_NORMAL,
                                    &s_ghost_tint_remaps[c][i]);
            /* Anti-Rayman is near-black: lift its shading into the player's hue so the whole
               teammate shadow reads in their colour, then fade it slightly */
            int lift = 110 + (lum * 145) / 255;
            s_shadow_tint_remaps[c][i] = (u8)i;
            coop_find_palette_color(pal,
                                    ((hue[0] * lift / 255) * 8 + 225 * 2) / 10,
                                    ((hue[1] * lift / 255) * 8 + 225 * 2) / 10,
                                    ((hue[2] * lift / 255) * 8 + 225 * 2) / 10,
                                    COOP_TINT_NORMAL, &s_shadow_tint_remaps[c][i]);
        }
    }
    s_remap_signature = sig;
    s_remap_valid = true;
}

static s32 coop_render_project_x(const obj_t* actor, s32 x) {
    if (actor->type == TYPE_23_RAYMAN) {
        s16 centre = (s16)(actor->screen_x + actor->offset_bx -
                           (actor->flags.flip_x ? 8 : 0));
        s32 factor = (256 * 256) / ((s32)actor->scale + 256);
        return (factor * ((s16)x - centre)) / 256 + centre;
    }
    return get_proj_x(actor->scale, (s16)x);
}

static s32 coop_render_project_y(const obj_t* actor, s32 y) {
    if (actor->type == TYPE_23_RAYMAN) {
        s16 centre = (s16)(actor->screen_y + actor->offset_by);
        s32 factor = (256 * 256) / ((s32)actor->scale + 256);
        return (factor * ((s16)y - centre)) / 256 + centre;
    }
    return get_proj_y(actor->scale, (s16)y);
}

static s32 coop_render_project_dist(const obj_t* actor, s16 dimension) {
    return (actor->type == TYPE_23_RAYMAN)
               ? (s32)dimension
               : get_proj_dist(actor->scale, dimension);
}

static bool coop_render_actor_layer_geometry(
    const obj_t* actor, const anim_layer_t* layer, u16 layer_index,
    const sprite_t* sprite, s32* projected_x, s32* projected_y,
    vec2b_t* projected_size, bool* flipped, u8** image_data) {
    s32 x, y, width, height;
    if (actor == NULL || layer == NULL || sprite == NULL) return false;

    if (actor->flags.flip_x) {
        x = (actor->scale == 256u && layer_index == 5u &&
             actor->anim_index >= 14u && actor->anim_index <= 16u)
                ? -16
                : 0;
        x += actor->offset_bx * 2 - layer->x - sprite->outer_width + actor->screen_x;
    } else {
        x = layer->x + actor->screen_x;
    }
    y = layer->y + actor->screen_y;
    *projected_x = coop_render_project_x(actor, x);
    *projected_y = coop_render_project_y(actor, y);
    width = coop_render_project_dist(actor, sprite->outer_width);
    height = coop_render_project_dist(actor, sprite->outer_height);
    if (width <= 0 || width > UINT8_MAX || height <= 0 || height > UINT8_MAX) {
        return false;
    }
    projected_size->x = (u8)width;
    projected_size->y = (u8)height;
    *flipped = actor->flags.flip_x ^ layer->mirrored;
    *image_data = actor->img_buffer + sprite->offset_in_atlas;
    return true;
}

static bool coop_render_actor_bounds(const obj_t* actor, coop_render_rect_t* bounds) {
    if (actor == NULL || bounds == NULL || actor->animations == NULL ||
        actor->sprites == NULL || actor->anim_count == 0u ||
        actor->anim_index >= actor->anim_count || actor->nb_sprites <= 0) {
        return false;
    }
    const anim_t* anim = actor->animations + actor->anim_index;
    u16 layers_per_frame = anim->layers_per_frame & 0x3FFFu;
    if (anim->layers == NULL || anim->frames == NULL ||
        anim->frames_count == 0u || layers_per_frame == 0u ||
        actor->anim_frame >= anim->frames_count) {
        return false;
    }
    const anim_layer_t* layer = anim->layers + (actor->anim_frame * layers_per_frame);
    int64_t min_x = 0, min_y = 0, max_x = 0, max_y = 0;
    bool have_layer = false;

    for (u16 li = 0u; li < layers_per_frame; ++li, ++layer) {
        if (layer->sprite_index == 0u || (s32)layer->sprite_index >= (s32)actor->nb_sprites) {
            continue;
        }
        const sprite_t* sprite = actor->sprites + layer->sprite_index;
        if (sprite->id == 0u) continue;
        s32 lx;
        if (actor->flags.flip_x) {
            lx = (actor->scale == 256u && li == 5u &&
                  actor->anim_index >= 14u && actor->anim_index <= 16u)
                     ? -16
                     : 0;
            lx += actor->offset_bx * 2 - layer->x - sprite->outer_width + actor->screen_x;
        } else {
            lx = layer->x + actor->screen_x;
        }
        s32 ly = layer->y + actor->screen_y;
        s32 px = coop_render_project_x(actor, lx);
        s32 py = coop_render_project_y(actor, ly);
        s32 pw = coop_render_project_dist(actor, sprite->outer_width);
        s32 ph = coop_render_project_dist(actor, sprite->outer_height);
        if (pw <= 0 || ph <= 0) continue;
        int64_t right = (int64_t)px + pw;
        int64_t bottom = (int64_t)py + ph;
        if (!have_layer) {
            min_x = px; min_y = py; max_x = right; max_y = bottom;
            have_layer = true;
        } else {
            if (px < min_x) min_x = px;
            if (py < min_y) min_y = py;
            if (right > max_x) max_x = right;
            if (bottom > max_y) max_y = bottom;
        }
    }
    if (!have_layer || max_x <= min_x || max_y <= min_y ||
        max_x - min_x > UINT16_MAX || max_y - min_y > UINT16_MAX) {
        return false;
    }
    bounds->x = (int32_t)min_x;
    bounds->y = (int32_t)min_y;
    bounds->width = (uint16_t)(max_x - min_x);
    bounds->height = (uint16_t)(max_y - min_y);
    return true;
}

static bool coop_render_bounds_intersect_viewport(const coop_render_rect_t* bounds) {
    if (bounds == NULL || bounds->width == 0u || bounds->height == 0u) return false;
    s32 xmin = get_sprite_clipping_xmin();
    s32 xmax = get_sprite_clipping_xmax();
    s32 ymin = get_sprite_clipping_ymin();
    s32 ymax = get_sprite_clipping_ymax();
    if (xmax <= xmin || ymax <= ymin) return false;
    int64_t right = (int64_t)bounds->x + (int64_t)bounds->width;
    int64_t bottom = (int64_t)bounds->y + (int64_t)bounds->height;
    return (int64_t)bounds->x < (int64_t)xmax && right > (int64_t)xmin &&
           (int64_t)bounds->y < (int64_t)ymax && bottom > (int64_t)ymin;
}

static bool coop_render_sprite_pixels_remapped(
    bool flipped, bool run_length_transparency, s32 x, s32 y,
    vec2b_t size, u8* draw_buf, u8* image_data,
    const u8* remap, const u8* alt_remap, s32 zoom, bool stipple_translucent) {
    bool drew = false;
    const u8* origin = image_data;
    s32 sprite_width = size.x;

    if (zoom == 1) {
        bool clipped = flipped
                           ? clip_sprite_on_screen_flipped(&x, &y, &size, &image_data)
                           : clip_sprite_on_screen(&x, &y, &size, &image_data);
        if (!clipped) return false;
        sprite_width = saved_sprite_width;
    } else if (x < 0 || y < 0 || x + size.x * zoom > SCREEN_WIDTH ||
               y + size.y * zoom > SCREEN_HEIGHT) {
        return false;
    }
    if (size.x == 0u || size.y == 0u) {
        return false;
    }
    s32 dither_offset = 0;
    if ((alt_remap != NULL || stipple_translucent) && sprite_width > 0) {
        s32 skip = (s32)(image_data - origin);
        dither_offset = skip / sprite_width + skip % sprite_width;
    }

    for (s32 row = 0; row < size.y; ++row) {
        const u8* sprite_pos = image_data + row * sprite_width;
        u8* draw_pos = draw_buf != NULL
                           ? draw_buf + (y + row * zoom) * SCREEN_WIDTH + x
                           : NULL;
        s32 col = 0;
        while (col < size.x) {
            u8 pixel = sprite_pos[col];
            bool opaque = run_length_transparency ? (pixel < 160u) : (pixel != 0u);
            if (opaque) {
                if (draw_pos != NULL &&
                    (!stipple_translucent || (((x + y + dither_offset + row + col) & 1) == 0))) {
                    s32 target_col = flipped ? ((s32)size.x - col - 1) : col;
                    const u8* pal = (alt_remap != NULL && ((dither_offset + row + col) & 1) != 0)
                                        ? alt_remap
                                        : remap;
                    u8 color = pal != NULL ? pal[pixel] : pixel;
                    u8* target = draw_pos + target_col * zoom;
                    target[0] = color;
                    if (zoom == 2) {
                        target[1] = color;
                        target[SCREEN_WIDTH] = color;
                        target[SCREEN_WIDTH + 1] = color;
                    }
                }
                drew = true;
                ++col;
            } else if (run_length_transparency) {
                col += (s32)pixel - 160 + 1;
            } else {
                ++col;
            }
        }
    }
    return drew;
}

static bool coop_render_scarf_sprite(bool is_mounted, u16 sprite) {
    /* Scarf shares red ramp (9..14) with mouth, so only apply scarf remap to body/scarf sprites. */
    if (is_mounted) {
        return (sprite >= 83u && sprite <= 90u) ||
               (sprite >= 131u && sprite <= 135u) ||
               (sprite >= 173u && sprite <= 175u) ||
               sprite == 124u || sprite == 154u || sprite == 166u ||
               sprite == 181u || sprite == 184u || sprite == 200u || sprite == 222u;
    }
    return (sprite >= 1u && sprite <= 8u) ||
           (sprite >= 48u && sprite <= 52u) ||
           (sprite >= 90u && sprite <= 92u) ||
           sprite == 41u || sprite == 71u || sprite == 83u || sprite == 99u ||
           sprite == 118u || sprite == 131u || sprite == 140u;
}

static bool coop_render_actor_layers_ex(obj_t* obj, const u8* remap,
                                        const u8* scarf_remap, const u8* scarf_alt,
                                        bool is_mounted, s32 zoom, bool stipple_translucent) {
    bool drew = false;
    if (obj == NULL || draw_buffer == NULL || obj->animations == NULL ||
        obj->sprites == NULL || obj->img_buffer == NULL ||
        obj->anim_count == 0u || obj->anim_index >= obj->anim_count ||
        obj->nb_sprites <= 0) {
        return false;
    }
    anim_t* anim = obj->animations + obj->anim_index;
    u16 layers_per_frame = anim->layers_per_frame & 0x3FFFu;
    if (anim->layers == NULL || anim->frames == NULL ||
        anim->frames_count == 0u || layers_per_frame == 0u ||
        obj->anim_frame >= anim->frames_count) {
        return false;
    }
    for (u16 li = 0u; li < layers_per_frame; ++li) {
        anim_layer_t* layer = anim->layers + (obj->anim_frame * layers_per_frame) + li;
        if (layer->sprite_index == 0u || (s32)layer->sprite_index >= (s32)obj->nb_sprites) {
            continue;
        }
        sprite_t* sprite = obj->sprites + layer->sprite_index;
        if (sprite->id == 0u) continue;
        s32 proj_x, proj_y;
        vec2b_t proj_size;
        bool is_flipped;
        u8* image_data;
        if (!coop_render_actor_layer_geometry(obj, layer, li, sprite,
                                              &proj_x, &proj_y, &proj_size,
                                              &is_flipped, &image_data)) {
            continue;
        }
        bool is_scarf = (scarf_remap != NULL) &&
                        coop_render_scarf_sprite(is_mounted, layer->sprite_index);
        proj_x = obj->screen_x + (proj_x - obj->screen_x) * zoom;
        proj_y = obj->screen_y + (proj_y - obj->screen_y) * zoom;
        drew |= coop_render_sprite_pixels_remapped(
            is_flipped, GameModeVideo == MODE_NORMAL, proj_x, proj_y,
            proj_size, draw_buffer, image_data,
            is_scarf ? scarf_remap : remap,
            is_scarf ? scarf_alt : NULL, zoom, stipple_translucent);
    }
    return drew;
}

static bool coop_render_actor_layers(obj_t* obj, const u8* remap,
                                     const u8* scarf_remap, const u8* scarf_alt,
                                     bool is_mounted, s32 zoom) {
    return coop_render_actor_layers_ex(obj, remap, scarf_remap, scarf_alt,
                                       is_mounted, zoom, false);
}

static bool coop_render_player_body_zoom(obj_t* obj, u8 color, bool is_mounted, s32 zoom) {
    u8 ci = color % COOP_MAX_PLAYERS;
    if (ci == 0u) {
        return coop_render_actor_layers(obj, NULL, NULL, NULL, is_mounted, zoom);
    }
    coop_ensure_palette_remap();
    return coop_render_actor_layers(obj, s_body_remaps[ci], s_scarf_remaps[ci],
                                    ci == 7u ? s_orange_scarf_alt : NULL, is_mounted, zoom);
}

static bool coop_render_player_body(obj_t* obj, u8 color, bool is_mounted) {
    return coop_render_player_body_zoom(obj, color, is_mounted, 1);
}

bool coop_render_character_preview(uint8_t color, int16_t center_x, int16_t feet_y, uint32_t tick) {
    const obj_t* source = &ray;
    if (dans_la_map_monde && ray.sprites == raylittle.sprites && raytmp.animations != NULL) {
        source = &raytmp;
    } else if (!dans_la_map_monde && RayEvts.tiny &&
               rms.animations != NULL && rms.sprites != NULL && rms.img_buffer != NULL && rms.anim_count > 0u) {
        source = &rms;
    }
    if ((ray_mode == MODE_2_RAY_ON_MS || ray_mode == MODE_4_MORT_DE_RAYMAN_ON_MS) &&
        rms.eta != NULL && rms.animations != NULL && rms.sprites != NULL) {
        source = &rms;
    }
    if (source->animations == NULL || source->eta == NULL || source->eta[1] == NULL) {
        return false;
    }
    obj_t preview = *source;
    preview.type = TYPE_23_RAYMAN;
    preview.scale = 0;
    preview.flags.flip_x = 1;
    preview.anim_index = source->eta[1][3].anim_index;
    if (preview.anim_index >= preview.anim_count) return false;
    u16 frames = preview.animations[preview.anim_index].frames_count;
    if (frames == 0u) return false;
    preview.anim_frame = (u8)((tick / 65u) % frames);
    preview.screen_x = (s16)(center_x - 2 * preview.offset_bx);
    preview.screen_y = (s16)(feet_y - 2 * preview.offset_by);
    coop_ensure_palette_remap();
    return coop_render_player_body_zoom(&preview, color, false, 2);
}

static void coop_put_pixel_screen(s32 x, s32 y, u8 color) {
    if (draw_buffer != NULL && x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT) {
        draw_buffer[y * SCREEN_WIDTH + x] = color;
    }
}

static grp_star_t s_remote_grp_stars[COOP_MAX_PLAYERS][30];
static uint8_t s_remote_star_slot = 0u;
static s16 s_remote_star_idx = 0;
static u32 s_remote_star_rng = 0x51A7C0DEu;

static u8 coop_remote_star_rand(u8 max_inclusive) {
    s_remote_star_rng = s_remote_star_rng * 1664525u + 1013904223u;
    return (u8)((s_remote_star_rng >> 16) % ((u32)max_inclusive + 1u));
}

static void coop_display_remote_etoile(s16 in_x, s16 in_y) {
    static const u8 loc_star_spr[8] = {21, 22, 23, 24, 21, 25, 22, 21};
    if (poing_obj == NULL || poing_obj->sprites == NULL || poing_obj->img_buffer == NULL ||
        draw_buffer == NULL || s_remote_star_slot >= COOP_MAX_PLAYERS || s_remote_star_idx >= 30) {
        return;
    }
    grp_star_t* star = &s_remote_grp_stars[s_remote_star_slot][s_remote_star_idx++];
    star->timer++;
    if (star->timer > star->length) {
        u8 rand_res = coop_remote_star_rand(7u);
        star->timer = 0;
        star->length = coop_remote_star_rand(5u);
        star->dist = rand_res;
        star->sprite_table_index = rand_res;
    }
    s16 draw_x = (s16)(star->dist + (in_x - xmap) - 8);
    s16 draw_y = (s16)(star->dist + (in_y - ymap));
    if (draw_x > 0 && SCREEN_WIDTH - draw_x > 0 && draw_y > 0 && SCREEN_HEIGHT - draw_y > 0) {
        sprite_t* sprite = poing_obj->sprites + loc_star_spr[star->sprite_table_index & 7u];
        vec2b_t proj_size = {(u8)sprite->outer_width, (u8)sprite->outer_height};
        DrawSpriteNormalEtX(draw_x, sprite->color >> 4, draw_y, proj_size, draw_buffer,
                            poing_obj->img_buffer + sprite->offset_in_atlas);
    }
}

static void coop_render_remote_grp_stars(uint8_t slot, obj_t* rep,
                                         s16 ring_wx, s16 ring_wy, const obj_t* ring) {
    if (slot >= COOP_MAX_PLAYERS || rep == NULL || ring == NULL ||
        poing_obj == NULL || poing_obj->sprites == NULL || poing_obj->img_buffer == NULL) {
        return;
    }
    s16 sx = 0, sy = 0, sw = 0, sh = 0;
    s16 origin_x, origin_y;
    if (GET_SPRITE_POS(rep, 1, &sx, &sy, &sw, &sh)) {
        origin_x = (s16)(sx + (sw >> 1));
        origin_y = (s16)(sy + (sh >> 1) - 6);
    } else {
        origin_x = (s16)(rep->x + rep->offset_bx);
        origin_y = (s16)(rep->y + rep->offset_by - 28);
    }
    s16 dest_x = (s16)(ring_wx + ring->offset_bx);
    s16 dest_y = (s16)(ring_wy + ring->offset_hy);
    s_remote_star_slot = slot;
    s_remote_star_idx = 0;
    Bresenham(coop_display_remote_etoile, origin_x, origin_y, dest_x, dest_y, 5, 128);
}

/* --- Translucent Pearl / Glint Co-op Bubble --- */

void coop_bubble_geometry(const obj_t* actor, int32_t* out_cx, int32_t* out_cy, int32_t* out_radius) {
    coop_render_rect_t bounds;
    if (actor == NULL || !coop_render_actor_bounds(actor, &bounds)) {
        int32_t cx = actor != NULL ? (int32_t)actor->x + actor->offset_bx : 0;
        int32_t cy = actor != NULL ? (int32_t)actor->y + actor->offset_by - 23 : 0;
        if (out_cx != NULL) *out_cx = cx;
        if (out_cy != NULL) *out_cy = cy;
        if (out_radius != NULL) *out_radius = 27;
        return;
    }
    s32 hw = (bounds.width + 1) / 2;
    s32 hh = (bounds.height + 1) / 2;
    s32 extent = MAX(22, MAX(hw, hh));
    int64_t corner = (int64_t)hw * hw + (int64_t)hh * hh;
    while ((int64_t)extent * extent < corner) ++extent;
    if (out_cx != NULL) *out_cx = actor->x - actor->screen_x + bounds.x + hw;
    if (out_cy != NULL) *out_cy = actor->y - actor->screen_y + bounds.y + hh;
    if (out_radius != NULL) *out_radius = extent + 4;
}

#define COOP_TEAM_WIPE_POP_LEAD_TICKS 6u

typedef struct coop_bubble_effect_t {
    s32 x, y, radius;
    u32 tick;
    bool enclosed;
    bool bursting;
    obj_t body;
} coop_bubble_effect_t;

static coop_bubble_effect_t s_bubble_effects[COOP_MAX_PLAYERS];
static u32 s_bubble_effect_epoch = UINT32_MAX;

static void coop_bubble_prepare_palette(void) {
    static const u8 tints[BUBBLE_PAINT_COUNT][4] = {
        {108u, 192u, 219u, 1u},
        { 64u, 124u, 166u, 5u},
        {180u, 236u, 249u, 5u},
        {196u, 158u, 234u, 4u},
        {252u, 252u, 255u, 7u},
    };
    u32 sig = coop_palette_signature(&current_rvb);
    if (s_bubble_valid && sig == s_bubble_signature) return;

    for (s32 band = 0; band < BUBBLE_PAINT_COUNT; ++band) {
        const u8* t = tints[band];
        s32 a = (s32)t[3];
        for (s32 idx = 0; idx < 256; ++idx) {
            int fr, fg, fb;
            coop_color_to_rgb8(current_rvb.colors[idx], &fr, &fg, &fb);
            u8 out = (u8)idx;
            coop_find_palette_color(&current_rvb,
                (fr * (8 - a) + (int)t[0] * a) / 8,
                (fg * (8 - a) + (int)t[1] * a) / 8,
                (fb * (8 - a) + (int)t[2] * a) / 8,
                COOP_TINT_NORMAL, &out);
            s_bubble_paint[band][idx] = out;
        }
    }
    s_bubble_signature = sig;
    s_bubble_valid = true;
}

static void coop_render_bubble_at_world(s32 wx, s32 wy, s32 radius) {
    if (draw_buffer == NULL) return;
    s32 cx = wx - xmap + 8;
    s32 cy = wy - ymap;
    s32 left = MAX(cx - radius, MAX(0, get_sprite_clipping_xmin()));
    s32 right = MIN(cx + radius + 1, MIN(SCREEN_WIDTH, get_sprite_clipping_xmax()));
    s32 top = MAX(cy - radius, MAX(0, get_sprite_clipping_ymin()));
    s32 bottom = MIN(cy + radius + 1, MIN(SCREEN_HEIGHT, get_sprite_clipping_ymax()));
    if (left >= right || top >= bottom) return;

    coop_bubble_prepare_palette();

    s32 outer = radius * radius;
    s32 edge = (radius - 1) * (radius - 1);
    s32 rim = (radius - 4) * (radius - 4);
    s32 sheen = (radius - 7) * (radius - 7);
    for (s32 y = top; y < bottom; ++y) {
        s32 dy = y - cy;
        for (s32 x = left; x < right; ++x) {
            s32 dx = x - cx;
            s32 dist = dx * dx + dy * dy;
            if (dist > outer) continue;
            s32 band = BUBBLE_FILM;
            if (dist >= edge) {
                band = BUBBLE_EDGE;
            } else if (dist >= sheen && dx < -radius / 5 &&
                       dy < -radius / 5 && dx + dy <= -radius * 6 / 5) {
                band = BUBBLE_GLINT;
            } else if (dist >= rim) {
                band = (dy > radius / 3) ? BUBBLE_LILAC : BUBBLE_PEARL;
            }
            u8* px = &draw_buffer[y * SCREEN_WIDTH + x];
            *px = s_bubble_paint[band][*px];
        }
    }
}

static void coop_bubble_paint_pixel(s32 x, s32 y, s32 band) {
    if (draw_buffer != NULL &&
        x >= MAX(0, get_sprite_clipping_xmin()) &&
        x < MIN(SCREEN_WIDTH, get_sprite_clipping_xmax()) &&
        y >= MAX(0, get_sprite_clipping_ymin()) &&
        y < MIN(SCREEN_HEIGHT, get_sprite_clipping_ymax())) {
        u8* px = &draw_buffer[y * SCREEN_WIDTH + x];
        *px = s_bubble_paint[band][*px];
    }
}

static void coop_render_bubble_burst(const coop_bubble_effect_t* effect, u32 age) {
    static const s8 directions[8][2] = {
        { 0, -8}, { 6, -6}, { 8, -1}, { 6,  5},
        { 0,  8}, {-5,  6}, {-8,  0}, {-6, -5},
    };
    if (draw_buffer == NULL || age >= 8u) return;
    s32 radius = effect->radius + (s32)age * 2;
    coop_bubble_prepare_palette();
    for (s32 i = 0; i < 8; ++i) {
        s32 x = effect->x - xmap + 8 + directions[i][0] * radius / 8;
        s32 y = effect->y - ymap + directions[i][1] * radius / 8;
        s32 length = age < 4u ? 2 : 1;
        for (s32 step = 0; step < length; ++step) {
            coop_bubble_paint_pixel(x, y, age < 4u ? BUBBLE_GLINT : BUBBLE_PEARL);
            x += (directions[i][0] > 3) - (directions[i][0] < -3);
            y += (directions[i][1] > 3) - (directions[i][1] < -3);
        }
    }
}

static void coop_render_bubble_effect(u8 slot, const obj_t* actor,
                                      bool enclosed, bool alive) {
    if (slot >= COOP_MAX_PLAYERS) return;
    if (s_bubble_effect_epoch != g_coop.world_epoch) {
        memset(s_bubble_effects, 0, sizeof(s_bubble_effects));
        s_bubble_effect_epoch = g_coop.world_epoch;
    }
    coop_bubble_effect_t* effect = &s_bubble_effects[slot];
    u32 tick = g_coop.tick;
    if (enclosed && actor != NULL) {
        coop_bubble_geometry(actor, &effect->x, &effect->y, &effect->radius);
        effect->body = *actor;
        effect->enclosed = true;
        effect->bursting = false;
        effect->tick = tick;
        coop_render_bubble_at_world(effect->x, effect->y, effect->radius);
        return;
    }
    if (effect->enclosed) {
        effect->enclosed = false;
        effect->bursting = alive && (tick - effect->tick <= 8u);
        effect->tick = tick;
    }
    u32 age = tick - effect->tick;
    if (age >= 8u || !alive) {
        effect->bursting = false;
    }
    if (effect->bursting) {
        coop_render_bubble_burst(effect, age);
    }
}

static s32 coop_team_wipe_pop_age(void) {
    if (!g_coop.team_wipe_anim_started) return -1;
    return (s32)(g_coop.tick - g_coop.team_wipe_anim_tick) -
           (s32)COOP_TEAM_WIPE_POP_LEAD_TICKS;
}

static s32 coop_death_pose(obj_t* actor, u8 main, u8 sub, s32 age) {
    if (actor == NULL || actor->eta == NULL || actor->eta[main] == NULL ||
        actor->animations == NULL) {
        return 0;
    }
    const eta_t* state = &actor->eta[main][sub];
    if (state->anim_index >= actor->anim_count) return 0;
    s32 frames = actor->animations[state->anim_index].frames_count;
    if (frames == 0) return 0;
    s32 speed = MAX(1, state->anim_speed & 15);
    s32 frame = MIN(age / speed, frames - 1);
    actor->anim_index = state->anim_index;
    actor->anim_frame = (u8)((state->flags & eta_flags_0x10_anim_reverse)
                                 ? (frames - 1 - frame)
                                 : frame);
    return frames * speed;
}

static void coop_render_death_toons(const obj_t* source, obj_t* body,
                                    const coop_bubble_effect_t* effect, s32 age) {
    u16 layers = (body != NULL && body->animations != NULL && body->anim_index < body->anim_count)
                     ? (body->animations[body->anim_index].layers_per_frame & 0x3FFFu)
                     : 0u;
    obj_t toon;
    if (source != NULL) {
        toon = *source;
        toon.scale = 0;
    }
    for (s32 i = 0; i < (s32)COUNT(Toon_Speeds_x); ++i) {
        s32 drift = 4 - 2 * Toon_Speeds_y[i];
        s32 lift = MAX(0, age - drift);
        /* Next flight frame is the long streak, not a toon. */
        if (lift >= 8) continue;

        s32 x = effect->x - xmap + 8;
        s32 y = effect->y - ymap;
        s16 part_x, part_y, width, height;
        if (body != NULL && i < layers &&
            GET_SPRITE_POS(body, (s16)i, &part_x, &part_y, &width, &height)) {
            x = coop_render_project_x(body, part_x + width / 2 - xmap + 8);
            y = coop_render_project_y(body, part_y + height / 2 - ymap);
        }
        x += Toon_Speeds_x[i] * MIN(age, drift) / 4;
        y += Toon_Speeds_y[i] * MIN(age, drift) / 3 - lift * 4;
        if (source != NULL && (age < drift ? coop_death_pose(&toon, 2, 0, age)
                                           : coop_death_pose(&toon, 0, 5, lift))) {
            toon.flags.flip_x = Toon_Speeds_x[i] > 0;
            toon.screen_x = (s16)(x - toon.offset_bx);
            toon.screen_y = (s16)(y - toon.offset_by);
            (void)coop_render_actor_layers(&toon, NULL, NULL, NULL, false, 1);
        } else {
            coop_bubble_paint_pixel(x, y, BUBBLE_GLINT);
            coop_bubble_paint_pixel(x + 1, y + 1, BUBBLE_PEARL);
        }
    }
}

static void coop_render_team_wipe_pop(s32 age) {
    if (draw_buffer == NULL || age >= 56) return;
    const obj_t* source = findfirstObject(TYPE_3_LIDOLPINK);
    if (source == level.objects + level.nb_objects) source = NULL;

    const obj_t* native = &ray;
    if ((ray_mode == MODE_2_RAY_ON_MS || ray_mode == MODE_4_MORT_DE_RAYMAN_ON_MS) &&
        rms.eta != NULL && rms.animations != NULL && rms.sprites != NULL) {
        native = &rms;
    }

    coop_bubble_prepare_palette();
    u8 local_slot = g_coop.local_slot < COOP_MAX_PLAYERS ? g_coop.local_slot : 0u;
    for (u8 i = 0u; i < COOP_MAX_PLAYERS; ++i) {
        u8 slot = (i == COOP_MAX_PLAYERS - 1u) ? local_slot : (u8)(i + (i >= local_slot));
        const coop_bubble_effect_t* effect = &s_bubble_effects[slot];
        if (!effect->enclosed) continue;

        coop_render_bubble_burst(effect, (u32)age);

        obj_t body = effect->body;
        if (native != NULL && native->eta != NULL) {
            if (body.animations != native->animations) {
                body = *native;
                body.x = (s16)(effect->x - body.offset_bx);
                body.y = (s16)(effect->y - body.offset_by + 23);
                body.scale = effect->body.scale;
                body.flags.flip_x = effect->body.flags.flip_x;
            }
            body.eta = native->eta;
        }
        body.type = TYPE_23_RAYMAN;
        body.screen_x = (s16)(body.x - xmap + 8);
        body.screen_y = (s16)(body.y - ymap);

        u8 color = (slot == local_slot) ? g_coop.local_color : g_coop.players[slot].color_id;
        s32 duration = coop_death_pose(&body, 2, 8, age);
        if (age < duration) {
            if (age + 4 >= duration) {
                (void)coop_render_actor_layers(&body, s_bubble_paint[BUBBLE_GLINT],
                                               NULL, NULL, false, 1);
            } else {
                (void)coop_render_player_body(&body, color, false);
            }
        } else {
            coop_render_death_toons(source, duration ? &body : NULL, effect, age - duration);
        }
    }
}

/* --- Remote Actor Replica Helper --- */

static bool coop_build_remote_replica(uint8_t slot, obj_t* out_rep, bool* out_mounted) {
    if (slot >= COOP_MAX_PLAYERS || !coop_is_remote_slot_visible(slot)) return false;
    const coop_player_pose_t* p = &g_coop.players[slot];
    if ((p->flags & COOP_POSE_FLAG_ACTIVE) == 0u && p->lifecycle != COOP_LIFE_BUBBLE) {
        return false;
    }
    bool local_mounted = (ray_mode == MODE_2_RAY_ON_MS || ray_mode == MODE_4_MORT_DE_RAYMAN_ON_MS);
    bool remote_mounted = (p->flags & COOP_POSE_FLAG_ON_MS) != 0u;
    bool local_tiny = (RayEvts.tiny != 0);
    bool remote_tiny = (p->flags & COOP_POSE_FLAG_TINY) != 0u;
    const obj_t* src = &ray;
    if (remote_mounted != local_mounted && rms.animations != NULL &&
        rms.sprites != NULL && rms.img_buffer != NULL && rms.anim_count > 0u) {
        src = &rms;
    } else if (remote_mounted != local_mounted) {
        remote_mounted = local_mounted;
    } else if (!remote_mounted && local_tiny && !remote_tiny &&
               rms.animations != NULL && rms.sprites != NULL &&
               rms.img_buffer != NULL && rms.anim_count > 0u) {
        /* Local player is Mini Rayman (normal Rayman sprite sheet is saved in rms) */
        src = &rms;
    }

    obj_t rep = *src;
    /* If remote player is Mini Rayman while local is normal size, swap in the reduced sprite atlas! */
    if (!remote_mounted && remote_tiny && !local_tiny &&
        level.objects != NULL && reduced_rayman_id >= 0 && reduced_rayman_id < level.nb_objects) {
        const obj_t* red = &level.objects[reduced_rayman_id];
        if (red->sprites != NULL && red->img_buffer != NULL && red->nb_sprites > 0) {
            rep.sprites = red->sprites;
            rep.img_buffer = red->img_buffer;
            rep.nb_sprites = red->nb_sprites;
        }
    }
    if (rep.anim_count == 0u && rms.anim_count > 0u) {
        rep.anim_count = rms.anim_count;
    }
    rep.type = TYPE_23_RAYMAN;
    rep.x = p->x;
    rep.y = p->y;
    rep.screen_x = (s16)(p->x - xmap + 8);
    rep.screen_y = (s16)(p->y - ymap);
    rep.main_etat = p->main_etat;
    rep.sub_etat = p->sub_etat;
    rep.scale = remote_tiny ? (p->scale != 0u ? p->scale : 256u) : 0u;
    rep.flags.flip_x = (p->flags & COOP_POSE_FLAG_FLIP_X) != 0u;
    rep.flags.alive = 1;
    rep.is_active = 1;
    rep.display_prio = 3;

    if (rep.anim_count > 0u) {
        rep.anim_index = (p->anim_index < rep.anim_count) ? p->anim_index : 0u;
        u16 fc = rep.animations[rep.anim_index].frames_count;
        rep.anim_frame = (fc > 0u && p->anim_frame < fc) ? p->anim_frame : 0u;
    }
    *out_rep = rep;
    if (out_mounted != NULL) *out_mounted = remote_mounted;
    return true;
}

/* --- Transparent Player Presence Markers (No Box / No Border) + Offscreen Arrow --- */

static bool coop_presence_actor_visual_anchor(const obj_t* actor,
                                              s32* screen_center_x,
                                              s32* screen_top_y) {
    if (actor == NULL || screen_center_x == NULL || screen_top_y == NULL ||
        actor->animations == NULL || actor->anim_count == 0u ||
        actor->anim_index >= actor->anim_count) {
        return false;
    }
    if (actor->type == TYPE_23_RAYMAN && actor->scale != 0u) {
        coop_render_rect_t bounds;
        if (!coop_render_actor_bounds(actor, &bounds) ||
            bounds.x >= SCREEN_WIDTH || bounds.x + bounds.width <= 0 ||
            bounds.y >= SCREEN_HEIGHT || bounds.y + bounds.height <= 0) {
            return false;
        }
        *screen_center_x = bounds.x + bounds.width / 2;
        *screen_top_y = bounds.y;
        return true;
    }
    anim_t* anim = actor->animations + actor->anim_index;
    if (anim->frames == NULL || anim->layers == NULL ||
        anim->frames_count == 0u || (anim->layers_per_frame & 0x3FFFu) == 0u ||
        actor->anim_frame >= anim->frames_count) {
        return false;
    }
    anim_frame_t* frame = anim->frames + actor->anim_frame;
    if (frame->width == 0u || frame->height == 0u) return false;

    s32 world_left = actor->flags.flip_x
                         ? (actor->x + (2 * (s32)actor->offset_bx) - (s32)frame->x - (s32)frame->width)
                         : (actor->x + frame->x);
    s32 world_top = actor->y + frame->y;
    s32 screen_left = world_left - (s32)xmap + 8;
    s32 screen_top = world_top - (s32)ymap;

    if (screen_left >= SCREEN_WIDTH || screen_left + frame->width <= 0 ||
        screen_top >= SCREEN_HEIGHT || screen_top + frame->height <= 0) {
        return false;
    }
    *screen_center_x = screen_left + frame->width / 2;
    *screen_top_y = screen_top;
    return true;
}

static void coop_presence_marker_origin(s32 screen_center_x, s32 screen_top_y,
                                        u8 player_slot, s32* marker_x,
                                        s32* marker_y) {
    const s32 min_lane_x = -((3 * COOP_MARKER_LANE_X) / 2);
    const s32 max_lane_x = min_lane_x + 3 * COOP_MARKER_LANE_X;
    const s32 max_lane_y = COOP_MARKER_LANE_Y;
    s32 base_x = screen_center_x - (COOP_MARKER_WIDTH / 2);
    s32 base_y = screen_top_y - COOP_MARKER_HEIGHT - 2;
    s32 lane_x = ((s32)(player_slot & 3u) * COOP_MARKER_LANE_X) -
                 ((3 * COOP_MARKER_LANE_X) / 2);
    s32 lane_y = (s32)(player_slot >> 2u) * COOP_MARKER_LANE_Y;
    s32 cluster_left = base_x + min_lane_x;
    s32 cluster_right = base_x + max_lane_x + COOP_MARKER_DRAW_WIDTH;
    s32 cluster_top = base_y - max_lane_y;
    s32 cluster_bottom = base_y + COOP_MARKER_DRAW_HEIGHT;

    if (cluster_left < 0) {
        base_x -= cluster_left;
    } else if (cluster_right > SCREEN_WIDTH) {
        base_x -= cluster_right - SCREEN_WIDTH;
    }
    if (cluster_top < 0) {
        base_y -= cluster_top;
    } else if (cluster_bottom > SCREEN_HEIGHT) {
        base_y -= cluster_bottom - SCREEN_HEIGHT;
    }

    *marker_x = base_x + lane_x;
    *marker_y = base_y - lane_y;
}

static void coop_presence_marker_colors(u8* foreground, u8* shadow) {
    u8 brightest = 15u;
    u8 darkest = 1u;
    s32 brightest_lum = -1;
    s32 darkest_lum = INT32_MAX;

    for (u16 idx = 1u; idx < 160u; ++idx) {
        int r, g, b;
        coop_color_to_rgb8(current_rvb.colors[idx], &r, &g, &b);
        s32 lum = r * 3 + g * 6 + b;
        if (lum > brightest_lum) {
            brightest_lum = lum;
            brightest = (u8)idx;
        }
        if (lum < darkest_lum) {
            darkest_lum = lum;
            darkest = (u8)idx;
        }
    }
    if (brightest == darkest) {
        brightest = 15u;
        darkest = 1u;
    }
    *foreground = brightest;
    *shadow = darkest;
}

static void coop_presence_marker_draw(s32 screen_x, s32 screen_y, u8 slot,
                                      u8 foreground, u8 shadow) {
    s32 mx, my;
    u8 si = slot % COOP_MAX_PLAYERS;
    coop_presence_marker_origin(screen_x, screen_y, si, &mx, &my);

    /* 1px drop shadow */
    for (u8 row = 0u; row < COOP_MARKER_HEIGHT; ++row) {
        for (u8 col = 0u; col < COOP_MARKER_WIDTH; ++col) {
            if ((s_digit_glyphs[si][row] & (u8)(1u << (COOP_MARKER_WIDTH - 1u - col))) != 0u) {
                coop_put_pixel_screen(mx + col + 1, my + row + 1, shadow);
            }
        }
    }
    /* Crisp foreground glyph (no box, no border) */
    for (u8 row = 0u; row < COOP_MARKER_HEIGHT; ++row) {
        for (u8 col = 0u; col < COOP_MARKER_WIDTH; ++col) {
            if ((s_digit_glyphs[si][row] & (u8)(1u << (COOP_MARKER_WIDTH - 1u - col))) != 0u) {
                coop_put_pixel_screen(mx + col, my + row, foreground);
            }
        }
    }
}

static void coop_draw_teammate_arrow(const coop_render_rect_t* bounds,
                                     u8 color, u8 white, u8 black) {
    const s32 left = get_sprite_clipping_xmin() + 8;
    const s32 right = get_sprite_clipping_xmax() - 9;
    const s32 top = get_sprite_clipping_ymin() + 8;
    const s32 bottom = get_sprite_clipping_ymax() - 9;
    const s32 cx = (left + right) / 2;
    const s32 cy = (top + bottom) / 2;
    const s32 dx = bounds->x + bounds->width / 2 - cx;
    const s32 dy = bounds->y + bounds->height / 2 - cy;
    const s32 half_w = right - cx;
    const s32 half_h = bottom - cy;
    if (half_w <= 0 || half_h <= 0 || (dx == 0 && dy == 0)) return;

    const bool sideways = abs(dx) * half_h >= abs(dy) * half_w;
    const s32 dir = (sideways ? dx : dy) >= 0 ? 1 : -1;
    const s32 x = sideways ? (cx + dir * half_w) : (cx + dx * half_h / abs(dy));
    const s32 y = sideways ? (cy + dy * half_w / abs(dx)) : (cy + dir * half_h);

    coop_ensure_palette_remap();
    u8 ci = color % COOP_MAX_PLAYERS;
    const u8 ink = s_scarf_remaps[ci][12];
    const u8 edge = (ci == 6u || ci == 2u) ? white : black;

    for (s32 row = 0; row <= 7; ++row) {
        for (s32 span = -row / 2; span <= row / 2; ++span) {
            const u8 px = (row == 7 || abs(span) == row / 2) ? edge : ink;
            coop_put_pixel_screen(x + (sideways ? -dir * row : span),
                                  y + (sideways ? span : -dir * row), px);
        }
    }
}

static void coop_render_presence_markers(void) {
    if (coop_team_wipe_pop_age() >= 0 || !coop_is_active() ||
        !RaymanDansUneMapDuJeu || dans_la_map_monde ||
        draw_buffer == NULL || ray.animations == NULL) {
        return;
    }

    u8 foreground, shadow;
    coop_presence_marker_colors(&foreground, &shadow);

    /* Remote players: head-top digit when onscreen, directional arrow when offscreen */
    for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
        obj_t rep;
        if (!coop_build_remote_replica(s, &rep, NULL)) continue;
        coop_render_rect_t bounds;
        if (coop_render_actor_bounds(&rep, &bounds) &&
            !coop_render_bounds_intersect_viewport(&bounds)) {
            if (g_coop.players[s].lifecycle == COOP_LIFE_ALIVE) {
                coop_draw_teammate_arrow(&bounds, g_coop.players[s].color_id,
                                         foreground, shadow);
            }
            continue;
        }
        s32 sx, sy;
        if (coop_presence_actor_visual_anchor(&rep, &sx, &sy)) {
            coop_presence_marker_draw(sx, sy, s, foreground, shadow);
        }
    }

    /* Local player marker */
    if (ray.flags.alive && ray.is_active) {
        s32 sx, sy;
        if (coop_presence_actor_visual_anchor(&ray, &sx, &sy)) {
            coop_presence_marker_draw(sx, sy, g_coop.local_slot, foreground, shadow);
        }
    }
}

/* --- Public Rendering Hooks --- */

void coop_render_apply_local_palette(void) {
    if (coop_is_active()) {
        coop_ensure_palette_remap();
    }
}

void coop_render_local_player(void* actor_ptr) {
    obj_t* actor = (obj_t*)actor_ptr;
    if (actor == NULL) return;
    if (!coop_is_active()) {
        display2(actor);
        return;
    }
    if (coop_team_wipe_pop_age() >= 0) {
        return;
    }
    bool bubbled = coop_bubble_is_local_bubbled();
    coop_render_bubble_effect(g_coop.local_slot, actor, bubbled,
                              !bubbled && actor->flags.alive != 0);
    if (g_coop.local_color == 0u) {
        display2(actor);
        return;
    }
    bool local_mounted = (ray_mode == MODE_2_RAY_ON_MS || ray_mode == MODE_4_MORT_DE_RAYMAN_ON_MS);
    if (!coop_render_player_body(actor, g_coop.local_color, local_mounted)) {
        display2(actor);
    }
}

void coop_render_remote_black_rays(void) {
    if (!coop_is_active() || dans_la_map_monde || level.objects == NULL ||
        black_ray_obj_id < 0 || black_ray_obj_id >= level.nb_objects) {
        return;
    }
    const obj_t* tmpl = &level.objects[black_ray_obj_id];
    /* The Anti-Rayman's world data stores anim_count 0: it replays Rayman's own anim indices
       (rayStack), so bound them by Rayman's table like vanilla display2 does */
    u8 anim_count = tmpl->anim_count != 0u ? tmpl->anim_count : ray.anim_count;
    if (tmpl->animations == NULL || tmpl->sprites == NULL || tmpl->img_buffer == NULL ||
        anim_count == 0u) {
        return;
    }
    coop_ensure_palette_remap();
    for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
        if (s == g_coop.local_slot) continue;
        const coop_player_pose_t* p = &g_coop.players[s];
        if (!p->occupied || (p->shadow_flags & COOP_SHADOW_VISIBLE) == 0u) continue;
        obj_t g = *tmpl;
        g.anim_count = anim_count;
        g.x = p->shadow_x;
        g.y = p->shadow_y;
        g.screen_x = (s16)(p->shadow_x - xmap + 8);
        g.screen_y = (s16)(p->shadow_y - ymap);
        g.flags.flip_x = (p->shadow_flags & COOP_SHADOW_FLIP_X) != 0u;
        g.scale = p->shadow_scale;
        g.anim_index = p->shadow_anim_index < g.anim_count ? p->shadow_anim_index : 0u;
        u16 fc = g.animations[g.anim_index].frames_count;
        g.anim_frame = (fc > 0u && p->shadow_anim_frame < fc) ? p->shadow_anim_frame : 0u;
        if (g.screen_x > -140 && g.screen_x < SCREEN_WIDTH + 140 &&
            g.screen_y > -140 && g.screen_y < SCREEN_HEIGHT + 140) {
            (void)coop_render_actor_layers_ex(&g, s_shadow_tint_remaps[p->color_id % COOP_MAX_PLAYERS],
                                              NULL, NULL, false, 1, true);
        }
    }
}

void coop_render_remote_players(void) {
    if (!coop_is_active() || ray.animations == NULL || ray.sprites == NULL) return;

    coop_ensure_palette_remap();

    s32 pop_age = coop_team_wipe_pop_age();
    if (pop_age >= 0) {
        coop_render_team_wipe_pop(pop_age);
        return;
    }

    for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
        obj_t rep;
        bool remote_mounted = false;
        if (!coop_build_remote_replica(s, &rep, &remote_mounted)) {
            if (s != g_coop.local_slot) {
                coop_render_bubble_effect(s, NULL, false, false);
            }
            continue;
        }
        const coop_player_pose_t* p = &g_coop.players[s];

        /* Draw vanilla grapple glitter stars if remote player is swinging on a ring */
        if (p->main_etat == 7u && p->ring_id >= 0 && level.objects != NULL &&
            p->ring_id < level.nb_objects) {
            const obj_t* ring = &level.objects[p->ring_id];
            s16 ring_wx = (p->start_plat_id == p->ring_id) ? p->start_plat_x : (s16)ring->x;
            s16 ring_wy = (p->start_plat_id == p->ring_id) ? p->start_plat_y : (s16)ring->y;
            coop_render_remote_grp_stars(s, &rep, ring_wx, ring_wy, ring);
        }

        /* Draw teammate's departed start-cloud/platform or held falling O-ring as a greyish
           translucent duplicate so everyone keeps their own copy at the start! */
        if (p->start_plat_id >= 0 && level.objects != NULL && p->start_plat_id < level.nb_objects) {
            const obj_t* tmpl = &level.objects[p->start_plat_id];
            bool is_start_plat = (tmpl->type == TYPE_17_LIFTPLAT ||
                                  tmpl->type == TYPE_49_MOVE_START_PLAT ||
                                  tmpl->type == TYPE_63_MOVE_START_NUA ||
                                  tmpl->type == TYPE_162_UFO_IDC ||
                                  tmpl->type == TYPE_214_BOUEE_JOE);
            bool bobbing = (tmpl->type == TYPE_214_BOUEE_JOE); /* buoy y follows the waves */
            bool is_pan = (tmpl->type == TYPE_207_POELLE); /* always drawn while ridden */
            bool is_held_ring  = (tmpl->type == TYPE_140_PT_GRAPPIN &&
                                  p->main_etat == 7u && p->start_plat_id == p->ring_id);
            if ((is_start_plat || is_held_ring || is_pan) &&
                tmpl->animations != NULL && tmpl->sprites != NULL && tmpl->img_buffer != NULL &&
                tmpl->anim_count > 0u &&
                (is_pan || Abs(p->start_plat_x - tmpl->x) > 2 ||
                 (!bobbing && Abs(p->start_plat_y - tmpl->y) > 2) ||
                 !tmpl->is_active)) {
                obj_t grep = *tmpl;
                grep.x = p->start_plat_x;
                grep.y = p->start_plat_y;
                grep.screen_x = (s16)(p->start_plat_x - xmap + 8);
                grep.screen_y = (s16)(p->start_plat_y - ymap);
                grep.flags.flip_x = p->start_plat_flip_x != 0u;
                grep.scale = 0;
                grep.anim_index = p->start_plat_anim_index < grep.anim_count ? p->start_plat_anim_index : 0u;
                u16 fc = grep.animations[grep.anim_index].frames_count;
                grep.anim_frame = (fc > 0u && p->start_plat_anim_frame < fc) ? p->start_plat_anim_frame : 0u;
                if (grep.screen_x > -140 && grep.screen_x < SCREEN_WIDTH + 140 &&
                    grep.screen_y > -140 && grep.screen_y < SCREEN_HEIGHT + 140) {
                    const u8* ghost_remap = is_pan
                        ? s_ghost_tint_remaps[p->color_id % COOP_MAX_PLAYERS]
                        : s_ghost_plat_remap;
                    (void)coop_render_actor_layers_ex(&grep, ghost_remap,
                                                      NULL, NULL, false, 1, true);
                }
            }
        }

        /* Draw translucent remote bubble (or pop burst) behind remote Rayman */
        coop_render_bubble_effect(s, &rep, p->lifecycle == COOP_LIFE_BUBBLE,
                                  p->lifecycle == COOP_LIFE_ALIVE);

        /* Draw remote player sprite (tunic + scarf remapped to player color) */
        if (rep.screen_x > -120 && rep.screen_x < SCREEN_WIDTH + 120 &&
            rep.screen_y > -120 && rep.screen_y < SCREEN_HEIGHT + 120) {
            (void)coop_render_player_body(&rep, p->color_id, remote_mounted);
        }

        /* Draw remote player's active fist */
        if (p->fist_active && poing_obj != NULL && poing_obj->animations != NULL &&
            poing_obj->sprites != NULL) {
            obj_t frep = *poing_obj;
            frep.x = p->fist_x;
            frep.y = p->fist_y;
            frep.screen_x = (s16)(p->fist_x - xmap + 8);
            frep.screen_y = (s16)(p->fist_y - ymap);
            frep.sub_etat = p->fist_sub_etat;
            frep.flags.flip_x = p->fist_flip_x != 0u;
            frep.flags.alive = 1;
            frep.is_active = 1;
            if (frep.anim_count > 0u) {
                frep.anim_index = p->fist_anim_index < frep.anim_count ? p->fist_anim_index : 0u;
                u16 fc = frep.animations[frep.anim_index].frames_count;
                frep.anim_frame = (fc > 0u && p->fist_anim_frame < fc) ? p->fist_anim_frame : 0u;
            }
            if (frep.screen_x > -80 && frep.screen_x < SCREEN_WIDTH + 80 &&
                frep.screen_y > -80 && frep.screen_y < SCREEN_HEIGHT + 80) {
                u8 ci = p->color_id % COOP_MAX_PLAYERS;
                (void)coop_render_actor_layers(&frep, ci != 0u ? s_body_remaps[ci] : NULL,
                                               NULL, NULL, false, 1);
            }
        }
    }
}

void coop_render_local_bubble_overlay(void) {
    /* Handled in coop_render_local_player() so the translucent bubble wraps cleanly behind Rayman */
}

void coop_render_fill_below_water(const void* obj_ptr) {
    if (!coop_is_active() || draw_buffer == NULL || obj_ptr == NULL) return;
    const obj_t* obj = (const obj_t*)obj_ptr;
    if (obj->type != TYPE_157_EAU || !obj->is_active || !obj->flags.alive) return;
    if (obj->animations == NULL || obj->sprites == NULL) return;
    if (obj->anim_count > 0u && obj->anim_index >= obj->anim_count) return;

    static u8 s_last_water_color = 0u;
    const anim_t* anim = &obj->animations[obj->anim_index];
    if (anim->layers == NULL || anim->frames_count == 0u) return;
    u16 frame = obj->anim_frame < anim->frames_count ? obj->anim_frame : 0u;
    u16 lpf = anim->layers_per_frame & 0x3FFFu;
    const anim_layer_t* layer = anim->layers + (frame * lpf);

    s32 min_y = Bloc_lim_H1 < 0 ? 0 : Bloc_lim_H1;
    s32 max_y = Bloc_lim_H2 > SCREEN_HEIGHT ? SCREEN_HEIGHT : Bloc_lim_H2;
    s32 min_x = Bloc_lim_W1 < 0 ? 0 : Bloc_lim_W1;
    s32 max_x = Bloc_lim_W2 > SCREEN_WIDTH ? SCREEN_WIDTH : Bloc_lim_W2;
    if (min_y >= max_y || min_x >= max_x) return;

    for (u16 li = 0u; li < lpf; ++li, ++layer) {
        if (li > 0u) break; /* Only extrude the main wave strip, never splash droplet layers */
        if (layer->sprite_index == 0u) continue;
        const sprite_t* spr = &obj->sprites[layer->sprite_index];
        if (spr->id == 0u) continue;

        s32 x = obj->flags.flip_x
                    ? (obj->offset_bx * 2 - layer->x - spr->outer_width + obj->screen_x)
                    : (layer->x + obj->screen_x);
        s32 proj_x = get_proj_x(obj->scale, x);
        s32 proj_y = get_proj_y(obj->scale, layer->y + obj->screen_y);

        s32 inner_x = proj_x + (spr->sprite_pos & 0x0Fu);
        s32 inner_y = proj_y + ((spr->sprite_pos >> 4) & 0x0Fu);
        s32 w = spr->inner_width ? spr->inner_width : spr->outer_width;
        s32 h = spr->inner_height ? spr->inner_height : spr->outer_height;
        if (w < 32) continue;
        s32 cx0 = MAX(min_x, inner_x);
        s32 cx1 = MIN(max_x, inner_x + w);
        s32 bottom_y = inner_y + h;
        if (cx0 >= cx1 || bottom_y >= max_y) continue;

        if (bottom_y > min_y) {
            /* Extrude the exact bottom pixel row of the wave sprite down to max_y */
            s32 sample_y = bottom_y - 1;
            const u8* src_row = draw_buffer + sample_y * SCREEN_WIDTH + cx0;
            s32 span = cx1 - cx0;
            if (src_row[span / 2] != 0u) {
                s_last_water_color = src_row[span / 2];
            }
            for (s32 ry = bottom_y; ry < max_y; ++ry) {
                memcpy(draw_buffer + ry * SCREEN_WIDTH + cx0, src_row, (size_t)span);
            }
        } else if (s_last_water_color != 0u) {
            /* Entire viewport is submerged below the rising wave surface */
            s32 span = cx1 - cx0;
            for (s32 ry = min_y; ry < max_y; ++ry) {
                memset(draw_buffer + ry * SCREEN_WIDTH + cx0, s_last_water_color, (size_t)span);
            }
        }
    }
}

void coop_render_hud_overlays(void) {
    if (!coop_is_active()) return;

    if (RaymanDansUneMapDuJeu && !dans_la_map_monde) {
        coop_render_presence_markers();
    }
}
