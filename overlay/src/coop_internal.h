#ifndef RAYMAN1_COOP_INTERNAL_H
#define RAYMAN1_COOP_INTERNAL_H

#include "coop.h"
#include "coop_net.h"
#include "coop_proto.h"

typedef struct coop_peer_conn_t {
    bool active;
    uint8_t slot;
    uint32_t account_id;
    uint8_t color_id;
    coop_addr_t addr;
    coop_rel_peer_t rel;
    uint64_t last_rx_ms;
    bool needs_full_sync;
    uint32_t synced_epoch;
    uint16_t baseline_cursor;
} coop_peer_conn_t;

/* W5:L10 Mr. Skops chase: vanilla hurts any Rayman right of Skops' centre every frame. */
obj_t* coop_skops_chase_obj(void);

#define COOP_MAX_LANDED_CURSES 8u

typedef struct coop_landed_curse_t {
    int16_t type;
    int16_t x;
    int16_t y;
    bool applied;
} coop_landed_curse_t;

typedef struct coop_remote_sfx_state_t {
    bool initialized;
    uint8_t main_etat;
    uint8_t sub_etat;
    uint8_t lifecycle;
    uint8_t fist_active;
    uint8_t tiny;
} coop_remote_sfx_state_t;

typedef struct coop_state_t {
    coop_mode_t mode;
    bool running;
    bool connected;
    uint8_t local_slot;
    uint32_t local_account_id;
    uint32_t tick;
    uint32_t world_epoch;

    /* Network sockets */
    coop_udp_t udp;
    coop_lan_t lan;
    uint16_t bind_port;
    uint32_t bind_ipv4;
    coop_addr_t host_addr;
    coop_rel_peer_t host_rel;
    uint64_t last_host_rx_ms;
    uint64_t last_hello_ms;
    uint64_t last_heartbeat_ms;

    /* Host peer table (slots 1..COOP_MAX_PLAYERS-1) */
    coop_peer_conn_t peers[COOP_MAX_PLAYERS];

    /* Replicated player poses (index = slot 0..COOP_MAX_PLAYERS-1) */
    coop_player_pose_t players[COOP_MAX_PLAYERS];
    uint64_t player_last_rx_ms[COOP_MAX_PLAYERS];

    /* Color selection */
    uint8_t local_color;
    uint8_t occupied_color_mask;
    bool color_request_pending;
    bool character_picker_auto_pending;
    bool menu_enabled;

    /* Shared session state */
    bool host_paused;
    bool game_over_waiting;
    int8_t continue_decision;
    bool vignette_active;
    uint8_t vignette_target_page;
    bool team_wipe_in_progress;
    bool team_wipe_anim_started;
    bool team_wipe_need_continue;
    uint32_t team_wipe_anim_tick;
    bool team_wipe_restart_pending;
    bool pending_return_to_map;
    bool level_change_pending;
    bool late_join_warp_pending;
    int16_t pending_world;
    int16_t pending_level;
    uint8_t pending_departlevel;
    uint8_t pending_bonus_map;
    uint32_t pending_epoch;
    int16_t announced_world;
    int16_t announced_level;

    /* Synced world header (latest from host on client) */
    coop_world_header_t latest_header;
    bool has_latest_header;
    int16_t active_checkpoint_id;

    /* Host delta tracking for level.objects[] */
    coop_obj_wire_t last_sent_objs[COOP_MAX_LEVEL_OBJECTS];
    bool last_sent_valid[COOP_MAX_LEVEL_OBJECTS];
    uint16_t baseline_sweep_cursor;

    /* Client side: track active objects received from host & previous pos */
    bool client_obj_synced[COOP_MAX_LEVEL_OBJECTS];
    uint32_t client_last_obj_epoch;

    /* Local bubble state */
    uint8_t local_lifecycle;
    uint32_t bubble_ticks;
    uint32_t revive_invuln_ticks;
    bool bubble_free_camera;
    bool bubble_skip_next_checkpoint_fist_downgrade;
    int16_t local_start_plat_id;

    /* Host boss target lock hysteresis & first-contact platform/plum rider claim */
    uint8_t boss_target_slot;
    uint32_t boss_target_lock_ticks;
    int8_t rider_owner[COOP_MAX_LEVEL_OBJECTS];

    /* World map follower state */
    bool world_map_enter_requested;
    uint8_t world_map_last_unlock_hash;

    /* Per-slot remote player SFX transition tracker */
    coop_remote_sfx_state_t remote_sfx[COOP_MAX_PLAYERS];

    /* Level/session state previously stored in file-scope statics */
    bool guest_exit_pending;
    bool spawn_valid;
    int16_t spawn_x;
    bool br_armed;
    bool br_triggered;
    coop_landed_curse_t dark_curses[COOP_MAX_LANDED_CURSES];
    uint8_t dark_curse_count;
    bool force_run_cursed;
    bool fist_prop_shown;
    bool dark2_text_on;
    int16_t dark_boss_param[3];
    int16_t dark_boss_flag_types[3];
    int8_t dark_tiny_pending;
    bool fee_triggered;
    bool bonus_perfect_done;
} coop_state_t;

extern coop_state_t g_coop;

/* Internal helpers across coop_*.c */
uint16_t coop_pack_fin_boss_mask(void);
void coop_unpack_fin_boss_mask(uint16_t mask);
uint16_t coop_pack_ray_evts_mask(void);
void coop_unpack_ray_evts_mask(uint16_t mask);
void coop_send_client_event(const coop_client_event_t* ev);
void coop_broadcast_host_event(const coop_host_event_t* ev);
void coop_apply_fist_upgrade_award(uint8_t sub_etat_hint);
void coop_downgrade_local_fist(void);
void coop_bubble_geometry(const obj_t* actor, int32_t* out_cx, int32_t* out_cy, int32_t* out_radius);

#endif /* RAYMAN1_COOP_INTERNAL_H */
