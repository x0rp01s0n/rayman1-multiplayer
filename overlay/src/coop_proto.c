#include "coop_proto.h"

#include <string.h>

typedef struct wire_writer_t {
    uint8_t* buf;
    size_t cap;
    size_t pos;
    bool overflow;
} wire_writer_t;

typedef struct wire_reader_t {
    const uint8_t* buf;
    size_t len;
    size_t pos;
    bool underflow;
} wire_reader_t;

static void ww_u8(wire_writer_t* w, uint8_t v) {
    if (w->pos + 1u > w->cap) { w->overflow = true; return; }
    w->buf[w->pos++] = v;
}

static void ww_i8(wire_writer_t* w, int8_t v) { ww_u8(w, (uint8_t)v); }

static void ww_u16(wire_writer_t* w, uint16_t v) {
    if (w->pos + 2u > w->cap) { w->overflow = true; return; }
    w->buf[w->pos++] = (uint8_t)(v & 0xFFu);
    w->buf[w->pos++] = (uint8_t)((v >> 8) & 0xFFu);
}

static void ww_i16(wire_writer_t* w, int16_t v) { ww_u16(w, (uint16_t)v); }

static void ww_u32(wire_writer_t* w, uint32_t v) {
    if (w->pos + 4u > w->cap) { w->overflow = true; return; }
    w->buf[w->pos++] = (uint8_t)(v & 0xFFu);
    w->buf[w->pos++] = (uint8_t)((v >> 8) & 0xFFu);
    w->buf[w->pos++] = (uint8_t)((v >> 16) & 0xFFu);
    w->buf[w->pos++] = (uint8_t)((v >> 24) & 0xFFu);
}

static void ww_bytes(wire_writer_t* w, const uint8_t* src, size_t n) {
    if (w->pos + n > w->cap) { w->overflow = true; return; }
    if (n > 0u) memcpy(w->buf + w->pos, src, n);
    w->pos += n;
}

static uint8_t wr_u8(wire_reader_t* r) {
    if (r->pos + 1u > r->len) { r->underflow = true; return 0u; }
    return r->buf[r->pos++];
}

static int8_t wr_i8(wire_reader_t* r) { return (int8_t)wr_u8(r); }

static uint16_t wr_u16(wire_reader_t* r) {
    if (r->pos + 2u > r->len) { r->underflow = true; return 0u; }
    uint16_t v = (uint16_t)((uint16_t)r->buf[r->pos] | ((uint16_t)r->buf[r->pos + 1u] << 8));
    r->pos += 2u;
    return v;
}

static int16_t wr_i16(wire_reader_t* r) { return (int16_t)wr_u16(r); }

static uint32_t wr_u32(wire_reader_t* r) {
    if (r->pos + 4u > r->len) { r->underflow = true; return 0u; }
    uint32_t v = (uint32_t)r->buf[r->pos] |
                 ((uint32_t)r->buf[r->pos + 1u] << 8) |
                 ((uint32_t)r->buf[r->pos + 2u] << 16) |
                 ((uint32_t)r->buf[r->pos + 3u] << 24);
    r->pos += 4u;
    return v;
}

static void wr_bytes(wire_reader_t* r, uint8_t* dst, size_t n) {
    if (r->pos + n > r->len) { r->underflow = true; return; }
    if (n > 0u) memcpy(dst, r->buf + r->pos, n);
    r->pos += n;
}

size_t coop_encode_hello(const coop_hello_t* msg, uint8_t* out, size_t cap) {
    wire_writer_t w = { out, cap, 0u, false };
    if (msg == NULL || out == NULL) return 0u;
    ww_u16(&w, msg->protocol_version);
    ww_u32(&w, msg->account_id);
    ww_u32(&w, msg->build_hash);
    ww_u8(&w, msg->preferred_color);
    ww_u32(&w, msg->password_hash);
    return w.overflow ? 0u : w.pos;
}

bool coop_decode_hello(const uint8_t* in, size_t len, coop_hello_t* out) {
    wire_reader_t r = { in, len, 0u, false };
    if (in == NULL || out == NULL) return false;
    memset(out, 0, sizeof(*out));
    out->protocol_version = wr_u16(&r);
    out->account_id = wr_u32(&r);
    out->build_hash = wr_u32(&r);
    out->preferred_color = wr_u8(&r);
    if (r.pos + 4u <= r.len) {
        out->password_hash = wr_u32(&r);
    }
    return !r.underflow;
}

size_t coop_encode_welcome(const coop_welcome_t* msg, uint8_t* out, size_t cap) {
    wire_writer_t w = { out, cap, 0u, false };
    if (msg == NULL || out == NULL) return 0u;
    ww_u8(&w, msg->accepted);
    ww_u8(&w, msg->assigned_slot);
    ww_u8(&w, msg->assigned_color);
    ww_u8(&w, msg->occupied_color_mask);
    ww_u16(&w, msg->world);
    ww_u16(&w, msg->level);
    ww_u32(&w, msg->epoch);
    ww_i16(&w, msg->team_lives);
    ww_u8(&w, msg->team_tings);
    ww_u16(&w, msg->fin_boss_mask);
    ww_u16(&w, msg->ray_evts_mask);
    ww_u8(&w, msg->in_world_map);
    return w.overflow ? 0u : w.pos;
}

bool coop_decode_welcome(const uint8_t* in, size_t len, coop_welcome_t* out) {
    wire_reader_t r = { in, len, 0u, false };
    if (in == NULL || out == NULL) return false;
    memset(out, 0, sizeof(*out));
    out->accepted = wr_u8(&r);
    out->assigned_slot = wr_u8(&r);
    out->assigned_color = wr_u8(&r);
    out->occupied_color_mask = wr_u8(&r);
    out->world = wr_u16(&r);
    out->level = wr_u16(&r);
    out->epoch = wr_u32(&r);
    out->team_lives = wr_i16(&r);
    out->team_tings = wr_u8(&r);
    out->fin_boss_mask = wr_u16(&r);
    out->ray_evts_mask = wr_u16(&r);
    out->in_world_map = wr_u8(&r);
    return !r.underflow;
}

size_t coop_encode_player_pose(const coop_player_pose_t* msg, uint8_t* out, size_t cap) {
    wire_writer_t w = { out, cap, 0u, false };
    if (msg == NULL || out == NULL) return 0u;
    ww_u8(&w, msg->slot);
    ww_u8(&w, msg->occupied);
    ww_u8(&w, msg->lifecycle);
    ww_u8(&w, msg->color_id);
    ww_u32(&w, msg->tick);
    ww_i16(&w, msg->x);
    ww_i16(&w, msg->y);
    ww_i16(&w, msg->speed_x);
    ww_i16(&w, msg->speed_y);
    ww_u8(&w, msg->main_etat);
    ww_u8(&w, msg->sub_etat);
    ww_u8(&w, msg->anim_index);
    ww_u8(&w, msg->anim_frame);
    ww_u16(&w, msg->scale);
    ww_u16(&w, msg->flags);
    ww_u8(&w, msg->hp);
    ww_u8(&w, msg->max_hp);
    ww_i16(&w, msg->follow_id);
    ww_i16(&w, msg->ring_id);
    ww_i16(&w, msg->cam_x);
    ww_i16(&w, msg->cam_y);
    ww_u8(&w, msg->fist_active);
    ww_u8(&w, msg->fist_sub_etat);
    ww_u8(&w, msg->fist_flip_x);
    ww_u8(&w, msg->fist_anim_index);
    ww_u8(&w, msg->fist_anim_frame);
    ww_u8(&w, msg->fist_damage);
    ww_i16(&w, msg->fist_x);
    ww_i16(&w, msg->fist_y);
    ww_i16(&w, msg->fist_speed_x);
    ww_i16(&w, msg->start_plat_id);
    ww_i16(&w, msg->start_plat_x);
    ww_i16(&w, msg->start_plat_y);
    ww_u8(&w, msg->start_plat_anim_index);
    ww_u8(&w, msg->start_plat_anim_frame);
    ww_u8(&w, msg->start_plat_flip_x);
    ww_i16(&w, msg->shadow_x);
    ww_i16(&w, msg->shadow_y);
    ww_u8(&w, msg->shadow_anim_index);
    ww_u8(&w, msg->shadow_anim_frame);
    ww_u8(&w, msg->shadow_flags);
    ww_u16(&w, msg->shadow_scale);
    return w.overflow ? 0u : w.pos;
}

bool coop_decode_player_pose(const uint8_t* in, size_t len, coop_player_pose_t* out) {
    wire_reader_t r = { in, len, 0u, false };
    if (in == NULL || out == NULL) return false;
    memset(out, 0, sizeof(*out));
    out->slot = wr_u8(&r);
    out->occupied = wr_u8(&r);
    out->lifecycle = wr_u8(&r);
    out->color_id = wr_u8(&r);
    out->tick = wr_u32(&r);
    out->x = wr_i16(&r);
    out->y = wr_i16(&r);
    out->speed_x = wr_i16(&r);
    out->speed_y = wr_i16(&r);
    out->main_etat = wr_u8(&r);
    out->sub_etat = wr_u8(&r);
    out->anim_index = wr_u8(&r);
    out->anim_frame = wr_u8(&r);
    out->scale = wr_u16(&r);
    out->flags = wr_u16(&r);
    out->hp = wr_u8(&r);
    out->max_hp = wr_u8(&r);
    out->follow_id = wr_i16(&r);
    out->ring_id = wr_i16(&r);
    out->cam_x = wr_i16(&r);
    out->cam_y = wr_i16(&r);
    out->fist_active = wr_u8(&r);
    out->fist_sub_etat = wr_u8(&r);
    out->fist_flip_x = wr_u8(&r);
    out->fist_anim_index = wr_u8(&r);
    out->fist_anim_frame = wr_u8(&r);
    out->fist_damage = wr_u8(&r);
    out->fist_x = wr_i16(&r);
    out->fist_y = wr_i16(&r);
    out->fist_speed_x = wr_i16(&r);
    out->start_plat_id = wr_i16(&r);
    out->start_plat_x = wr_i16(&r);
    out->start_plat_y = wr_i16(&r);
    out->start_plat_anim_index = wr_u8(&r);
    out->start_plat_anim_frame = wr_u8(&r);
    out->start_plat_flip_x = wr_u8(&r);
    out->shadow_x = wr_i16(&r);
    out->shadow_y = wr_i16(&r);
    out->shadow_anim_index = wr_u8(&r);
    out->shadow_anim_frame = wr_u8(&r);
    out->shadow_flags = wr_u8(&r);
    out->shadow_scale = wr_u16(&r);
    return !r.underflow;
}

size_t coop_encode_world_header(const coop_world_header_t* msg, uint8_t* out, size_t cap) {
    wire_writer_t w = { out, cap, 0u, false };
    if (msg == NULL || out == NULL) return 0u;
    ww_u32(&w, msg->tick);
    ww_u32(&w, msg->epoch);
    ww_u32(&w, msg->map_time);
    ww_u16(&w, msg->world);
    ww_u16(&w, msg->level);
    ww_u16(&w, msg->flags);
    ww_i16(&w, msg->team_lives);
    ww_u8(&w, msg->team_tings);
    ww_u8(&w, msg->occupied_color_mask);
    ww_u16(&w, msg->fin_boss_mask);
    ww_u16(&w, msg->ray_evts_mask);
    ww_u8(&w, msg->boss_phase);
    ww_u8(&w, msg->boss_hp);
    ww_u8(&w, msg->boss_max_hp);
    ww_u8(&w, msg->sax_saved_hp);
    ww_i16(&w, msg->boss_scroll_start_x);
    ww_i16(&w, msg->boss_scroll_end_x);
    ww_i16(&w, msg->boss_scroll_start_y);
    ww_i16(&w, msg->boss_scroll_end_y);
    ww_i16(&w, msg->checkpoint_obj_id);
    ww_i16(&w, msg->pixels_enfonce);
    ww_i16(&w, msg->env_scroll_end_y);
    ww_u8(&w, msg->world_map_node);
    ww_u8(&w, msg->world_map_dir);
    ww_i16(&w, msg->world_map_x);
    ww_i16(&w, msg->world_map_y);
    ww_i16(&w, msg->world_map_cam_x);
    ww_i16(&w, msg->world_map_cam_y);
    ww_i16(&w, msg->world_map_jum_x);
    ww_i16(&w, msg->world_map_jum_y);
    ww_u16(&w, msg->world_map_jum_amp);
    ww_u8(&w, msg->world_map_jum_r);
    ww_u8(&w, msg->world_map_jum_auto);
    ww_bytes(&w, msg->world_map_state, COOP_MAX_WORLD_NODES);
    ww_bytes(&w, msg->world_map_cages, COOP_MAX_WORLD_NODES);
    return w.overflow ? 0u : w.pos;
}

bool coop_decode_world_header(const uint8_t* in, size_t len, coop_world_header_t* out) {
    wire_reader_t r = { in, len, 0u, false };
    if (in == NULL || out == NULL) return false;
    memset(out, 0, sizeof(*out));
    out->tick = wr_u32(&r);
    out->epoch = wr_u32(&r);
    out->map_time = wr_u32(&r);
    out->world = wr_u16(&r);
    out->level = wr_u16(&r);
    out->flags = wr_u16(&r);
    out->team_lives = wr_i16(&r);
    out->team_tings = wr_u8(&r);
    out->occupied_color_mask = wr_u8(&r);
    out->fin_boss_mask = wr_u16(&r);
    out->ray_evts_mask = wr_u16(&r);
    out->boss_phase = wr_u8(&r);
    out->boss_hp = wr_u8(&r);
    out->boss_max_hp = wr_u8(&r);
    out->sax_saved_hp = wr_u8(&r);
    out->boss_scroll_start_x = wr_i16(&r);
    out->boss_scroll_end_x = wr_i16(&r);
    out->boss_scroll_start_y = wr_i16(&r);
    out->boss_scroll_end_y = wr_i16(&r);
    out->checkpoint_obj_id = wr_i16(&r);
    out->pixels_enfonce = wr_i16(&r);
    out->env_scroll_end_y = wr_i16(&r);
    out->world_map_node = wr_u8(&r);
    out->world_map_dir = wr_u8(&r);
    out->world_map_x = wr_i16(&r);
    out->world_map_y = wr_i16(&r);
    out->world_map_cam_x = wr_i16(&r);
    out->world_map_cam_y = wr_i16(&r);
    out->world_map_jum_x = wr_i16(&r);
    out->world_map_jum_y = wr_i16(&r);
    out->world_map_jum_amp = wr_u16(&r);
    out->world_map_jum_r = wr_u8(&r);
    out->world_map_jum_auto = wr_u8(&r);
    wr_bytes(&r, out->world_map_state, COOP_MAX_WORLD_NODES);
    wr_bytes(&r, out->world_map_cages, COOP_MAX_WORLD_NODES);
    return !r.underflow;
}

size_t coop_encode_world_objs(uint32_t tick, uint32_t epoch, uint8_t full_sync,
                              const coop_obj_wire_t* objs, uint8_t count,
                              uint8_t* out, size_t cap) {
    wire_writer_t w = { out, cap, 0u, false };
    if (out == NULL || (count > 0u && objs == NULL) || count > COOP_OBJS_MAX_PER_PACKET) {
        return 0u;
    }
    ww_u32(&w, tick);
    ww_u32(&w, epoch);
    ww_u8(&w, full_sync);
    ww_u8(&w, count);
    for (uint8_t i = 0u; i < count; ++i) {
        const coop_obj_wire_t* o = &objs[i];
        ww_i16(&w, o->id);
        ww_u16(&w, o->type);
        ww_i16(&w, o->x);
        ww_i16(&w, o->y);
        ww_i16(&w, o->speed_x);
        ww_i16(&w, o->speed_y);
        ww_u8(&w, o->main_etat);
        ww_u8(&w, o->sub_etat);
        ww_u8(&w, o->anim_index);
        ww_u8(&w, o->anim_frame);
        ww_u8(&w, o->hit_points);
        ww_u8(&w, o->display_prio);
        ww_u16(&w, o->scale);
        ww_u16(&w, o->flags_packed);
        ww_i16(&w, o->follow_id);
        ww_i16(&w, o->follow_x);
        ww_i16(&w, o->follow_y);
        ww_u8(&w, o->follow_sprite);
        ww_i8(&w, o->offset_hy);
        ww_i16(&w, o->param);
        ww_i16(&w, o->link);
        ww_i16(&w, o->iframes_timer);
        ww_u8(&w, o->timer);
        ww_u8(&w, o->config);
    }
    return w.overflow ? 0u : w.pos;
}

bool coop_decode_world_objs(const uint8_t* in, size_t len,
                            uint32_t* out_tick, uint32_t* out_epoch,
                            uint8_t* out_full_sync,
                            coop_obj_wire_t* out_objs, uint8_t max_objs,
                            uint8_t* out_count) {
    wire_reader_t r = { in, len, 0u, false };
    if (in == NULL || out_objs == NULL || out_count == NULL) return false;
    uint32_t tick = wr_u32(&r);
    uint32_t epoch = wr_u32(&r);
    uint8_t full_sync = wr_u8(&r);
    uint8_t count = wr_u8(&r);
    if (r.underflow || count > max_objs) return false;
    for (uint8_t i = 0u; i < count; ++i) {
        coop_obj_wire_t* o = &out_objs[i];
        o->id = wr_i16(&r);
        o->type = wr_u16(&r);
        o->x = wr_i16(&r);
        o->y = wr_i16(&r);
        o->speed_x = wr_i16(&r);
        o->speed_y = wr_i16(&r);
        o->main_etat = wr_u8(&r);
        o->sub_etat = wr_u8(&r);
        o->anim_index = wr_u8(&r);
        o->anim_frame = wr_u8(&r);
        o->hit_points = wr_u8(&r);
        o->display_prio = wr_u8(&r);
        o->scale = wr_u16(&r);
        o->flags_packed = wr_u16(&r);
        o->follow_id = wr_i16(&r);
        o->follow_x = wr_i16(&r);
        o->follow_y = wr_i16(&r);
        o->follow_sprite = wr_u8(&r);
        o->offset_hy = wr_i8(&r);
        o->param = wr_i16(&r);
        o->link = wr_i16(&r);
        o->iframes_timer = wr_i16(&r);
        o->timer = wr_u8(&r);
        o->config = wr_u8(&r);
    }
    if (r.underflow) return false;
    if (out_tick != NULL) *out_tick = tick;
    if (out_epoch != NULL) *out_epoch = epoch;
    if (out_full_sync != NULL) *out_full_sync = full_sync;
    *out_count = count;
    return true;
}

size_t coop_encode_client_event(const coop_client_event_t* msg, uint8_t* out, size_t cap) {
    wire_writer_t w = { out, cap, 0u, false };
    if (msg == NULL || out == NULL) return 0u;
    ww_u8(&w, msg->kind);
    ww_u8(&w, msg->flags);
    ww_i16(&w, msg->obj_id);
    ww_i16(&w, msg->sprite_id);
    ww_i16(&w, msg->x);
    ww_i16(&w, msg->y);
    ww_i16(&w, msg->speed_x);
    ww_i16(&w, msg->speed_y);
    ww_i16(&w, msg->ray_x);
    ww_i16(&w, msg->ray_y);
    ww_u8(&w, msg->damage);
    ww_u8(&w, msg->charge);
    ww_u8(&w, msg->arg);
    return w.overflow ? 0u : w.pos;
}

bool coop_decode_client_event(const uint8_t* in, size_t len, coop_client_event_t* out) {
    wire_reader_t r = { in, len, 0u, false };
    if (in == NULL || out == NULL) return false;
    memset(out, 0, sizeof(*out));
    out->kind = wr_u8(&r);
    out->flags = wr_u8(&r);
    out->obj_id = wr_i16(&r);
    out->sprite_id = wr_i16(&r);
    out->x = wr_i16(&r);
    out->y = wr_i16(&r);
    out->speed_x = wr_i16(&r);
    out->speed_y = wr_i16(&r);
    out->ray_x = wr_i16(&r);
    out->ray_y = wr_i16(&r);
    out->damage = wr_u8(&r);
    out->charge = wr_u8(&r);
    out->arg = wr_u8(&r);
    return !r.underflow;
}

size_t coop_encode_host_event(const coop_host_event_t* msg, uint8_t* out, size_t cap) {
    wire_writer_t w = { out, cap, 0u, false };
    if (msg == NULL || out == NULL) return 0u;
    ww_u8(&w, msg->kind);
    ww_u8(&w, msg->slot);
    ww_u8(&w, msg->arg_u8);
    ww_u8(&w, msg->arg2_u8);
    ww_u32(&w, msg->epoch);
    ww_i16(&w, msg->a);
    ww_i16(&w, msg->b);
    ww_i16(&w, msg->c);
    ww_u16(&w, msg->mask);
    return w.overflow ? 0u : w.pos;
}

bool coop_decode_host_event(const uint8_t* in, size_t len, coop_host_event_t* out) {
    wire_reader_t r = { in, len, 0u, false };
    if (in == NULL || out == NULL) return false;
    memset(out, 0, sizeof(*out));
    out->kind = wr_u8(&r);
    out->slot = wr_u8(&r);
    out->arg_u8 = wr_u8(&r);
    out->arg2_u8 = wr_u8(&r);
    out->epoch = wr_u32(&r);
    out->a = wr_i16(&r);
    out->b = wr_i16(&r);
    out->c = wr_i16(&r);
    out->mask = wr_u16(&r);
    return !r.underflow;
}

bool coop_obj_wire_equal(const coop_obj_wire_t* a, const coop_obj_wire_t* b) {
    return a->id == b->id &&
           a->type == b->type &&
           a->x == b->x &&
           a->y == b->y &&
           a->speed_x == b->speed_x &&
           a->speed_y == b->speed_y &&
           a->main_etat == b->main_etat &&
           a->sub_etat == b->sub_etat &&
           a->anim_index == b->anim_index &&
           a->anim_frame == b->anim_frame &&
           a->hit_points == b->hit_points &&
           a->display_prio == b->display_prio &&
           a->scale == b->scale &&
           a->flags_packed == b->flags_packed &&
           a->follow_id == b->follow_id &&
           a->follow_x == b->follow_x &&
           a->follow_y == b->follow_y &&
           a->follow_sprite == b->follow_sprite &&
           a->offset_hy == b->offset_hy &&
           a->param == b->param &&
           a->link == b->link &&
           a->iframes_timer == b->iframes_timer &&
           a->timer == b->timer &&
           a->config == b->config;
}
