#ifndef RAYMAN1_COOP_H
#define RAYMAN1_COOP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define COOP_MAX_PLAYERS 8u
#define COOP_DEFAULT_PORT 27888u
#define COOP_LAN_PORT 27889u
#define COOP_PROTOCOL_VERSION 3u
#define COOP_MAX_LEVEL_OBJECTS 512u
#define COOP_MAX_WORLD_NODES 24u

typedef enum coop_mode_t {
    COOP_MODE_SOLO = 0,
    COOP_MODE_HOST = 1,
    COOP_MODE_CLIENT = 2,
} coop_mode_t;

typedef enum coop_lifecycle_t {
    COOP_LIFE_ALIVE = 0,
    COOP_LIFE_BUBBLE = 1,
    COOP_LIFE_DEAD = 2,
    COOP_LIFE_RESPAWNING = 3,
} coop_lifecycle_t;

typedef enum coop_pickup_kind_t {
    COOP_PICKUP_TING = 1,
    COOP_PICKUP_ONEUP = 2,
    COOP_PICKUP_FIST_UPGRADE = 3,
    COOP_PICKUP_POWERUP = 4,
    COOP_PICKUP_JAUGEUP = 5,
    COOP_PICKUP_CAGE = 6,
    COOP_PICKUP_MAGIC_SEED = 7,
    COOP_PICKUP_SUPER_HELICO = 8,
    COOP_PICKUP_GRAP_BONUS = 9,
    COOP_PICKUP_RAYEVT_UNLOCK = 10,
} coop_pickup_kind_t;

typedef struct coop_player_pose_t {
    uint8_t slot;
    uint8_t occupied;
    uint8_t lifecycle;
    uint8_t color_id;
    uint32_t tick;
    int16_t x;
    int16_t y;
    int16_t speed_x;
    int16_t speed_y;
    uint8_t main_etat;
    uint8_t sub_etat;
    uint8_t anim_index;
    uint8_t anim_frame;
    uint16_t scale;
    uint16_t flags;       /* bit0: flip_x, bit1: alive, bit2: is_active, bit3: tiny, bit4: on_ms, bit5: on_poelle */
    uint8_t hp;
    uint8_t max_hp;
    int16_t follow_id;
    int16_t ring_id;
    int16_t cam_x;
    int16_t cam_y;
    uint8_t fist_active;
    uint8_t fist_sub_etat;
    uint8_t fist_flip_x;
    uint8_t fist_anim_index;
    uint8_t fist_anim_frame;
    uint8_t fist_damage;
    int16_t fist_x;
    int16_t fist_y;
    int16_t fist_speed_x;

    int16_t start_plat_id;
    int16_t start_plat_x;
    int16_t start_plat_y;
    uint8_t start_plat_anim_index;
    uint8_t start_plat_anim_frame;
    uint8_t start_plat_flip_x;

    /* This player's own Anti-Rayman (TYPE_204_BLACK_RAY), drawn as a tinted ghost by teammates */
    int16_t shadow_x;
    int16_t shadow_y;
    uint8_t shadow_anim_index;
    uint8_t shadow_anim_frame;
    uint8_t shadow_flags;   /* bit0: visible, bit1: flip_x */
    uint16_t shadow_scale;
} coop_player_pose_t;

#define COOP_SHADOW_VISIBLE (1u << 0)
#define COOP_SHADOW_FLIP_X  (1u << 1)

#define COOP_POSE_FLAG_FLIP_X     (1u << 0)
#define COOP_POSE_FLAG_ALIVE      (1u << 1)
#define COOP_POSE_FLAG_ACTIVE     (1u << 2)
#define COOP_POSE_FLAG_TINY       (1u << 3)
#define COOP_POSE_FLAG_ON_MS      (1u << 4)
#define COOP_POSE_FLAG_ON_POELLE  (1u << 5)
#define COOP_POSE_FLAG_ACTION     (1u << 6) /* Action button held: revives a bubbled teammate */

/* Core lifecycle & CLI */
void coop_parse_args(int argc, char** argv);
bool coop_start_host(uint16_t port, const char* bind_ip, uint32_t account_id);
bool coop_start_client(const char* host_addr, uint16_t port, uint32_t account_id);
void coop_stop(void);

/* Online Co-op (coop-forwarder) & persistent Opt-In config */
#define COOP_WELCOME_REJECTED      0u
#define COOP_WELCOME_ACCEPTED      1u
#define COOP_WELCOME_BAD_PASSWORD  2u
#define COOP_WELCOME_NEED_PASSWORD 3u

void coop_set_session_password(const char* password);
bool coop_has_session_password(void);
uint8_t coop_client_reject_reason(void);
bool coop_config_online_accepted(void);
void coop_config_set_online_accepted(bool accepted);
bool coop_config_censor_code(void);
void coop_config_set_censor_code(bool censor);
const char* coop_config_room_name(void);
void coop_config_set_room_name(const char* name);

bool coop_online_is_room_code(const char* text);
bool coop_start_host_online(bool is_public, const char* room_name);
bool coop_start_client_online(const char* room_code);
void coop_online_update_description(const char* desc);
bool coop_online_is_session_online(void);
bool coop_online_is_room_ready(void);
bool coop_online_has_error(void);
const char* coop_online_error_message(void);
const char* coop_online_room_code(void);
const char* coop_online_conn_label(void);

void coop_online_browser_close(void);
void coop_online_browser_refresh(void);
void coop_online_browser_tick(void);
size_t coop_online_room_count(void);
bool coop_online_room_info(size_t idx, char* out_code, size_t code_cap,
                           char* out_name, size_t name_cap,
                           char* out_desc, size_t desc_cap,
                           uint8_t* out_cur, uint8_t* out_max);
bool coop_online_browser_loading(void);
const char* coop_online_browser_error(void);

bool coop_is_active(void);
bool coop_is_host(void);
bool coop_is_client(void);
bool coop_is_connected(void);
coop_mode_t coop_get_mode(void);
uint8_t coop_local_slot(void);
uint8_t coop_connected_player_count(void);
uint8_t coop_local_color(void);
uint8_t coop_occupied_color_mask(void);
void coop_request_color(uint8_t color_id);

/* Pause & session menus */
bool coop_is_host_paused(void);
void coop_set_host_paused(bool paused);
bool coop_is_game_over_waiting(void);
void coop_choose_continue(bool accept_continue);
void coop_continue_begin(void);
void coop_host_notify_continue_choice(bool accept_continue);
int8_t coop_client_get_continue_decision(void);
void coop_continue_end(bool gave_up);
void coop_host_broadcast_vignette(uint8_t state, uint8_t page);
void coop_host_broadcast_bonus_perfect(int16_t ltime, int16_t mtime, uint8_t state);
bool coop_client_is_bonus_perfect_done(void);
void coop_host_broadcast_game_won(void);
void coop_on_game_won_credits_done(void);
bool coop_client_is_vignette_active(void);
uint8_t coop_client_vignette_page(void);
void coop_host_return_to_map(void);
void coop_host_on_inter_anim_start(void);
bool coop_host_any_player_alive(void);
int16_t coop_host_water_ref_ymap(void);

/* Main engine tick & level hooks */
void coop_pump_idle(void);
void coop_pre_tick(void);
void coop_post_tick(void);
void coop_on_level_init(bool new_lvl);
void coop_on_level_done(void);
void coop_on_world_map_tick(void);
void coop_on_world_map_render(void);
bool coop_world_map_should_enter_level(void);
bool coop_world_map_client_mirrors_jumelle(void);

/* Host/Guest world simulation hooks */
bool coop_client_owns_object_type(uint16_t type);
void coop_build_active_table_host(void);
void coop_build_active_table_client(void);
void coop_client_update_ray_dists(void);
/* Per-player Joe buoys (TYPE_214_BOUEE_JOE): a nose fish may only push the local copy while it is
   inside the local player's own vanilla action zone; Client mirrors the push locally. */
bool coop_buoy_push_allowed(void* poi2_ptr);
void coop_client_push_local_buoys(void);

/* Guest -> Host interaction forwarding */
bool coop_client_handle_poing_hit(int16_t obj_id, int16_t sprite_id);
bool coop_client_handle_ray_collision(int16_t obj_id, uint16_t obj_type);
void coop_client_notify_land_on_object(int16_t obj_id, int16_t ray_speed_y);

/* Host pickup / progression broadcast hooks */
void coop_host_broadcast_pickup(coop_pickup_kind_t kind, uint8_t collector_slot,
                                int16_t arg1, int16_t arg2);
void coop_host_broadcast_checkpoint(int16_t obj_id, int16_t x, int16_t y);
void coop_host_broadcast_level_change(int16_t world, int16_t level,
                                      uint8_t departlevel, uint8_t bonus_map);
void coop_host_on_world_map_level_selected(int16_t world, int16_t level);
void coop_host_broadcast_sfx(int16_t sound_id, int16_t obj_id);

/* Bubble & Team Lives hooks */
bool coop_bubble_is_local_bubbled(void);
bool coop_bubble_try_enter(bool instant_hazard);
/* True when a local death would become a bubble instead of vanilla death */
bool coop_bubble_will_catch_death(void);
void coop_dark_curse_cancelled(void);
void coop_host_record_dark_curse(int16_t sub_etat, int16_t x, int16_t y);
void coop_bubble_tick_local(void);
void coop_bubble_on_level_init(void);
void coop_bubble_on_team_wipe_received(int16_t new_lives, int16_t new_continues, bool continue_needed);
void coop_bubble_carry_scroll(int16_t dx, int16_t dy);
bool coop_bubble_is_team_wipe_in_progress(void);
bool coop_bubble_consume_team_wipe_restart(void);
void coop_bubble_self_revive_debug(void);

/* Multi-player targeting helpers (Host) */
bool coop_any_player_following(int16_t obj_id);
int16_t coop_count_riders_on(int16_t obj_id);
bool coop_any_player_near(int16_t x, int16_t y, int16_t rx, int16_t ry);
void coop_host_update_detect_zone_all_players(void* obj_ptr);
void coop_host_do_ray_in_zone_all_players(void* obj_ptr);
bool coop_host_push_target_for_obj(void* obj_ptr, void* saved_state_buf);
void coop_host_pop_target_for_obj(void* saved_state_buf);
void coop_host_sync_sax_saved_hp_before_exit(void);
void coop_guest_check_cymbal_release(void);

/* Controls preset (Classic / Modern / Both) */
typedef enum coop_control_preset_t {
    COOP_CONTROL_CLASSIC = 0,
    COOP_CONTROL_MODERN = 1,
    COOP_CONTROL_BOTH = 2,
} coop_control_preset_t;

enum {
    COOP_ACTION_LEFT   = 1u << 0,
    COOP_ACTION_RIGHT  = 1u << 1,
    COOP_ACTION_UP     = 1u << 2,
    COOP_ACTION_DOWN   = 1u << 3,
    COOP_ACTION_JUMP   = 1u << 4,
    COOP_ACTION_FIST   = 1u << 5,
    COOP_ACTION_ACTION = 1u << 6,
};

coop_control_preset_t coop_input_get_preset(void);
void coop_input_set_preset(coop_control_preset_t preset);
uint16_t coop_input_read_local(void);
void coop_input_bind_semantic_controls(void);

/* In-game Lobby & Character Picker hooks */
bool coop_menu_enabled(void);
bool coop_menu_open(bool is_host, const char* address, uint16_t port);
void coop_menu_close(void);
bool coop_color_request_pending(void);
bool coop_character_picker_should_auto_open(void);
void coop_character_picker_mark_opened(void);

void coop_character_modal_reset(void);
void coop_character_modal_tick(bool world_map);
void coop_character_modal_draw(bool world_map);
void coop_character_options_return(bool world_map);
bool coop_character_modal_blocks_input(void);
bool coop_character_game_paused(void);
bool coop_character_host_menu_open(void);
bool coop_character_is_options_open(void);
bool coop_character_menu_click(int x, int y);
void coop_character_blit_frame(void* source, void* palette, void* target);
uint8_t coop_character_gray(int shade);
bool coop_options_click(int x, int y);
bool coop_lobby_input(const void* sdl_event);
#ifdef _WIN32
bool coop_lobby_win32_input(unsigned int msg, uintptr_t wparam, intptr_t lparam);
#endif
void coop_lobby_network_frame(void);
void coop_draw_save_room_code_banner(void);
void coop_save_mouse_set_active(bool active);
int coop_save_consume_action(void);

/* Rendering & UI hooks */
void coop_render_remote_players(void);
/* Teammates' Anti-Raymans as tinted translucent ghosts (call before display_prio 4 objects) */
void coop_render_remote_black_rays(void);
void coop_render_local_player(void* actor_ptr);
void coop_render_local_bubble_overlay(void);
void coop_render_fill_below_water(const void* obj_ptr);
void coop_render_hud_overlays(void);
void coop_render_capture_level_palette(void);
void coop_render_apply_local_palette(void);
bool coop_render_character_preview(uint8_t color, int16_t center_x, int16_t feet_y, uint32_t tick);
bool coop_is_remote_slot_visible(uint8_t slot);
const coop_player_pose_t* coop_get_player_pose(uint8_t slot);

#ifdef __cplusplus
}
#endif

#endif /* RAYMAN1_COOP_H */
