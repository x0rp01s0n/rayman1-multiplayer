#ifndef RAYMAN1_COOP_PROTO_H
#define RAYMAN1_COOP_PROTO_H

#include "coop.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum coop_msg_type_t {
    COOP_MSG_HELLO        = 1,
    COOP_MSG_WELCOME      = 2,
    COOP_MSG_HEARTBEAT    = 3,
    COOP_MSG_PLAYER_POSE  = 4,
    COOP_MSG_WORLD_HEADER = 5,
    COOP_MSG_WORLD_OBJS   = 6,
    COOP_MSG_CLIENT_EVENT = 7,
    COOP_MSG_HOST_EVENT   = 8,
} coop_msg_type_t;

typedef enum coop_client_event_kind_t {
    COOP_CEVT_FIST_HIT     = 1,
    COOP_CEVT_RAY_COLL     = 2,
    COOP_CEVT_LAND_OBJ     = 3,
    COOP_CEVT_BUBBLE_STATE = 4,
    COOP_CEVT_COLOR_CHOICE = 5,
    COOP_CEVT_DISCONNECT   = 6,
} coop_client_event_kind_t;

typedef enum coop_host_event_kind_t {
    COOP_HEVT_LEVEL_CHANGE    = 1,
    COOP_HEVT_PICKUP_AWARD    = 2,
    COOP_HEVT_CHECKPOINT      = 3,
    COOP_HEVT_TEAM_WIPE       = 4,
    COOP_HEVT_CONTINUE_CHOICE = 5,
    COOP_HEVT_PAUSE_STATE     = 6,
    COOP_HEVT_RETURN_TO_MAP   = 7,
    COOP_HEVT_BOSS_VICTORY    = 8,
    COOP_HEVT_SFX             = 9,
    COOP_HEVT_COLOR_ASSIGN    = 10,
    COOP_HEVT_VIGNETTE        = 11,
    COOP_HEVT_GAME_WON        = 12,
    COOP_HEVT_DARK_CURSE      = 13,
    COOP_HEVT_FEE_TRIGGER     = 14,
    COOP_HEVT_BONUS_PERFECT   = 15,
} coop_host_event_kind_t;

/* World header flags */
#define COOP_WHDR_SCROLL_LOCKED   (1u << 0)
#define COOP_WHDR_HOST_PAUSED     (1u << 1)
#define COOP_WHDR_FIN_BOSS        (1u << 2)
#define COOP_WHDR_BOSS_MORT       (1u << 3)
#define COOP_WHDR_IS_BOSS_THERE   (1u << 4)
#define COOP_WHDR_SNOW_ACTIVE     (1u << 5)
#define COOP_WHDR_GAME_OVER_WAIT  (1u << 6)
#define COOP_WHDR_IN_WORLD_MAP    (1u << 7)
#define COOP_WHDR_BONUS_MAP       (1u << 8)
#define COOP_WHDR_WORLD_MAP_MOV   (1u << 9)
#define COOP_WHDR_WATER_CLAMP     (1u << 10)
#define COOP_WHDR_LAVA_CLAMP      (1u << 11)
#define COOP_WHDR_SIGNPOST_WIN    (1u << 12)
#define COOP_WHDR_MEDAILLON_GELE  (1u << 13)

/* Packed object flags */
#define COOP_OBJW_HURTBYFIST      (1u << 0)
#define COOP_OBJW_COMMAND_TEST    (1u << 1)
#define COOP_OBJW_ALIVE           (1u << 2)
#define COOP_OBJW_FLIP_X          (1u << 3)
#define COOP_OBJW_READ_COMMANDS   (1u << 4)
#define COOP_OBJW_FOLLOW_ENABLED  (1u << 5)
#define COOP_OBJW_FLAG_0X40       (1u << 6)
#define COOP_OBJW_ANIM_CHANGED    (1u << 7)
#define COOP_OBJW_FLAG_0X100      (1u << 8)
#define COOP_OBJW_IS_ACTIVE       (1u << 9)
#define COOP_OBJW_ACTIVE_FLAG_SHIFT 10u
#define COOP_OBJW_ACTIVE_FLAG_MASK  0x1C00u

#define COOP_OBJ_WIRE_SIZE 32u
#define COOP_OBJS_MAX_PER_PACKET 32u

typedef struct coop_hello_t {
    uint16_t protocol_version;
    uint32_t account_id;
    uint32_t build_hash;
    uint8_t preferred_color;
    uint32_t password_hash;
} coop_hello_t;

typedef struct coop_welcome_t {
    uint8_t accepted;
    uint8_t assigned_slot;
    uint8_t assigned_color;
    uint8_t occupied_color_mask;
    uint16_t world;
    uint16_t level;
    uint32_t epoch;
    int16_t team_lives;
    uint8_t team_tings;
    uint16_t fin_boss_mask;
    uint16_t ray_evts_mask;
    uint8_t in_world_map;
} coop_welcome_t;

typedef struct coop_world_header_t {
    uint32_t tick;
    uint32_t epoch;
    uint32_t map_time;
    uint16_t world;
    uint16_t level;
    uint16_t flags;
    int16_t team_lives;
    uint8_t team_tings;
    uint8_t occupied_color_mask;
    uint16_t fin_boss_mask;
    uint16_t ray_evts_mask;
    uint8_t boss_phase;
    uint8_t boss_hp;
    uint8_t boss_max_hp;
    uint8_t sax_saved_hp;
    int16_t boss_scroll_start_x;
    int16_t boss_scroll_end_x;
    int16_t boss_scroll_start_y;
    int16_t boss_scroll_end_y;
    int16_t checkpoint_obj_id;
    int16_t pixels_enfonce;
    int16_t env_scroll_end_y;
    uint8_t world_map_node;
    uint8_t world_map_dir;
    int16_t world_map_x;
    int16_t world_map_y;
    int16_t world_map_cam_x;
    int16_t world_map_cam_y;
    int16_t world_map_jum_x;
    int16_t world_map_jum_y;
    uint16_t world_map_jum_amp;
    uint8_t world_map_jum_r;
    uint8_t world_map_jum_auto;
    uint8_t world_map_state[COOP_MAX_WORLD_NODES];
    uint8_t world_map_cages[COOP_MAX_WORLD_NODES];
} coop_world_header_t;

typedef struct coop_obj_wire_t {
    int16_t id;
    uint16_t type;
    int16_t x;
    int16_t y;
    int16_t speed_x;
    int16_t speed_y;
    uint8_t main_etat;
    uint8_t sub_etat;
    uint8_t anim_index;
    uint8_t anim_frame;
    uint8_t hit_points;
    uint8_t display_prio;
    uint16_t scale;
    uint16_t flags_packed;
    int16_t follow_id;
    int16_t follow_x;
    int16_t follow_y;
    uint8_t follow_sprite;
    int8_t offset_hy;
    int16_t param;
    int16_t link;
    int16_t iframes_timer;
    uint8_t timer;
    uint8_t config;
} coop_obj_wire_t;

typedef struct coop_client_event_t {
    uint8_t kind;
    uint8_t flags;
    int16_t obj_id;
    int16_t sprite_id;
    int16_t x;
    int16_t y;
    int16_t speed_x;
    int16_t speed_y;
    int16_t ray_x;
    int16_t ray_y;
    uint8_t damage;
    uint8_t charge;
    uint8_t arg;
} coop_client_event_t;

typedef struct coop_host_event_t {
    uint8_t kind;
    uint8_t slot;
    uint8_t arg_u8;
    uint8_t arg2_u8;
    uint32_t epoch;
    int16_t a;
    int16_t b;
    int16_t c;
    uint16_t mask;
} coop_host_event_t;

/* Encoders return bytes written (0 on error) */
size_t coop_encode_hello(const coop_hello_t* msg, uint8_t* out, size_t cap);
bool coop_decode_hello(const uint8_t* in, size_t len, coop_hello_t* out);

size_t coop_encode_welcome(const coop_welcome_t* msg, uint8_t* out, size_t cap);
bool coop_decode_welcome(const uint8_t* in, size_t len, coop_welcome_t* out);

size_t coop_encode_player_pose(const coop_player_pose_t* msg, uint8_t* out, size_t cap);
bool coop_decode_player_pose(const uint8_t* in, size_t len, coop_player_pose_t* out);

size_t coop_encode_world_header(const coop_world_header_t* msg, uint8_t* out, size_t cap);
bool coop_decode_world_header(const uint8_t* in, size_t len, coop_world_header_t* out);

size_t coop_encode_world_objs(uint32_t tick, uint32_t epoch, uint8_t full_sync,
                              const coop_obj_wire_t* objs, uint8_t count,
                              uint8_t* out, size_t cap);
bool coop_decode_world_objs(const uint8_t* in, size_t len,
                            uint32_t* out_tick, uint32_t* out_epoch,
                            uint8_t* out_full_sync,
                            coop_obj_wire_t* out_objs, uint8_t max_objs,
                            uint8_t* out_count);

size_t coop_encode_client_event(const coop_client_event_t* msg, uint8_t* out, size_t cap);
bool coop_decode_client_event(const uint8_t* in, size_t len, coop_client_event_t* out);

size_t coop_encode_host_event(const coop_host_event_t* msg, uint8_t* out, size_t cap);
bool coop_decode_host_event(const uint8_t* in, size_t len, coop_host_event_t* out);

bool coop_obj_wire_equal(const coop_obj_wire_t* a, const coop_obj_wire_t* b);

#ifdef __cplusplus
}
#endif

#endif /* RAYMAN1_COOP_PROTO_H */
