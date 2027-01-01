/* Clean multi-player targeting & shadow-ray proxy helpers for Host simulation.
   Unity-included from rayverse.c after vanilla engine modules. */

#include "coop_internal.h"

typedef struct coop_target_saved_t {
    bool active;
    uint8_t slot;
    obj_t ray_saved;
    s16 zdc_x, zdc_y, zdc_w, zdc_h;
    s16 xmap_saved, ymap_saved;
    s16 ray_mode_saved;
    s16 ray_wind_saved;
    s16 decalage_saved;
    s16 jump_time_saved;
    u8 button_released_saved;
    u8 poing_active, poing_charging, poing_returning;
    u8 tiny_saved;
    obj_t poing_obj_saved;
    bool poing_obj_modified;
    obj_t* target_obj;
} coop_target_saved_t;

_Static_assert(sizeof(coop_target_saved_t) <= 1024, "coop_target_saved_t fits stack buffer");

static bool coop_slot_is_alive_for_target(uint8_t slot) {
    if (slot == 0u) {
        return ray.flags.alive && g_coop.local_lifecycle == COOP_LIFE_ALIVE;
    }
    if (slot >= COOP_MAX_PLAYERS) return false;
    const coop_player_pose_t* p = &g_coop.players[slot];
    if (!p->occupied || p->lifecycle != COOP_LIFE_ALIVE) return false;
    if ((p->flags & COOP_POSE_FLAG_ALIVE) == 0u) return false;
    return true;
}

static void coop_fill_shadow_ray(uint8_t slot, obj_t* out_ray) {
    const coop_player_pose_t* p = &g_coop.players[slot];
    *out_ray = ray;
    out_ray->x = p->x;
    out_ray->y = p->y;
    out_ray->speed_x = p->speed_x;
    out_ray->speed_y = p->speed_y;
    out_ray->main_etat = p->main_etat;
    out_ray->sub_etat = p->sub_etat;
    out_ray->anim_index = p->anim_index;
    out_ray->anim_frame = p->anim_frame;
    out_ray->scale = p->scale;
    out_ray->flags.flip_x = (p->flags & COOP_POSE_FLAG_FLIP_X) != 0u;
    out_ray->flags.alive = (p->flags & COOP_POSE_FLAG_ALIVE) != 0u;
    out_ray->is_active = (p->flags & COOP_POSE_FLAG_ACTIVE) != 0u ? 1 : 0;
    out_ray->hit_points = p->hp;
    out_ray->follow_id = p->follow_id;
    out_ray->screen_x = (s16)(p->x - p->cam_x + 8);
    out_ray->screen_y = (s16)(p->y - p->cam_y);
}

static void coop_push_guest_slot(uint8_t slot, coop_target_saved_t* saved) {
    const coop_player_pose_t* p = &g_coop.players[slot];
    saved->active = true;
    saved->slot = slot;
    saved->ray_saved = ray;
    saved->zdc_x = ray_zdc_x;
    saved->zdc_y = ray_zdc_y;
    saved->zdc_w = ray_zdc_w;
    saved->zdc_h = ray_zdc_h;
    saved->xmap_saved = xmap;
    saved->ymap_saved = ymap;
    saved->ray_mode_saved = ray_mode;
    saved->ray_wind_saved = ray_wind_force;
    saved->decalage_saved = decalage_en_cours;
    saved->jump_time_saved = jump_time;
    saved->button_released_saved = button_released;
    saved->poing_active = poing.is_active;
    saved->poing_charging = poing.is_charging;
    saved->poing_returning = poing.is_returning;
    saved->tiny_saved = RayEvts.tiny;
    saved->poing_obj_modified = false;
    saved->target_obj = NULL;

    coop_fill_shadow_ray(slot, &ray);
    xmap = p->cam_x;
    ymap = p->cam_y;
    RayEvts.tiny = (p->flags & COOP_POSE_FLAG_TINY) != 0u ? 1 : 0;
    if (p->flags & COOP_POSE_FLAG_ON_MS) {
        ray_mode = MODE_2_RAY_ON_MS;
    } else {
        ray_mode = MODE_1_RAYMAN;
    }
    poing.is_active = p->fist_active;
    poing.is_charging = 0;
    poing.is_returning = 0;
    if (p->fist_active && poing_obj != NULL) {
        saved->poing_obj_saved = *poing_obj;
        saved->poing_obj_modified = true;
        poing_obj->x = p->fist_x;
        poing_obj->y = p->fist_y;
        poing_obj->speed_x = p->fist_speed_x;
        poing_obj->flags.flip_x = p->fist_flip_x != 0u;
        poing_obj->is_active = 1;
        poing_obj->flags.alive = 1;
        calc_obj_pos(poing_obj);
    }
    GET_RAY_ZDC(&ray, &ray_zdc_x, &ray_zdc_y, &ray_zdc_w, &ray_zdc_h);
}

static uint8_t s_wizard_owner_slot = 0u;

static void coop_pop_guest_slot(coop_target_saved_t* saved) {
    if (saved == NULL || !saved->active) return;
    bool wizard_set_hurtbyfist = (saved->target_obj != NULL &&
                                  saved->target_obj->type == TYPE_5_WIZARD1 &&
                                  ray.flags.hurtbyfist != 0);
    if (saved->target_obj != NULL && saved->target_obj->type == TYPE_5_WIZARD1 &&
        saved->target_obj->sub_etat >= 2 && saved->target_obj->sub_etat <= 5) {
        s_wizard_owner_slot = saved->slot;
    }
    ray = saved->ray_saved;
    if (wizard_set_hurtbyfist) {
        ray.flags.hurtbyfist = 1;
    }
    ray_zdc_x = saved->zdc_x;
    ray_zdc_y = saved->zdc_y;
    ray_zdc_w = saved->zdc_w;
    ray_zdc_h = saved->zdc_h;
    xmap = saved->xmap_saved;
    ymap = saved->ymap_saved;
    ray_mode = saved->ray_mode_saved;
    ray_wind_force = saved->ray_wind_saved;
    decalage_en_cours = saved->decalage_saved;
    jump_time = saved->jump_time_saved;
    button_released = saved->button_released_saved;
    poing.is_active = saved->poing_active;
    poing.is_charging = saved->poing_charging;
    poing.is_returning = saved->poing_returning;
    RayEvts.tiny = saved->tiny_saved;
    if (saved->poing_obj_modified && poing_obj != NULL) {
        *poing_obj = saved->poing_obj_saved;
    }
    if (saved->target_obj != NULL) {
        calc_obj_pos(saved->target_obj);
        saved->target_obj = NULL;
    }
    saved->active = false;
}

bool coop_any_player_following(int16_t obj_id) {
    if (obj_id < 0) return false;
    if (ray.follow_id == obj_id && g_coop.local_lifecycle == COOP_LIFE_ALIVE) {
        return true;
    }
    if (!coop_is_host()) return false;
    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        if (coop_slot_is_alive_for_target(s) && g_coop.players[s].follow_id == obj_id) {
            return true;
        }
    }
    return false;
}

int16_t coop_count_riders_on(int16_t obj_id) {
    int16_t count = 0;
    if (obj_id < 0) return 0;
    if (ray.follow_id == obj_id && g_coop.local_lifecycle == COOP_LIFE_ALIVE) {
        ++count;
    }
    if (!coop_is_host()) return count;
    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        if (coop_slot_is_alive_for_target(s) && g_coop.players[s].follow_id == obj_id) {
            ++count;
        }
    }
    return count;
}

bool coop_any_player_near(int16_t x, int16_t y, int16_t rx, int16_t ry) {
    if (coop_slot_is_alive_for_target(0u)) {
        int32_t px = (int32_t)ray.x + ray.offset_bx;
        int32_t py = (int32_t)ray.y + ray.offset_by;
        if (Abs(px - x) <= rx && Abs(py - y) <= ry) return true;
    }
    if (!coop_is_host()) return false;
    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        if (!coop_slot_is_alive_for_target(s)) continue;
        int32_t px = (int32_t)g_coop.players[s].x + ray.offset_bx;
        int32_t py = (int32_t)g_coop.players[s].y + ray.offset_by;
        if (Abs(px - x) <= rx && Abs(py - y) <= ry) return true;
    }
    return false;
}

static int64_t dist_sq_to_slot(const obj_t* obj, uint8_t slot) {
    int32_t ox = (int32_t)obj->x + obj->offset_bx;
    int32_t oy = (int32_t)obj->y + obj->offset_by;
    int32_t px, py;
    if (slot == 0u) {
        px = (int32_t)ray.x + ray.offset_bx;
        py = (int32_t)ray.y + ray.offset_by;
    } else {
        px = (int32_t)g_coop.players[slot].x + ray.offset_bx;
        py = (int32_t)g_coop.players[slot].y + ray.offset_by;
    }
    int64_t dx = (int64_t)(ox - px);
    int64_t dy = (int64_t)(oy - py);
    return dx * dx + dy * dy;
}

static uint8_t coop_pick_target_slot_for_obj(const obj_t* obj) {
    if (obj == NULL) return 0u;

    /* 1. First-contact rider priority: whoever landed on this object first (plum in water,
          moving platform, mount, etc.) keeps control until they step off or die/bubble. */
    if (obj->id >= 0 && (uint16_t)obj->id < COOP_MAX_LEVEL_OBJECTS) {
        int8_t owner = g_coop.rider_owner[obj->id];
        if (owner >= 0 && owner < (int8_t)COOP_MAX_PLAYERS) {
            uint8_t os = (uint8_t)owner;
            bool still_riding = (os == 0u)
                ? (ray.follow_id == obj->id && coop_slot_is_alive_for_target(0u))
                : (coop_slot_is_alive_for_target(os) && g_coop.players[os].follow_id == obj->id);
            if (still_riding) {
                return os;
            }
            g_coop.rider_owner[obj->id] = -1;
        }
        if (ray.follow_id == obj->id && coop_slot_is_alive_for_target(0u)) {
            g_coop.rider_owner[obj->id] = 0;
            return 0u;
        }
        for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
            if (coop_slot_is_alive_for_target(s) && g_coop.players[s].follow_id == obj->id) {
                g_coop.rider_owner[obj->id] = (int8_t)s;
                return s;
            }
        }
    }

    /* 2. Boss target lock with hysteresis so bosses commit to an attack cleanly
          while still engaging all living players fairly. */
    bool is_boss = (flags[obj->type] & flags0_0x80_boss) != 0;
    if (is_boss) {
        if (g_coop.boss_target_lock_ticks > 0u &&
            coop_slot_is_alive_for_target(g_coop.boss_target_slot)) {
            return g_coop.boss_target_slot;
        }
        /* Pick among alive players, rotating when lock expires so boss doesn't tunnel one player */
        uint8_t alive_slots[COOP_MAX_PLAYERS];
        uint8_t alive_count = 0u;
        for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
            if (coop_slot_is_alive_for_target(s)) {
                alive_slots[alive_count++] = s;
            }
        }
        if (alive_count == 0u) return 0u;
        if (alive_count == 1u) {
            g_coop.boss_target_slot = alive_slots[0];
        } else {
            /* Prefer nearest if far away (wake-up / chase); when both are close, alternate fairly */
            uint8_t nearest = alive_slots[0];
            int64_t best_d2 = dist_sq_to_slot(obj, nearest);
            for (uint8_t i = 1u; i < alive_count; ++i) {
                int64_t d2 = dist_sq_to_slot(obj, alive_slots[i]);
                if (d2 < best_d2) {
                    best_d2 = d2;
                    nearest = alive_slots[i];
                }
            }
            /* If another alive player is also within arena distance (360px), pick pseudo-randomly */
            uint8_t arena_slots[COOP_MAX_PLAYERS];
            uint8_t arena_count = 0u;
            for (uint8_t i = 0u; i < alive_count; ++i) {
                if (dist_sq_to_slot(obj, alive_slots[i]) <= (int64_t)360 * 360) {
                    arena_slots[arena_count++] = alive_slots[i];
                }
            }
            if (arena_count > 1u) {
                uint8_t pick = (uint8_t)((g_coop.tick / 90u + obj->id) % arena_count);
                g_coop.boss_target_slot = arena_slots[pick];
            } else {
                g_coop.boss_target_slot = nearest;
            }
        }
        g_coop.boss_target_lock_ticks = 90u;
        return g_coop.boss_target_slot;
    }

    /* 3. General enemy/object: nearest alive connected player. */
    uint8_t best_slot = 0u;
    int64_t best_d2 = INT64_MAX;
    bool found = false;
    for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
        if (!coop_slot_is_alive_for_target(s)) continue;
        int64_t d2 = dist_sq_to_slot(obj, s);
        if (!found || d2 < best_d2) {
            found = true;
            best_d2 = d2;
            best_slot = s;
        }
    }
    return best_slot;
}

bool coop_host_push_target_for_obj(void* obj_ptr, void* saved_state_buf) {
    obj_t* obj = (obj_t*)obj_ptr;
    coop_target_saved_t* saved = (coop_target_saved_t*)saved_state_buf;
    if (saved == NULL) return false;
    saved->active = false;
    if (!coop_is_host() || obj == NULL) return false;
    if (coop_client_owns_object_type(obj->type)) return false;

    /* Photographer checkpoint: never swap away from Host while a photo is in progress or
       finishing (so ray.is_active = 1 always restores real Host), and allow any standing Guest
       in the photo trigger box to trigger the shared checkpoint without hiding Host! */
    if (obj->type == TYPE_21_PHOTOGRAPHE) {
        if (!ray.is_active || obj->sub_etat == 1 || obj->timer != 0) {
            return false;
        }
        if (coop_slot_is_alive_for_target(0u) &&
            inter_box(obj->x + 42, obj->y + 48, 5, 15,
                      ray_zdc_x, ray_zdc_y, ray_zdc_w, ray_zdc_h)) {
            return false;
        }
        for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
            if (!coop_slot_is_alive_for_target(s)) continue;
            const coop_player_pose_t* p = &g_coop.players[s];
            if (p->main_etat != 0u || p->sub_etat != 0u || (p->flags & COOP_POSE_FLAG_TINY) != 0u) {
                continue;
            }
            coop_push_guest_slot(s, saved);
            if (inter_box(obj->x + 42, obj->y + 48, 5, 15,
                          ray_zdc_x, ray_zdc_y, ray_zdc_w, ray_zdc_h)) {
                SET_DETECT_ZONE_FLAG(obj);
                return true;
            }
            coop_pop_guest_slot(saved);
        }
        return false;
    }

    /* Cymbals: never swap away from Host while Host is hidden inside the cymbal bell */
    if ((obj->type == TYPE_81_CYMBALE || obj->type == TYPE_169_CYMBAL2) &&
        !ray.is_active && ray.follow_id == obj->id) {
        return false;
    }

    /* Trumpet wind mutates global ray_wind_force & decalage_en_cours directly for the local
       player; keep real Host targeted during DO_TRP_COMMAND (Clients apply exact vanilla
       trompetteWind() locally, and ZDD triggering checks all players). */
    if (obj->type == TYPE_70_TROMPETTE) {
        return false;
    }

    /* Magician (bonus level gate): allow Host OR any Guest to trigger it like vanilla,
       but lock the target once the cutscene (sub_etat 2..5) starts so another player jumping
       nearby can never steal focus or reset sub_etat (leaving Host frozen in main_etat=3),
       and always keep the 200-frame post-bonus cooldown (sub_etat 11 / hurtbyfist) on Host. */
    if (obj->type == TYPE_5_WIZARD1) {
        if (obj->sub_etat == 11 || ray.flags.hurtbyfist) {
            s_wizard_owner_slot = 0u;
            return false;
        }
        if (obj->sub_etat >= 2 && obj->sub_etat <= 5) {
            if (s_wizard_owner_slot == 0u || s_wizard_owner_slot >= COOP_MAX_PLAYERS) {
                return false;
            }
            coop_push_guest_slot(s_wizard_owner_slot, saved);
            /* Keep main_etat=3 pinned during guest-triggered cutscene so TEST_WIZARD finishes */
            ray.main_etat = 3;
            saved->target_obj = obj;
            calc_obj_pos(obj);
            return true;
        }
        s_wizard_owner_slot = 0u;
        if (coop_slot_is_alive_for_target(0u) && dist_sq_to_slot(obj, 0u) <= (int64_t)90 * 90) {
            return false;
        }
        uint8_t best_guest = 0u;
        int64_t best_d2 = (int64_t)90 * 90 + 1;
        for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
            if (!coop_slot_is_alive_for_target(s)) continue;
            int64_t d2 = dist_sq_to_slot(obj, s);
            if (d2 < best_d2) {
                best_d2 = d2;
                best_guest = s;
            }
        }
        if (best_guest == 0u) return false;
        coop_push_guest_slot(best_guest, saved);
        saved->target_obj = obj;
        calc_obj_pos(obj);
        return true;
    }

    uint8_t slot;
    if (obj->type == TYPE_212_DARK && corde_dark_obj_id != -1 && obj->main_etat == 0 &&
        obj->sub_etat >= 26 && obj->sub_etat <= 29) {
        /* Mr Dark's fist rope (phase 1) reacts to whoever comes near the rope, so target the
           player nearest the rope rather than nearest Mr Dark */
        const obj_t* rope = &level.objects[corde_dark_obj_id];
        slot = 0u;
        int64_t best_d2 = -1;
        for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
            if (!coop_slot_is_alive_for_target(s)) continue;
            int64_t d2 = dist_sq_to_slot(rope, s);
            if (best_d2 < 0 || d2 < best_d2) {
                best_d2 = d2;
                slot = s;
            }
        }
    } else {
        slot = coop_pick_target_slot_for_obj(obj);
    }
    if (slot == 0u) return false;

    coop_push_guest_slot(slot, saved);
    saved->target_obj = obj;
    calc_obj_pos(obj);
    return true;
}

void coop_host_pop_target_for_obj(void* saved_state_buf) {
    coop_target_saved_t* saved = (coop_target_saved_t*)saved_state_buf;
    coop_pop_guest_slot(saved);
}

void coop_host_update_detect_zone_all_players(void* obj_ptr) {
    obj_t* obj = (obj_t*)obj_ptr;
    if (obj == NULL) return;
    if (!coop_is_host() || obj->type == TYPE_153_FEE) {
        SET_DETECT_ZONE_FLAG(obj);
        return;
    }
    if (obj->type == TYPE_5_WIZARD1) {
        if (obj->sub_etat == 11 || ray.flags.hurtbyfist) {
            SET_DETECT_ZONE_FLAG(obj);
            return;
        }
        if (obj->sub_etat >= 2 && obj->sub_etat <= 5) {
            obj->detect_zone_flag = 1;
            return;
        }
    }

    u8 prev_flag = obj->detect_zone_flag;
    if (coop_slot_is_alive_for_target(0u)) {
        SET_DETECT_ZONE_FLAG(obj);
        if (obj->detect_zone_flag != 0) {
            return;
        }
    }

    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        if (!coop_slot_is_alive_for_target(s)) continue;
        coop_target_saved_t saved;
        obj->detect_zone_flag = prev_flag;
        coop_push_guest_slot(s, &saved);
        SET_DETECT_ZONE_FLAG(obj);
        coop_pop_guest_slot(&saved);
        if (obj->detect_zone_flag != 0) {
            return;
        }
    }

    obj->detect_zone_flag = 0;
}

void coop_host_do_ray_in_zone_all_players(void* obj_ptr) {
    obj_t* obj = (obj_t*)obj_ptr;
    if (obj == NULL) return;

    /* Always check local host Rayman first (or solo) */
    if (!coop_is_host() || obj->type == TYPE_153_FEE) {
        if (OBJ_IN_ZONE(obj)) {
            ObjectsFonctions[obj->type].rayman_in_zone(obj);
        }
        return;
    }

    /* coop_host_update_detect_zone_all_players() already advanced detect_zone_flag for this tick
       (0->1 on entry, 1->2 on stay). Feed the pre-tick value into SET_DETECT_ZONE_FLAG per player
       so entry-only ZDD types (BADGUY2/3, LIDOLPINK: detect_zone_flag == 1) fire on exact entry
       and continuous ZDD types (TROMPETTE, CHASSEUR, etc.: != 0) fire for any player in zone! */
    u8 cur_flag = obj->detect_zone_flag;
    u8 test_seed = (cur_flag > 1u) ? (u8)(cur_flag - 1u) : 0u;
    if (coop_slot_is_alive_for_target(0u)) {
        obj->detect_zone_flag = test_seed;
        SET_DETECT_ZONE_FLAG(obj);
        if (OBJ_IN_ZONE(obj)) {
            ObjectsFonctions[obj->type].rayman_in_zone(obj);
        }
    }

    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        if (!coop_slot_is_alive_for_target(s)) continue;
        coop_target_saved_t saved;
        obj->detect_zone_flag = test_seed;
        coop_push_guest_slot(s, &saved);
        SET_DETECT_ZONE_FLAG(obj);
        if (OBJ_IN_ZONE(obj)) {
            ObjectsFonctions[obj->type].rayman_in_zone(obj);
        }
        coop_pop_guest_slot(&saved);
    }

    obj->detect_zone_flag = cur_flag;
}

void coop_host_sync_sax_saved_hp_before_exit(void) {
    if (!coop_is_host() || level.objects == NULL) return;
    if (num_world == world_2_music && num_level == 15) {
        for (s16 i = 0; i < level.nb_objects; ++i) {
            if (level.objects[i].type == TYPE_180_SAXO2) {
                if (level.objects[i].hit_points > 0) {
                    Sax.saved_hp = level.objects[i].hit_points;
                }
                break;
            }
        }
    }
}
