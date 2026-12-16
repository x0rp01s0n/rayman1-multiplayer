/* Clean Rayman-Origins-style Bubble Respawn, Per-Player HP & Shared Team Lives.
   Unity-included from rayverse.c after vanilla engine modules. */

#include "coop_internal.h"

static s16 s_bubble_vx = 0;
static s16 s_bubble_vy = 0;
static s16 s_bubble_rx = 0;
static s16 s_bubble_ry = 0;

void coop_downgrade_local_fist(void) {
    /* Vanilla Rayman 1 fist tiers: normal 1,3,5; gold 8,10,12 */
    u8 s = poing.sub_etat;
    if (s >= 8u) {
        s = (u8)(s - 7u); /* strip gold */
    }
    if (s >= 5u) {
        s = 3u;
    } else if (s >= 3u) {
        s = 1u;
    } else {
        s = 1u;
    }
    poing.sub_etat = s;
    if (poing_obj != NULL) {
        poing_obj->init_sub_etat = s;
        poing_obj->sub_etat = s;
    }
    save1.poing_sub_etat = s;
    g_coop.bubble_skip_next_checkpoint_fist_downgrade = true;
}

void coop_apply_fist_upgrade_award(uint8_t sub_etat_hint) {
    /* Vanilla DoPoingPowerupRaymanCollision: sub_etat == 7 is Gold Fist, sub_etat == 14 is Speed Fist */
    u8 cur = poing_obj != NULL ? poing_obj->init_sub_etat : poing.sub_etat;
    if (sub_etat_hint == 7u) {
        if (RayEvts.poing) {
            switch (cur) {
                case 1: cur = 8; break;
                case 3: cur = 10; break;
                case 5: cur = 12; break;
                default: break;
            }
        } else {
            cur = 8;
        }
    } else if (sub_etat_hint == 14u) {
        if (RayEvts.poing) {
            switch (cur) {
                case 1: cur = 3; break;
                case 3:
                case 5: cur = 5; break;
                case 8: cur = 10; break;
                case 10:
                case 12: cur = 12; break;
                default: break;
            }
        } else {
            cur = 1;
        }
    }
    RayEvts.poing = 1;
    poing.sub_etat = cur;
    save1.poing_sub_etat = cur;
    if (poing_obj != NULL) {
        poing_obj->init_sub_etat = cur;
        if (!poing.is_active) {
            poing_obj->sub_etat = cur;
        }
    }
}

/* coop_bubble_geometry() is implemented in coop_render.c using exact sprite bounds. */

static bool coop_box_hits_circle(int32_t bx, int32_t by, int32_t bw, int32_t bh,
                                 int32_t cx, int32_t cy, int32_t r) {
    if (bw <= 0 || bh <= 0) return false;
    int32_t nearest_x = cx < bx ? bx : (cx > bx + bw ? bx + bw : cx);
    int32_t nearest_y = cy < by ? by : (cy > by + bh ? by + bh : cy);
    int32_t dx = cx - nearest_x;
    int32_t dy = cy - nearest_y;
    return dx * dx + dy * dy <= r * r;
}

static bool coop_bubble_moskito_chase_active(void) {
    return mst_scroll_obj_id >= 0 && scroll_x > 0;
}

obj_t* coop_skops_chase_obj(void) {
    if (num_world != world_5_cave || num_level != 10 || level.objects == NULL) return NULL;
    for (s16 i = 0; i < level.nb_objects; ++i) {
        obj_t* o = &level.objects[i];
        if (o->type == TYPE_150_SCORPION && o->flags.alive && o->is_active) return o;
    }
    return NULL;
}

/* Keep a bubble (and its revive spot) in front of Mr. Skops: behind him vanilla drains HP every
   frame, so a revive there would be an instant death loop. */
static int32_t coop_bubble_limit_skops(int32_t x) {
    obj_t* sko = coop_skops_chase_obj();
    if (sko == NULL) return x;
    int32_t max_x = (int32_t)sko->x + sko->offset_bx - 24;
    return x > max_x ? max_x : x;
}

static int32_t coop_bubble_limit_water_sprites(const obj_t* actor, int32_t x, int32_t y) {
    if (eau_obj_id < 0 || eau_obj_id + 3 >= level.nb_objects) return y;
    if (level.objects[eau_obj_id].type != TYPE_157_EAU ||
        level.objects[eau_obj_id].hit_points != 0) {
        return y;
    }
    int32_t cx, cy, r;
    coop_bubble_geometry(actor, &cx, &cy, &r);
    cx += x - actor->x;
    int32_t bottom_off = cy + r - actor->y;
    for (s16 i = eau_obj_id; i < eau_obj_id + 4; ++i) {
        obj_t* w = &level.objects[i];
        if (w->type != TYPE_157_EAU || !w->flags.alive || !w->is_active) continue;
        s16 lx, ly, lw, lh;
        GET_ANIM_POS(w, &lx, &ly, &lw, &lh);
        if (lw > 0 && lh > 0 && cx + r >= lx && cx - r < lx + lw) {
            if (y > ly - bottom_off) y = ly - bottom_off;
        }
    }
    return y;
}

static void coop_bubble_move_to(int32_t x, int32_t y) {
    bool free_cam = !scrollLocked && ray_mode != MODE_2_RAY_ON_MS && ray_mode != MODE_4_MORT_DE_RAYMAN_ON_MS;
    int32_t min_y = free_cam ? -Bloc_lim_H1 : scroll_start_y;
    int32_t max_y = free_cam ? ymapmax : scroll_end_y;
    int32_t min_x = scroll_start_x;
    int32_t max_x = scroll_end_x + SCREEN_WIDTH - 1;

    if (x < min_x - ray.offset_bx + 16) x = min_x - ray.offset_bx + 16;
    if (x > max_x - ray.offset_bx - 16) x = max_x - ray.offset_bx - 16;
    x = coop_bubble_limit_skops(x);
    y = coop_bubble_limit_water_sprites(&ray, x, y);
    if (y < min_y - ray.offset_by + 28) y = min_y - ray.offset_by + 28;
    if (y > max_y + SCREEN_HEIGHT - ray.offset_by - 8) y = max_y + SCREEN_HEIGHT - ray.offset_by - 8;

    ray.x = (s16)x;
    ray.y = (s16)y;

    int32_t cx = (int32_t)ray.x + ray.offset_bx;
    int32_t cy = (int32_t)ray.y + ray.offset_by - 18;
    if (coop_bubble_moskito_chase_active()) {
        int32_t clamped = MAX(xmap + 20, MIN(cx, xmap + SCREEN_WIDTH - 20));
        ray.x = (s16)(clamped - ray.offset_bx);
    } else if (cx < xmap + 60 || cx > xmap + SCREEN_WIDTH - 60) {
        int32_t target = cx < xmap + 60 ? cx - 60 : cx - SCREEN_WIDTH + 60;
        xmap = (s16)MAX(scroll_start_x, MIN(scroll_end_x, target));
    }
    if (cy < ymap + 45 || cy > ymap + SCREEN_HEIGHT - 45) {
        int32_t target = cy < ymap + 45 ? cy - 45 : cy - SCREEN_HEIGHT + 45;
        ymap = (s16)MAX(min_y, MIN(max_y, target));
    }
    calc_obj_pos(&ray);
}

void coop_bubble_carry_scroll(int16_t dx, int16_t dy) {
    if (g_coop.local_lifecycle != COOP_LIFE_BUBBLE) return;
    coop_bubble_move_to(ray.x + dx, ray.y + dy);
}

static bool coop_bubble_any_living_teammate(void) {
    uint8_t my_slot = g_coop.local_slot;
    for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
        if (s == my_slot) continue;
        const coop_player_pose_t* p = &g_coop.players[s];
        if (!p->occupied) continue;
        if (p->lifecycle == COOP_LIFE_ALIVE && (p->flags & COOP_POSE_FLAG_ALIVE) != 0u) {
            return true;
        }
    }
    return false;
}

static bool coop_bubble_all_players_down(void) {
    bool any_present = false;
    for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
        if (s == 0u) {
            any_present = true;
            if (g_coop.local_lifecycle == COOP_LIFE_ALIVE && ray.flags.alive) {
                return false;
            }
        } else {
            if (!g_coop.peers[s].active) continue;
            any_present = true;
            if (g_coop.players[s].occupied &&
                g_coop.players[s].lifecycle == COOP_LIFE_ALIVE &&
                (g_coop.players[s].flags & COOP_POSE_FLAG_ALIVE) != 0u) {
                return false;
            }
        }
    }
    return any_present;
}

static void coop_host_trigger_team_wipe(void) {
    if (!coop_is_host() || g_coop.team_wipe_in_progress) return;
    g_coop.team_wipe_in_progress = true;
    g_coop.team_wipe_anim_started = true;
    g_coop.team_wipe_anim_tick = g_coop.tick;

    bool need_continue = false;
    if (status_bar.lives > 0) {
        status_bar.lives--;
    } else {
        need_continue = true;
    }
    g_coop.team_wipe_need_continue = need_continue;

    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_TEAM_WIPE;
    ev.epoch = g_coop.world_epoch;
    ev.a = (int16_t)status_bar.lives;
    ev.b = (int16_t)nb_continue;
    ev.arg_u8 = need_continue ? 1u : 0u;
    coop_broadcast_host_event(&ev);

    /* Let both bubbles visibly pop, play death pose, dissolve into flying light toons,
       and fade out smoothly before restarting (90 ticks -> fade-out at dead_time == 33). */
    dead_time = 90;
    g_coop.team_wipe_restart_pending = !need_continue;
}

void coop_bubble_on_team_wipe_received(int16_t new_lives, int16_t new_continues, bool continue_needed) {
    status_bar.lives = new_lives;
    if (new_continues >= 0) {
        nb_continue = (u8)new_continues;
    }
    g_coop.team_wipe_in_progress = true;
    g_coop.team_wipe_anim_started = true;
    g_coop.team_wipe_anim_tick = g_coop.tick;
    g_coop.team_wipe_need_continue = continue_needed;
    dead_time = 90;
    g_coop.team_wipe_restart_pending = !continue_needed;
}

bool coop_bubble_is_local_bubbled(void) {
    return coop_is_active() && g_coop.local_lifecycle == COOP_LIFE_BUBBLE;
}

bool coop_bubble_is_team_wipe_in_progress(void) {
    return coop_is_active() && g_coop.team_wipe_in_progress;
}

bool coop_bubble_consume_team_wipe_restart(void) {
    if (!g_coop.team_wipe_restart_pending) return false;
    g_coop.team_wipe_restart_pending = false;
    return true;
}

bool coop_bubble_will_catch_death(void) {
    if (!coop_is_active()) return false;
    if (g_coop.team_wipe_in_progress || g_coop.game_over_waiting) return false;
    if (g_coop.local_lifecycle == COOP_LIFE_BUBBLE) return true;
    /* Solo-hosted (0 connected guests): vanilla death flow */
    if (coop_is_host() && coop_connected_player_count() <= 1u) return false;
    return true;
}

bool coop_bubble_try_enter(bool instant_hazard) {
    (void)instant_hazard;
    if (!coop_bubble_will_catch_death()) return false;

    if (g_coop.local_lifecycle == COOP_LIFE_BUBBLE) {
        return true;
    }

    /* Downgrade ONLY this player's fist */
    coop_downgrade_local_fist();

    g_coop.local_lifecycle = COOP_LIFE_BUBBLE;
    g_coop.bubble_ticks = 0u;
    g_coop.bubble_free_camera = !scrollLocked;
    s_bubble_vx = 0;
    s_bubble_vy = 0;
    s_bubble_rx = 0;
    s_bubble_ry = 0;

    /* If entering bubble after water drowning splash, surface cleanly on top of the water */
    if (ray.main_etat == 3 && ray.sub_etat == 22) {
        s32 tx = (ray.x + ray.offset_bx) >> 4;
        s32 ty = (ray.y + ray.offset_by) >> 4;
        if (BTYP(tx, ty) == BTYP_WATER) {
            while (ty > 0 && BTYP(tx, ty - 1) == BTYP_WATER) --ty;
            ray.y = (s16)(ty * 16 - ray.offset_by);
        }
    }

    /* Pause any active forced camera auto-pan while bubbled */
    scroll_x = -1;
    scroll_y = -1;
    h_scroll_speed = 0;
    v_scroll_speed = 0;

    /* Clear cliff scroll lock so player can float back up to teammates */
    if (!scrollLocked && scroll_start_y == scroll_end_y && ymapmax > 0) {
        scroll_start_y = 0;
        scroll_end_y = ymapmax;
    }

    ray.follow_id = -1;
    ray.speed_x = 0;
    ray.speed_y = 0;
    ray.flags.alive = 1;
    ray.is_active = 1;
    ray.hit_points = 0;
    ray.iframes_timer = 60;
    ray_se_noie = 0;
    in_air_because_hit = 0;
    poing.is_active = 0;
    poing.is_charging = 0;
    if (poing_obj != NULL) {
        poing_obj->is_active = 0;
        poing_obj->flags.alive = 0;
    }
    dead_time = 64;
    if (ray_mode == MODE_3_MORT_DE_RAYMAN) ray_mode = MODE_1_RAYMAN;
    if (ray_mode == MODE_4_MORT_DE_RAYMAN_ON_MS) ray_mode = MODE_2_RAY_ON_MS;

    /* Nudge slightly above water/pit edge so bubble is immediately visible */
    if (ray.y > ymap + SCREEN_HEIGHT - ray.offset_by - 20) {
        ray.y = (s16)(ymap + SCREEN_HEIGHT - ray.offset_by - 28);
    }
    coop_bubble_move_to(ray.x, ray.y);

    if (coop_is_client()) {
        coop_client_event_t ev;
        memset(&ev, 0, sizeof(ev));
        ev.kind = COOP_CEVT_BUBBLE_STATE;
        ev.arg = (uint8_t)COOP_LIFE_BUBBLE;
        ev.x = (int16_t)ray.x;
        ev.y = (int16_t)ray.y;
        coop_send_client_event(&ev);
    } else if (coop_is_host()) {
        if (coop_bubble_all_players_down()) {
            coop_host_trigger_team_wipe();
        }
    }
    return true;
}

static void coop_bubble_revive_local(void) {
    ray.x = (s16)coop_bubble_limit_skops(ray.x);
    /* Terrain safety nudge so we never pop directly into solid tiles or water/spikes */
    for (int tries = 0; tries < 6; ++tries) {
        int32_t fx = (int32_t)ray.x + ray.offset_bx;
        int32_t fy = (int32_t)ray.y + ray.offset_by;
        u8 b = BTYP(fx >> 4, fy >> 4);
        if (b == BTYP_WATER || b == BTYP_SPIKES || b == BTYP_HURT || (block_flags[b] & (1u << BLOCK_FULLY_SOLID))) {
            ray.y -= 16;
        } else {
            break;
        }
    }

    g_coop.local_lifecycle = COOP_LIFE_ALIVE;
    g_coop.bubble_ticks = 0u;
    g_coop.revive_invuln_ticks = 90u;

    ray.flags.alive = 1;
    ray.is_active = 1;
    ray.hit_points = 0; /* 1 yellow HP pip */
    ray.iframes_timer = 90;
    ray.speed_x = 0;
    ray.speed_y = -2;
    ray.follow_id = -1;
    ray_se_noie = 0;
    in_air_because_hit = 0;
    dead_time = 64;
    /* DO_RAYMAN() is skipped while bubbled, so btypes still hold the BTYP_WATER tile from the
       drowning tick. RAY_DEAD() runs before calc_btyp() on the first live tick and would replay
       rayfallsinwater() mid-air. Clear them like RAY_HIT() does. */
    for (size_t i = 0; i < sizeof(ray.btypes); ++i) {
        ray.btypes[i] = BTYP_NONE;
    }
    if (ray.main_etat == 6) {
        ray_mode = MODE_2_RAY_ON_MS;
        set_main_and_sub_etat(&ray, 6, 0);
    } else {
        ray_mode = MODE_1_RAYMAN;
        set_main_and_sub_etat(&ray, 2, 1);
    }
    calc_obj_pos(&ray);
    PlaySnd(68, -1);

    if (coop_is_client()) {
        coop_client_event_t ev;
        memset(&ev, 0, sizeof(ev));
        ev.kind = COOP_CEVT_BUBBLE_STATE;
        ev.arg = (uint8_t)COOP_LIFE_ALIVE;
        ev.x = (int16_t)ray.x;
        ev.y = (int16_t)ray.y;
        coop_send_client_event(&ev);
    }
}

void coop_bubble_self_revive_debug(void) {
    if (g_coop.local_lifecycle == COOP_LIFE_BUBBLE) {
        coop_bubble_revive_local();
    }
}

static s32 coop_bubble_drift(s16* velocity, s16* remainder, s32 target, s32 step) {
    s32 delta = target - *velocity;
    *velocity += (s16)MAX(-step, MIN(step, delta));
    s32 offset = *velocity + *remainder;
    *remainder = (s16)(offset % 256);
    return offset / 256;
}

static s32 coop_bubble_bob(u32 tick) {
    s32 phase = (s32)((tick / 7u) % 8u);
    return 2 - MIN(phase, 8 - phase);
}

static bool coop_bubble_check_teammate_pop(void) {
    if (g_coop.bubble_ticks < 12u) return false; /* brief grace so dying mid-overlap doesn't insta-pop */
    int32_t cx, cy, r;
    coop_bubble_geometry(&ray, &cx, &cy, &r);

    for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
        if (s == g_coop.local_slot) continue;
        const coop_player_pose_t* p = &g_coop.players[s];
        if (!p->occupied || p->lifecycle != COOP_LIFE_ALIVE) continue;
        if ((p->flags & COOP_POSE_FLAG_ALIVE) == 0u) continue;

        /* 1. Teammate fist hit (primary revive) */
        if (p->fist_active) {
            if (coop_box_hits_circle((int32_t)p->fist_x + 4, (int32_t)p->fist_y + 4, 24, 24, cx, cy, r + 4)) {
                return true;
            }
        }
        /* 2. Teammate grimace (0/18) or Action button held next to the bubble. Action works in
              every state (running, force-run curse, no fist in Mr Dark's fight), so a bubble can
              always be popped */
        if ((p->main_etat == 0u && p->sub_etat == 18u) || (p->flags & COOP_POSE_FLAG_ACTION) != 0u) {
            int32_t px = (int32_t)p->x + ray.offset_bx - 22;
            int32_t py = (int32_t)p->y + ray.offset_by - 46;
            if (coop_box_hits_circle(px, py, 44, 54, cx, cy, r)) {
                return true;
            }
        }
    }
    return false;
}

void coop_bubble_tick_local(void) {
    if (!coop_is_active()) return;
    if (g_coop.revive_invuln_ticks > 0u) {
        --g_coop.revive_invuln_ticks;
    }

    if (g_coop.team_wipe_anim_started) {
        /* Hold both players frozen during the bubble-pop + death-pose + light-toons + fade-out
           sequence, then either enter the native Continue screen (0 lives) or respawn at checkpoint. */
        ray.speed_x = 0;
        ray.speed_y = 0;
        if (dead_time > 0) {
            --dead_time;
            if (dead_time == 0) {
                if (g_coop.team_wipe_need_continue) {
                    status_bar.lives = 0;
                    fin_du_jeu = 1;
                    ray.flags.alive = 0;
                    g_coop.local_lifecycle = COOP_LIFE_DEAD;
                    g_coop.team_wipe_in_progress = false;
                    g_coop.team_wipe_anim_started = false;
                    g_coop.team_wipe_need_continue = false;
                    g_coop.game_over_waiting = false;
                    g_coop.continue_decision = 0;
                } else {
                    /* Vanilla death refill: 3 full HP pips (hit_points = 2, max_hitp = 2) on life loss */
                    ray.hit_points = 2;
                    status_bar.max_hitp = 2;
                    ray.flags.alive = 0;
                    g_coop.local_lifecycle = COOP_LIFE_DEAD;
                }
            }
        }
        return;
    }

    if (coop_is_host() && !g_coop.team_wipe_in_progress && !g_coop.game_over_waiting) {
        if (coop_connected_player_count() > 1u && coop_bubble_all_players_down()) {
            coop_host_trigger_team_wipe();
            return;
        }
    }

    if (g_coop.local_lifecycle != COOP_LIFE_BUBBLE) return;

    /* Auto-revive if a boss is defeated, boss death remote-walk starts, or level exit triggers
       while bubbled so TEST_SIGNPOST() / remoteControlRay() / ChangeLevel() never softlock! */
    if (fin_boss || boss_mort || remoteRayXToReach != -32000 ||
        (ray.main_etat == 3 && (ray.sub_etat == 23 || ray.sub_etat == 7))) {
        coop_bubble_revive_local();
        if (remoteRayXToReach != -32000 && ((ray.x & 1) != (remoteRayXToReach & 1))) {
            ray.x ^= 1;
        }
        if (ray.main_etat != 6 && ray.main_etat != 3) {
            set_main_and_sub_etat(&ray, 0, 0);
        }
        ray.iframes_timer = -1;
        return;
    }

    s32 prev_bob = coop_bubble_bob(g_coop.bubble_ticks);
    ++g_coop.bubble_ticks;

    s32 dx = (rightjoy() ? 1 : 0) - (leftjoy() ? 1 : 0);
    s32 dy = (downjoy() ? 1 : 0) - (upjoy() ? 1 : 0);
    bool boost = (but2pressed() != 0) || (but3pressed() != 0) ||
                 (TOUCHE(SC_LSHIFT) != 0) || (TOUCHE(SC_RSHIFT) != 0);
    s32 speed = (dx != 0 && dy != 0) ? 384 : 512;
    if (boost) {
        speed = (speed * 5) / 2; /* 2.5x fast flight when holding Run/Action/Shift */
    }
    s32 step_x = (dx == 0) ? 56 : (boost ? 112 : 48);
    s32 step_y = (dy == 0) ? 56 : (boost ? 112 : 48);
    s32 move_x = coop_bubble_drift(&s_bubble_vx, &s_bubble_rx, dx * speed, step_x);
    s32 move_y = coop_bubble_drift(&s_bubble_vy, &s_bubble_ry, dy * speed, step_y);
    if (dx != 0) {
        ray.flags.flip_x = (dx > 0);
    }

    coop_bubble_move_to(ray.x + move_x,
                        ray.y + move_y + coop_bubble_bob(g_coop.bubble_ticks) - prev_bob);

    /* Keep floating pose */
    bool mounted = (ray_mode == MODE_2_RAY_ON_MS || ray_mode == MODE_4_MORT_DE_RAYMAN_ON_MS);
    ray.main_etat = mounted ? 6 : 2;
    ray.sub_etat = mounted ? 0 : 2;
    if (ray.eta != NULL && ray.eta[ray.main_etat] != NULL) {
        u8 ai = ray.eta[ray.main_etat][ray.sub_etat].anim_index;
        if (ray.animations != NULL && ai < ray.anim_count && ray.animations[ai].frames_count > 0) {
            ray.anim_index = ai;
            u32 fc = ray.animations[ai].frames_count;
            u32 period = fc > 1u ? 2u * (fc - 1u) : 1u;
            u32 phase = (g_coop.bubble_ticks / 3u) % period;
            ray.anim_frame = (u8)(phase < fc ? phase : period - phase);
        }
    }
    ray.iframes_timer = 60;
    ray.flags.alive = 1;
    ray.is_active = 1;
    dead_time = 64;

    if (coop_bubble_any_living_teammate() && coop_bubble_check_teammate_pop()) {
        coop_bubble_revive_local();
    }
}

void coop_bubble_on_level_init(void) {
    g_coop.local_lifecycle = COOP_LIFE_ALIVE;
    g_coop.bubble_ticks = 0u;
    s_bubble_vx = 0;
    s_bubble_vy = 0;
    s_bubble_rx = 0;
    s_bubble_ry = 0;
    g_coop.team_wipe_in_progress = false;
    g_coop.team_wipe_anim_started = false;
    g_coop.team_wipe_need_continue = false;
    g_coop.team_wipe_restart_pending = false;
    g_coop.game_over_waiting = false;
    g_coop.bubble_free_camera = false;
}
