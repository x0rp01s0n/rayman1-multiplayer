/* Clean Host-Authoritative Co-op Runtime for Rayman 1 (Rayverse).
   Unity-included from rayverse.c after vanilla engine modules. */

#include "coop_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

coop_state_t g_coop;

static uint32_t coop_build_hash(void) {
    return 0x52314332u; /* "R1C2" */
}

static uint32_t s_session_password_hash = 0u;
static uint8_t s_client_reject_reason = 0u;

void coop_set_session_password(const char* password) {
    if (password == NULL || password[0] == '\0') {
        s_session_password_hash = 0u;
        return;
    }
    uint32_t h = 0x811C9DC5u ^ 0x52315057u;
    for (const unsigned char* p = (const unsigned char*)password; *p != '\0'; ++p) {
        h ^= (uint32_t)(*p);
        h *= 0x01000193u;
    }
    s_session_password_hash = (h == 0u) ? 1u : h;
}

bool coop_has_session_password(void) {
    return s_session_password_hash != 0u;
}

uint8_t coop_client_reject_reason(void) {
    return s_client_reject_reason;
}

/* --- Bitmask packing for finBosslevel and shared RayEvts --- */

uint16_t coop_pack_fin_boss_mask(void) {
    uint16_t m = 0u;
    if (finBosslevel.bzzit)           m |= (1u << 0);
    if (finBosslevel.moskito)         m |= (1u << 1);
    if (finBosslevel.mr_sax)          m |= (1u << 2);
    if (finBosslevel.mr_stone)        m |= (1u << 3);
    if (finBosslevel.viking_mama)     m |= (1u << 4);
    if (finBosslevel.space_mama)      m |= (1u << 5);
    if (finBosslevel.mr_skops)        m |= (1u << 6);
    if (finBosslevel.mr_dark)         m |= (1u << 7);
    if (finBosslevel.crazy_drummer)   m |= (1u << 8);
    if (finBosslevel.helped_joe_1)    m |= (1u << 9);
    if (finBosslevel.helped_joe_2)    m |= (1u << 10);
    if (finBosslevel.helped_musician) m |= (1u << 11);
    return m;
}

void coop_unpack_fin_boss_mask(uint16_t m) {
    finBosslevel.bzzit           = (m & (1u << 0))  ? 1 : 0;
    finBosslevel.moskito         = (m & (1u << 1))  ? 1 : 0;
    finBosslevel.mr_sax          = (m & (1u << 2))  ? 1 : 0;
    finBosslevel.mr_stone        = (m & (1u << 3))  ? 1 : 0;
    finBosslevel.viking_mama     = (m & (1u << 4))  ? 1 : 0;
    finBosslevel.space_mama      = (m & (1u << 5))  ? 1 : 0;
    finBosslevel.mr_skops        = (m & (1u << 6))  ? 1 : 0;
    finBosslevel.mr_dark         = (m & (1u << 7))  ? 1 : 0;
    finBosslevel.crazy_drummer   = (m & (1u << 8))  ? 1 : 0;
    finBosslevel.helped_joe_1    = (m & (1u << 9))  ? 1 : 0;
    finBosslevel.helped_joe_2    = (m & (1u << 10)) ? 1 : 0;
    finBosslevel.helped_musician = (m & (1u << 11)) ? 1 : 0;
}

uint16_t coop_pack_ray_evts_mask(void) {
    const rayevts_t* src = ray_on_poelle ? &SauveRayEvts : &RayEvts;
    uint16_t m = 0u;
    if (src->poing)          m |= (1u << 0);
    if (src->hang)           m |= (1u << 1);
    if (src->helico)         m |= (1u << 2);
    if (src->super_helico)   m |= (1u << 3);
    if (src->handstand_dash) m |= (1u << 4);
    if (src->handstand)      m |= (1u << 5);
    if (src->magicseed)      m |= (1u << 6);
    if (src->grap)           m |= (1u << 7);
    if (src->run)            m |= (1u << 8);
    if (src->firefly)        m |= (1u << 9);
    return m;
}

void coop_unpack_ray_evts_mask(uint16_t m) {
    rayevts_t* dst = ray_on_poelle ? &SauveRayEvts : &RayEvts;
    dst->poing          = (m & (1u << 0)) ? 1 : 0;
    dst->hang           = (m & (1u << 1)) ? 1 : 0;
    dst->helico         = (m & (1u << 2)) ? 1 : 0;
    dst->super_helico   = (m & (1u << 3)) ? 1 : 0;
    dst->handstand_dash = (m & (1u << 4)) ? 1 : 0;
    dst->handstand      = (m & (1u << 5)) ? 1 : 0;
    dst->magicseed      = (m & (1u << 6)) ? 1 : 0;
    dst->grap           = (m & (1u << 7)) ? 1 : 0;
    dst->run            = (m & (1u << 8)) ? 1 : 0;
    bool want_firefly   = (m & (1u << 9)) != 0u;
    if (want_firefly && !dst->firefly && !ray_on_poelle) {
        dst->firefly = 1;
        INIT_LUCIOLE();
    } else if (!want_firefly) {
        dst->firefly = 0;
    }
}

/* --- Local-owned object types (Client keeps these local, Host does not overwrite) --- */

bool coop_client_owns_object_type(uint16_t type) {
    switch (type) {
        case TYPE_94_POING:
        case TYPE_23_RAYMAN:
        case TYPE_16_FALLPLAT:
        case TYPE_17_LIFTPLAT:
        case TYPE_26_CRUMBLE_PLAT:
        case TYPE_49_MOVE_START_PLAT:
        case TYPE_63_MOVE_START_NUA:
        case TYPE_64_SCROLL:
        case TYPE_87_TAMBOUR1:
        case TYPE_88_TAMBOUR2:
        case TYPE_99_RAY_POS:
        case TYPE_137_REDUCTEUR:
        case TYPE_140_PT_GRAPPIN:
        case TYPE_141_NEIGE:
        case TYPE_153_FEE:
        case TYPE_162_UFO_IDC:
        case TYPE_204_BLACK_RAY:
        case TYPE_214_BOUEE_JOE:
        case TYPE_205_BLACK_FIST:
        case TYPE_207_POELLE:
        case TYPE_236_ANNULE_SORT_DARK:
        case TYPE_238_POING_FEE:
            return true;
        default:
            return false;
    }
}

static bool coop_is_multisprite_follow_type(uint16_t type) {
    switch (type) {
        case TYPE_ROULETTE:
        case TYPE_ROULETTE2:
        case TYPE_ROULETTE3:
        case TYPE_BON3:
        case TYPE_CYMBALE:
        case TYPE_CYMBAL2:
        case TYPE_INTERACTPLT:
        case TYPE_TIBETAIN_6:
        case TYPE_TIBETAIN_2:
            return true;
        default:
            return false;
    }
}

static bool coop_client_owns_obj(const obj_t* o) {
    if (o == NULL) return false;
    if (coop_client_owns_object_type(o->type)) return true;
    if (o == star_ray_dev || o == star_ray_der) return true;
    if (o->id == id_Cling_1up || o->id == id_Cling_Pow) return true;
    return false;
}

/* --- Public state accessors --- */

bool coop_is_active(void) { return g_coop.running && g_coop.mode != COOP_MODE_SOLO; }
bool coop_is_host(void) { return g_coop.running && g_coop.mode == COOP_MODE_HOST; }
bool coop_is_client(void) { return g_coop.running && g_coop.mode == COOP_MODE_CLIENT; }
bool coop_is_connected(void) { return g_coop.running && (g_coop.mode == COOP_MODE_HOST || g_coop.connected); }
coop_mode_t coop_get_mode(void) { return g_coop.mode; }
uint8_t coop_local_slot(void) { return g_coop.local_slot; }
uint8_t coop_local_color(void) { return g_coop.local_color; }
uint8_t coop_occupied_color_mask(void) { return g_coop.occupied_color_mask; }
bool coop_is_host_paused(void) { return coop_is_active() && g_coop.host_paused; }
bool coop_is_game_over_waiting(void) { return coop_is_active() && g_coop.game_over_waiting; }

uint8_t coop_connected_player_count(void) {
    if (!coop_is_active()) return 1u;
    if (coop_is_host()) {
        uint8_t count = 1u;
        for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
            if (g_coop.peers[s].active) ++count;
        }
        return count;
    }
    uint8_t count = 0u;
    for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
        if (g_coop.players[s].occupied) ++count;
    }
    return count > 0u ? count : 1u;
}

const coop_player_pose_t* coop_get_player_pose(uint8_t slot) {
    if (slot >= COOP_MAX_PLAYERS) return NULL;
    return &g_coop.players[slot];
}

bool coop_is_remote_slot_visible(uint8_t slot) {
    if (!coop_is_active() || slot >= COOP_MAX_PLAYERS || slot == g_coop.local_slot) {
        return false;
    }
    if (!g_coop.players[slot].occupied) return false;
    uint64_t now = coop_now_ms();
    if (g_coop.player_last_rx_ms[slot] == 0u || now > g_coop.player_last_rx_ms[slot] + 5000u) {
        return false;
    }
    return true;
}

/* --- Reliable event senders --- */

void coop_send_client_event(const coop_client_event_t* ev) {
    uint8_t buf[COOP_NET_MAX_PAYLOAD];
    if (!coop_is_client() || !g_coop.connected || ev == NULL) return;
    size_t n = coop_encode_client_event(ev, buf, sizeof(buf));
    if (n > 0u) {
        (void)coop_net_send_reliable(&g_coop.udp, &g_coop.host_addr, &g_coop.host_rel,
                                     COOP_MSG_CLIENT_EVENT, g_coop.local_slot,
                                     buf, n, coop_now_ms());
    }
}

void coop_broadcast_host_event(const coop_host_event_t* ev) {
    uint8_t buf[COOP_NET_MAX_PAYLOAD];
    if (!coop_is_host() || ev == NULL) return;
    size_t n = coop_encode_host_event(ev, buf, sizeof(buf));
    if (n == 0u) return;
    uint64_t now = coop_now_ms();
    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        if (!g_coop.peers[s].active) continue;
        (void)coop_net_send_reliable(&g_coop.udp, &g_coop.peers[s].addr, &g_coop.peers[s].rel,
                                     COOP_MSG_HOST_EVENT, 0u, buf, n, now);
    }
}

/* --- Start / Stop / CLI Parsing --- */

static void coop_recompute_color_mask(void) {
    uint8_t mask = (uint8_t)(1u << (g_coop.local_color % COOP_MAX_PLAYERS));
    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        if (g_coop.peers[s].active) {
            mask |= (uint8_t)(1u << (g_coop.peers[s].color_id % COOP_MAX_PLAYERS));
        }
    }
    g_coop.occupied_color_mask = mask;
}

static uint8_t coop_alloc_free_color(uint8_t preferred) {
    if (preferred < COOP_MAX_PLAYERS && (g_coop.occupied_color_mask & (1u << preferred)) == 0u) {
        return preferred;
    }
    for (uint8_t c = 0u; c < COOP_MAX_PLAYERS; ++c) {
        if ((g_coop.occupied_color_mask & (1u << c)) == 0u) return c;
    }
    return preferred % COOP_MAX_PLAYERS;
}

static void coop_reset_runtime_session_state(void) {
    for (u8 i = 0u; i < 3u; ++i) {
        g_coop.dark_boss_param[i] = -1;
        g_coop.dark_boss_flag_types[i] = -1;
    }
}

static void coop_clear_dark_boss_flags(void) {
    if (coop_is_client()) {
        for (u8 i = 0u; i < 3u; ++i) {
            if (g_coop.dark_boss_param[i] == 1 && g_coop.dark_boss_flag_types[i] >= 0) {
                flags[g_coop.dark_boss_flag_types[i]] &= ~flags0_0x80_boss;
            }
        }
    }
    coop_reset_runtime_session_state();
}

bool coop_start_host(uint16_t port, const char* bind_ip, uint32_t account_id) {
    bool menu_flag = g_coop.menu_enabled;
    uint32_t prev_account = g_coop.local_account_id;
    coop_stop();
    memset(&g_coop, 0, sizeof(g_coop));
    g_coop.menu_enabled = menu_flag;
    g_coop.local_account_id = account_id ? account_id : prev_account;
    coop_reset_runtime_session_state();
    coop_lan_init(&g_coop.lan);

    uint32_t bind_v4 = 0u; /* INADDR_ANY */
    if (bind_ip != NULL && bind_ip[0] != '\0') {
        coop_addr_t parsed;
        if (coop_addr_parse(bind_ip, port, &parsed)) {
            bind_v4 = parsed.ipv4_host;
        }
    }
    if (port == 0u) port = COOP_DEFAULT_PORT;
    if (!coop_udp_open(&g_coop.udp, bind_v4, port, false)) {
        fprintf(stderr, "[coop] failed to bind UDP port %u\n", (unsigned)port);
        return false;
    }

    g_coop.mode = COOP_MODE_HOST;
    g_coop.running = true;
    g_coop.connected = true;
    g_coop.local_slot = 0u;
    g_coop.local_account_id = account_id ? account_id : 1u;
    g_coop.bind_ipv4 = bind_v4;
    g_coop.bind_port = g_coop.udp.local_port;
    g_coop.local_color = 0u;
    g_coop.world_epoch = 1u;
    g_coop.active_checkpoint_id = -1;
    g_coop.players[0].slot = 0u;
    g_coop.players[0].occupied = 1u;
    g_coop.players[0].color_id = 0u;
    coop_recompute_color_mask();
    fprintf(stderr, "[coop] hosting on UDP port %u\n", (unsigned)g_coop.bind_port);
    return true;
}

bool coop_start_client(const char* host_addr, uint16_t port, uint32_t account_id) {
    bool menu_flag = g_coop.menu_enabled;
    uint32_t prev_account = g_coop.local_account_id;
    coop_stop();
    memset(&g_coop, 0, sizeof(g_coop));
    g_coop.menu_enabled = menu_flag;
    g_coop.local_account_id = account_id ? account_id : prev_account;
    coop_reset_runtime_session_state();
    coop_lan_init(&g_coop.lan);

    if (port == 0u) port = COOP_DEFAULT_PORT;
    if (!coop_addr_parse(host_addr, port, &g_coop.host_addr)) {
        fprintf(stderr, "[coop] invalid host address: %s\n", host_addr ? host_addr : "(null)");
        return false;
    }
    if (!coop_udp_open(&g_coop.udp, 0u, 0u, false)) {
        fprintf(stderr, "[coop] failed to open client UDP socket\n");
        return false;
    }

    g_coop.mode = COOP_MODE_CLIENT;
    g_coop.running = true;
    g_coop.connected = false;
    g_coop.local_slot = 0xFFu;
    g_coop.local_account_id = account_id ? account_id : (uint32_t)(coop_now_ms() & 0xFFFFu) + 2u;
    g_coop.local_color = 1u;
    g_coop.active_checkpoint_id = -1;
    coop_rel_peer_init(&g_coop.host_rel);

    char formatted[48];
    coop_addr_format(&g_coop.host_addr, formatted, sizeof(formatted));
    fprintf(stderr, "[coop] connecting to %s\n", formatted);
    return true;
}

static void coop_online_session_cleanup(void);
static void coop_online_session_tick(void);

void coop_stop(void) {
    bool menu_flag = g_coop.menu_enabled;
    uint32_t account = g_coop.local_account_id;
    if (g_coop.running && g_coop.mode == COOP_MODE_CLIENT && g_coop.connected) {
        coop_client_event_t ev;
        memset(&ev, 0, sizeof(ev));
        ev.kind = COOP_CEVT_DISCONNECT;
        coop_send_client_event(&ev);
    }
    coop_clear_dark_boss_flags();
    if (g_coop.dark2_text_on) {
        TextDark2_Affiche = false;
    }
    coop_online_session_cleanup();
    s_client_reject_reason = 0u;
    coop_lan_close(&g_coop.lan);
    coop_udp_close(&g_coop.udp);
    memset(&g_coop, 0, sizeof(g_coop));
    coop_reset_runtime_session_state();
    g_coop.menu_enabled = menu_flag;
    g_coop.local_account_id = account;
    g_coop.mode = COOP_MODE_SOLO;
    g_coop.active_checkpoint_id = -1;
}

#include "coop_online.c"

static bool coop_parse_endpoint(const char* raw, char* out_host, size_t out_host_cap,
                                uint16_t* out_port) {
    if (raw == NULL || out_host == NULL || out_host_cap < 2u || out_port == NULL) return false;
    while (*raw == ' ' || *raw == '\t') ++raw;
    static const char* const schemes[] = { "udp://", "rayman://", "http://", "https://" };
    for (size_t i = 0u; i < sizeof(schemes) / sizeof(schemes[0]); ++i) {
        size_t slen = strlen(schemes[i]);
        if (strncmp(raw, schemes[i], slen) == 0) {
            raw += slen;
            break;
        }
    }
    char buf[256];
    size_t len = 0u;
    while (raw[len] != '\0' && raw[len] != '/' && raw[len] != ' ' &&
           raw[len] != '\r' && raw[len] != '\n' && len + 1u < sizeof(buf)) {
        buf[len] = raw[len];
        ++len;
    }
    buf[len] = '\0';
    if (len == 0u) return false;

    uint16_t port = COOP_DEFAULT_PORT;
    char* colon = strrchr(buf, ':');
    if (colon != NULL && strchr(buf, ':') == colon) {
        unsigned long p = strtoul(colon + 1, NULL, 10);
        if (p > 0ul && p <= 65535ul) {
            port = (uint16_t)p;
            *colon = '\0';
        }
    }
    if (buf[0] == '\0' || strlen(buf) >= out_host_cap) return false;
    strcpy(out_host, buf);
    *out_port = port;
    return true;
}

bool coop_menu_enabled(void) {
    return g_coop.menu_enabled;
}

bool coop_menu_open(bool is_host, const char* address, uint16_t port) {
    uint32_t account = g_coop.local_account_id;
    coop_stop();
    if (is_host) {
        uint16_t use_port = port != 0u ? port : COOP_DEFAULT_PORT;
        return coop_start_host(use_port, "0.0.0.0", account);
    }
    char host[256];
    uint16_t parsed_port = COOP_DEFAULT_PORT;
    if (!coop_parse_endpoint(address, host, sizeof(host), &parsed_port)) {
        return false;
    }
    if (port != 0u) parsed_port = port;
    return coop_start_client(host, parsed_port, account);
}

void coop_menu_close(void) {
    coop_stop();
}

bool coop_color_request_pending(void) {
    return g_coop.color_request_pending;
}

bool coop_character_picker_should_auto_open(void) {
    return g_coop.character_picker_auto_pending && coop_is_active();
}

void coop_character_picker_mark_opened(void) {
    g_coop.character_picker_auto_pending = false;
}

void coop_parse_args(int argc, char** argv) {
    bool want_host = false;
    bool want_client = false;
    bool want_menu = true;
    bool explicit_menu = false;
    const char* bind_ip = NULL;
    const char* connect_str = NULL;
    uint16_t port = COOP_DEFAULT_PORT;
    uint32_t account = 0u;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--coop-menu") == 0) {
            want_menu = true;
            explicit_menu = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                account = (uint32_t)strtoul(argv[++i], NULL, 10);
            }
        } else if (strcmp(argv[i], "--no-coop-menu") == 0 || strcmp(argv[i], "--solo") == 0) {
            want_menu = false;
        } else if (strcmp(argv[i], "--coop-host") == 0) {
            want_host = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                account = (uint32_t)strtoul(argv[++i], NULL, 10);
            }
        } else if (strcmp(argv[i], "--coop-client") == 0) {
            want_client = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                account = (uint32_t)strtoul(argv[++i], NULL, 10);
            }
        } else if (strcmp(argv[i], "--coop-bind") == 0 && i + 1 < argc) {
            bind_ip = argv[++i];
        } else if (strcmp(argv[i], "--coop-port") == 0 && i + 1 < argc) {
            port = (uint16_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--coop-connect") == 0 && i + 1 < argc) {
            connect_str = argv[++i];
        }
    }

    if ((want_host || want_client) && !explicit_menu) {
        want_menu = false;
    }
    g_coop.menu_enabled = want_menu;
    g_coop.local_account_id = account;

    if (want_host) {
        (void)coop_start_host(port, bind_ip, account);
    } else if (want_client && connect_str != NULL) {
        char host[256];
        uint16_t parsed_port = port;
        if (coop_parse_endpoint(connect_str, host, sizeof(host), &parsed_port)) {
            if (port != 0u && port != COOP_DEFAULT_PORT && strchr(connect_str, ':') == NULL) {
                parsed_port = port;
            }
            (void)coop_start_client(host, parsed_port, account);
        } else {
            (void)coop_start_client(connect_str, port, account);
        }
    }
}

void coop_request_color(uint8_t color_id) {
    color_id %= COOP_MAX_PLAYERS;
    if (coop_is_host()) {
        g_coop.color_request_pending = false;
        g_coop.local_color = color_id;
        g_coop.players[0].color_id = color_id;
        coop_recompute_color_mask();
        coop_host_event_t ev;
        memset(&ev, 0, sizeof(ev));
        ev.kind = COOP_HEVT_COLOR_ASSIGN;
        ev.slot = 0u;
        ev.arg_u8 = color_id;
        ev.arg2_u8 = g_coop.occupied_color_mask;
        coop_broadcast_host_event(&ev);
    } else if (coop_is_client()) {
        g_coop.color_request_pending = true;
        coop_client_event_t ev;
        memset(&ev, 0, sizeof(ev));
        ev.kind = COOP_CEVT_COLOR_CHOICE;
        ev.arg = color_id;
        coop_send_client_event(&ev);
    }
}

void coop_set_host_paused(bool paused) {
    if (!coop_is_host()) return;
    if (g_coop.host_paused == paused) return;
    g_coop.host_paused = paused;
    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_PAUSE_STATE;
    ev.arg_u8 = paused ? 1u : 0u;
    coop_broadcast_host_event(&ev);
}

void coop_continue_begin(void) {
    if (!coop_is_active()) return;
    g_coop.game_over_waiting = false;
    g_coop.continue_decision = 0;
}

void coop_host_notify_continue_choice(bool accept_continue) {
    if (!coop_is_host()) return;
    if (g_coop.continue_decision != 0) return; /* already sent */
    g_coop.continue_decision = accept_continue ? 1 : -1;
    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_CONTINUE_CHOICE;
    ev.arg_u8 = accept_continue ? 1u : 0u;
    coop_broadcast_host_event(&ev);
}

int8_t coop_client_get_continue_decision(void) {
    if (!coop_is_client()) return 0;
    return g_coop.continue_decision;
}

void coop_continue_end(bool gave_up) {
    if (!coop_is_active()) return;
    g_coop.continue_decision = 0;
    g_coop.game_over_waiting = false;
    if (gave_up) {
        /* Reload the last disk save on Host (like vanilla) and return the whole party
           cleanly to the World Map instead of dropping the co-op session. */
        if (coop_is_host() && fichier_selectionne >= 1 && fichier_selectionne <= 3) {
            LoadGameOnDisk(fichier_selectionne);
        }
        fin_du_jeu = 0;
        if (status_bar.lives < 3) {
            status_bar.lives = 3;
        }
        ray.hit_points = 2;
        status_bar.max_hitp = 2;
        if (nb_continue == 0) {
            nb_continue = 5;
        }
        new_world = 1;
        new_level = 0;
        if (coop_is_host()) {
            g_coop.announced_world = 0;
            g_coop.announced_level = 0;
            g_coop.world_epoch++;
        }
    }
}

void coop_host_broadcast_bonus_perfect(int16_t ltime, int16_t mtime, uint8_t state) {
    if (!coop_is_host()) return;
    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_BONUS_PERFECT;
    ev.a = ltime;
    ev.b = mtime;
    ev.arg_u8 = state;
    coop_broadcast_host_event(&ev);
}

bool coop_client_is_bonus_perfect_done(void) {
    return coop_is_client() && g_coop.bonus_perfect_done;
}

void coop_host_broadcast_vignette(uint8_t state, uint8_t page) {
    if (!coop_is_host()) return;
    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_VIGNETTE;
    ev.arg_u8 = state;
    ev.arg2_u8 = page;
    coop_broadcast_host_event(&ev);
}

/* Mr Dark beaten: every player gets the ending and credits, not just the Host */
void coop_host_broadcast_game_won(void) {
    if (!coop_is_host()) return;
    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_GAME_WON;
    coop_broadcast_host_event(&ev);
}

/* After the credits the co-op session goes on: back to the World Map with every level done
   instead of the main menu. Called from DO_VICTOIRE. */
void coop_on_game_won_credits_done(void) {
    if (!coop_is_active()) return;
    doneGameSave();
    You_Win = 0;
    fin_du_jeu = 0;
    fin_dark = 0;
    new_world = 1;
    new_level = 0;
    g_coop.level_change_pending = false;
    if (coop_is_host()) {
        g_coop.announced_world = 0;
        g_coop.announced_level = 0;
        g_coop.world_epoch++;
    }
}

bool coop_client_is_vignette_active(void) {
    return coop_is_client() && g_coop.vignette_active;
}

uint8_t coop_client_vignette_page(void) {
    return g_coop.vignette_target_page;
}

void coop_choose_continue(bool accept_continue) {
    if (!coop_is_host() || !g_coop.game_over_waiting) return;
    g_coop.game_over_waiting = false;
    g_coop.team_wipe_in_progress = false;
    g_coop.team_wipe_anim_started = false;
    g_coop.team_wipe_need_continue = false;

    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_CONTINUE_CHOICE;
    ev.arg_u8 = accept_continue ? 1u : 0u;
    coop_broadcast_host_event(&ev);

    if (accept_continue) {
        status_bar.lives = 3;
        status_bar.max_hitp = 2;
        ray.hit_points = 2;
        fin_continue = 1;
        dead_time = 0;
        ray.flags.alive = 0;
        g_coop.team_wipe_restart_pending = true;
    } else {
        status_bar.lives = 3;
        new_world = 1;
        new_level = 1;
    }
}

void coop_host_return_to_map(void) {
    if (!coop_is_host()) return;
    g_coop.host_paused = false;
    g_coop.announced_world = 0;
    g_coop.announced_level = 0;
    g_coop.world_epoch++;
    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_RETURN_TO_MAP;
    ev.epoch = g_coop.world_epoch;
    ev.a = num_world;
    ev.b = num_level;
    coop_broadcast_host_event(&ev);
    new_world = 1;
    new_level = 1;
}

void coop_host_on_inter_anim_start(void) {
    if (!coop_is_host()) return;
    if (new_world == 1) {
        coop_host_return_to_map();
    } else if (new_level == 1) {
        int16_t tw = num_world_choice > 0 ? num_world_choice : num_world;
        int16_t tl = num_level_choice > 0 ? num_level_choice : num_level;
        g_coop.world_epoch++;
        g_coop.announced_world = tw;
        g_coop.announced_level = tl;
        coop_host_broadcast_level_change(tw, tl, (uint8_t)departlevel, (uint8_t)bonus_map);
    }
}

/* --- Object Wire Snapshot Packing & Unpacking --- */

static void pack_obj_to_wire(const obj_t* o, coop_obj_wire_t* w) {
    w->id = o->id;
    w->type = o->type;
    w->x = (int16_t)o->x;
    w->y = (int16_t)o->y;
    w->speed_x = o->speed_x;
    w->speed_y = o->speed_y;
    w->main_etat = o->main_etat;
    w->sub_etat = o->sub_etat;
    w->anim_index = o->anim_index;
    w->anim_frame = o->anim_frame;
    w->hit_points = o->hit_points;
    w->display_prio = o->display_prio;
    w->scale = o->scale;

    uint16_t fp = 0u;
    if (o->flags.hurtbyfist)     fp |= COOP_OBJW_HURTBYFIST;
    if (o->flags.command_test)   fp |= COOP_OBJW_COMMAND_TEST;
    if (o->flags.alive)          fp |= COOP_OBJW_ALIVE;
    if (o->flags.flip_x)         fp |= COOP_OBJW_FLIP_X;
    if (o->flags.read_commands)  fp |= COOP_OBJW_READ_COMMANDS;
    if (o->flags.follow_enabled) fp |= COOP_OBJW_FOLLOW_ENABLED;
    if (o->flags.flag_0x40)      fp |= COOP_OBJW_FLAG_0X40;
    if (o->flags.anim_changed)   fp |= COOP_OBJW_ANIM_CHANGED;
    if (o->flags.flag_0x100)     fp |= COOP_OBJW_FLAG_0X100;
    if (o->is_active)            fp |= COOP_OBJW_IS_ACTIVE;
    fp |= (uint16_t)(((uint32_t)(o->active_flag & 7)) << COOP_OBJW_ACTIVE_FLAG_SHIFT);
    w->flags_packed = fp;

    w->follow_id = o->follow_id;
    w->follow_x = o->follow_x;
    w->follow_y = o->follow_y;
    w->follow_sprite = o->follow_sprite;
    w->offset_hy = o->offset_hy;
    w->param = o->param;
    w->link = o->link;
    w->iframes_timer = o->iframes_timer;
    w->timer = o->timer;
    w->config = o->config;
}

static void apply_wire_to_obj(const coop_obj_wire_t* w) {
    if (level.objects == NULL || w->id < 0 || w->id >= level.nb_objects) return;
    obj_t* o = &level.objects[w->id];
    if (o->type == TYPE_204_BLACK_RAY) {
        /* Each player's Anti-Rayman is local: spawned by coop_black_ray_trigger_tick */
        return;
    }
    if (coop_client_owns_obj(o)) return;

    /* Sync runtime obj->type swaps (e.g. Space Mama 98<->213, Pirate Watchtower, Breakout bricks)
       and refresh obj->zdc = type_zdc[o->type] so Guest hitboxes always match Host! */
    if (w->type < COUNT(type_zdc) && o->type != w->type) {
        o->type = w->type;
        o->zdc = type_zdc[o->type];
    }

    s16 prev_ox = (s16)o->x;
    s16 prev_oy = (s16)o->y;
    o->x = w->x;
    o->y = w->y;
    o->speed_x = w->speed_x;
    o->speed_y = w->speed_y;

    /* In W1:L6 (Bzzit defeat), Host swaps TYPE_50_MOSKITO's sprites/animations/eta to
       TYPE_MST_COPAIN (moskito.c:200) right when Bzzit lands after falling (main_etat 2 -> copain).
       Mirror that exact pointer swap on Client so Guest renders the crying/hugging Bzzit cutscene
       and never indexes TYPE_50_MOSKITO's smaller eta[] table out-of-bounds! */
    if (o->type == TYPE_50_MOSKITO && o->init_hit_points == 5 && w->hit_points == 0) {
        for (s16 k = 0; k < level.nb_objects; ++k) {
            if (level.objects[k].type == TYPE_MST_COPAIN && level.objects[k].eta != NULL) {
                obj_t* cop = &level.objects[k];
                if (o->eta != cop->eta &&
                    ((o->main_etat == 2u && w->main_etat != 2u) ||
                     (w->main_etat == cop->init_main_etat && w->sub_etat == cop->init_sub_etat &&
                      w->anim_index == cop->anim_index))) {
                    o->sprites = cop->sprites;
                    o->animations = cop->animations;
                    o->img_buffer = cop->img_buffer;
                    o->eta = cop->eta;
                    o->anim_count = cop->anim_count;
                    o->offset_by += 4;
                }
                break;
            }
        }
    }

    u8 prev_medaillon_active = (o->type == TYPE_197_MEDAILLON_TOON && o->is_active) ? 1u : 0u;
    u8 prev_medaillon_sub = o->sub_etat;
    u8 prev_medaillon_frame = o->anim_frame;
    u8 prev_boing_me = o->main_etat;
    s16 prev_boing_y = prev_oy;
    u8 prev_anim_index = o->anim_index;
    u8 prev_anim_frame = o->anim_frame;
    if (o->eta != NULL) {
        o->main_etat = w->main_etat;
        o->sub_etat = w->sub_etat;
    }
    /* Guard anim_index / anim_frame against invalid pointers */
    if (o->animations != NULL && o->anim_count > 0u) {
        o->anim_index = w->anim_index < o->anim_count ? w->anim_index : 0u;
        uint16_t fc = o->animations[o->anim_index].frames_count;
        o->anim_frame = (fc > 0u && w->anim_frame < fc) ? w->anim_frame : 0u;
    } else {
        o->anim_index = w->anim_index;
        o->anim_frame = w->anim_frame;
    }
    o->hit_points = w->hit_points;
    o->display_prio = w->display_prio;
    o->scale = w->scale;

    u8 prev_alive = o->flags.alive;
    uint16_t fp = w->flags_packed;
    o->flags.hurtbyfist     = (fp & COOP_OBJW_HURTBYFIST) ? 1 : 0;
    o->flags.command_test   = (fp & COOP_OBJW_COMMAND_TEST) ? 1 : 0;
    o->flags.alive          = (fp & COOP_OBJW_ALIVE) ? 1 : 0;
    o->flags.flip_x         = (fp & COOP_OBJW_FLIP_X) ? 1 : 0;
    o->flags.read_commands  = (fp & COOP_OBJW_READ_COMMANDS) ? 1 : 0;
    o->flags.follow_enabled = (fp & COOP_OBJW_FOLLOW_ENABLED) ? 1 : 0;
    o->flags.flag_0x40      = (fp & COOP_OBJW_FLAG_0X40) ? 1 : 0;
    o->flags.anim_changed   = (fp & COOP_OBJW_ANIM_CHANGED) ? 1 : 0;
    o->flags.flag_0x100     = (fp & COOP_OBJW_FLAG_0X100) ? 1 : 0;
    s32 was_active = o->is_active;
    o->is_active            = (fp & COOP_OBJW_IS_ACTIVE) ? 1 : 0;
    o->active_flag          = (s32)((fp & COOP_OBJW_ACTIVE_FLAG_MASK) >> COOP_OBJW_ACTIVE_FLAG_SHIFT);
    if (was_active && !o->is_active && (flags[o->type] & flags0_1_always)) {
        del_alwobj(o->id);
    }

    o->follow_id = w->follow_id;
    /* Never overwrite local grapple-ring swing angle/length/direction (follow_x/y, link) on
       TYPE_140_PT_GRAPPIN so multiple players can swing on the same ring simultaneously!
       And never overwrite per-player follow_sprite / follow_x / follow_y on multi-sprite
       platforms (ROULETTE/2/3, CYMBALE, BON3, etc.) — instead compute exact vanilla
       CALC_FOLLOW_SPRITE_SPEED() locally for Client's own follow_sprite! */
    if (o->type == TYPE_140_PT_GRAPPIN) {
        o->follow_sprite = w->follow_sprite;
    } else if (coop_is_multisprite_follow_type(o->type)) {
        o->link = w->link;
        if (o->flags.follow_enabled && o->animations != NULL && o->sprites != NULL &&
            o->anim_count > 0u && prev_anim_index < o->anim_count && o->anim_index < o->anim_count) {
            anim_t* anim_new = &o->animations[o->anim_index];
            anim_t* anim_old = &o->animations[prev_anim_index];
            u16 l1 = anim_new->layers_per_frame & 0x3FFFu;
            u16 l2 = anim_old->layers_per_frame & 0x3FFFu;
            if (o->follow_sprite < l1 && o->follow_sprite < l2 &&
                prev_anim_frame < anim_old->frames_count && o->anim_frame < anim_new->frames_count) {
                s16 acc_x = o->follow_x;
                s16 acc_y = o->follow_y;
                CALC_FOLLOW_SPRITE_SPEED(o, anim_new, anim_old, prev_anim_frame);
                o->follow_x = (s16)(o->follow_x + acc_x);
                o->follow_y = (s16)(o->follow_y + acc_y);
            }
        }
    } else {
        o->follow_x = w->follow_x;
        o->follow_y = w->follow_y;
        o->link = w->link;
        o->follow_sprite = w->follow_sprite;
    }

    /* When Host triggers a Generating Door (flags.alive 1 -> 0), unleash any linked
       client-owned objects (e.g. TYPE_26_CRUMBLE_PLAT, TYPE_63_MOVE_START_NUA,
       TYPE_49_MOVE_START_PLAT, TYPE_137_REDUCTEUR, TYPE_207_POELLE) locally on Client
       because Host skips wire-syncing client-owned objects. */
    if (o->type == TYPE_164_GENERATING_DOOR && prev_alive && !o->flags.alive) {
        s16 linked_id = o->link;
        if (linked_id >= 0 && linked_id < level.nb_objects && linked_id != o->id) {
            s16 guard = 0;
            do {
                obj_t* linked_obj = &level.objects[linked_id];
                if (coop_client_owns_object_type(linked_obj->type) &&
                    !((flags[linked_obj->type] & flags1_2_is_collectible) && bonus_taken(linked_obj->id))) {
                    obj_init(linked_obj);
                    linked_obj->flags.alive = 1;
                    make_active(linked_obj, false);
                    if (linked_obj->type == TYPE_CRUMBLE_PLAT ||
                        linked_obj->type == TYPE_MOVE_START_NUA ||
                        linked_obj->type == TYPE_MOVE_START_PLAT ||
                        linked_obj->type == TYPE_FALLPLAT ||
                        linked_obj->type == TYPE_LIFTPLAT ||
                        linked_obj->type == TYPE_TAMBOUR1 ||
                        linked_obj->type == TYPE_TAMBOUR2 ||
                        linked_obj->type == TYPE_PT_GRAPPIN) {
                        linked_obj->flags.flip_x = 0;
                    }
                }
                s16 prev_id = linked_id;
                linked_id = link_init[linked_obj->id];
                suppressFromLinkList(linked_obj);
                if (prev_id == linked_id || ++guard > level.nb_objects) {
                    break;
                }
            } while (linked_id >= 0 && linked_id < level.nb_objects);
        }
    }
    o->offset_hy = w->offset_hy;
    o->param = w->param;
    o->iframes_timer = w->iframes_timer;
    o->timer = w->timer;
    o->config = w->config;

    o->screen_x = (s16)(o->x - xmap + 8);
    o->screen_y = (s16)(o->y - ymap);

    /* Spring clouds (BOING_PLAT / BIG_BOING_PLAT): exact vanilla auto-catapult on Client
       when Host finishes the upward rebound (main_etat 2 -> 0) while Client is still riding! */
    if ((o->type == TYPE_BOING_PLAT || o->type == TYPE_BIG_BOING_PLAT) &&
        prev_boing_me == 2u && o->main_etat == 0u && ray.follow_id == o->id) {
        ray.y += (s16)(o->init_y - prev_boing_y);
        if (ray.main_etat == 0 && (ray.sub_etat == 11 || ray.sub_etat == 12)) {
            RAY_THROW_FIST();
        }
        set_main_and_sub_etat(&ray, 0, 0);
        button_released = 1;
        ray_jump();
        o->ray_dist = 10000;
        jump_time = 12;
    } else if (ray.follow_id == o->id && o->flags.follow_enabled && o->flags.alive &&
               o->is_active && o->animations != NULL) {
        /* Carry Client horizontally by exact Host wire delta (dx) and lock feet vertically to
           the exact top surface (new_ry). RAY_FOLLOW() skips other_obj->speed_x/y on Client
           for Host-synced objects so bouncing plums / moving platforms NEVER double-apply
           speed_y into BTYP_HURT spikes/berries underneath and never jitter horizontally! */
        s16 dx = (s16)(o->x - prev_ox);
        if (dx != 0 && Abs(dx) <= 48) {
            s32 check_x = (s32)ray.x + dx + ray.offset_bx;
            s32 check_y = (s32)ray.y + ray.offset_by - 8;
            if (!(block_flags[BTYP(check_x >> 4, check_y >> 4)] & (1u << BLOCK_FULLY_SOLID))) {
                ray.x = (s16)(ray.x + dx);
            }
        }
        s16 sx = 0, sy = 0, sw = 0, sh = 0;
        if (GET_SPRITE_POS(o, o->follow_sprite, &sx, &sy, &sw, &sh)) {
            s16 new_ry = (s16)(sy + o->offset_hy - ray.offset_by);
            if (Abs(new_ry - ray.y) <= 48) {
                ray.y = new_ry;
            }
        }
        calc_obj_pos(&ray);
    }

    if (o->type == TYPE_197_MEDAILLON_TOON) {
        if (o->is_active) {
            o->x = (s16)(xmap - (o->offset_bx - 160));
            o->y = (s16)(ymap - o->offset_by);
            o->screen_x = (s16)(o->x - xmap + 8);
            o->screen_y = (s16)(o->y - ymap);
        }
        if (!prev_medaillon_active && o->is_active) {
            if (!snd_flag_medaillon) {
                mute_snd_bouclant();
                snd_flag_medaillon = true;
            }
        }
        if (o->is_active && o->sub_etat >= 32 && o->sub_etat <= 37) {
            if (prev_medaillon_frame != 41 && o->anim_frame == 41) {
                PlaySnd(192, o->id);
            } else if (prev_medaillon_frame != 64 && o->anim_frame == 64) {
                PlaySnd(193, o->id);
            }
        }
        if ((prev_medaillon_active && !o->is_active) || (prev_medaillon_sub != 38 && o->sub_etat == 38)) {
            if (snd_flag_medaillon) {
                snd_flag_medaillon = false;
                PlaySnd(61, -1);
            }
        }
    }

    if ((uint16_t)w->id < COOP_MAX_LEVEL_OBJECTS) {
        g_coop.client_obj_synced[w->id] = true;
    }
}

/* --- Capture Local Player Pose --- */

static void capture_local_pose(coop_player_pose_t* out) {
    memset(out, 0, sizeof(*out));
    out->slot = g_coop.local_slot;
    out->occupied = 1u;
    out->lifecycle = g_coop.local_lifecycle;
    out->color_id = g_coop.local_color;
    out->tick = g_coop.tick;
    out->x = (int16_t)ray.x;
    out->y = (int16_t)ray.y;
    out->speed_x = ray.speed_x;
    out->speed_y = ray.speed_y;
    out->main_etat = ray.main_etat;
    out->sub_etat = ray.sub_etat;
    out->anim_index = ray.anim_index;
    out->anim_frame = ray.anim_frame;
    out->scale = ray.scale;

    uint16_t fl = 0u;
    if (ray.flags.flip_x) fl |= COOP_POSE_FLAG_FLIP_X;
    if (ray.flags.alive)  fl |= COOP_POSE_FLAG_ALIVE;
    if (ray.is_active)    fl |= COOP_POSE_FLAG_ACTIVE;
    if (RayEvts.tiny)     fl |= COOP_POSE_FLAG_TINY;
    if (ray_mode == MODE_2_RAY_ON_MS || ray_mode == MODE_4_MORT_DE_RAYMAN_ON_MS) {
        fl |= COOP_POSE_FLAG_ON_MS;
    }
    if (ray_on_poelle)    fl |= COOP_POSE_FLAG_ON_POELLE;
    if (g_coop.local_lifecycle == COOP_LIFE_ALIVE && but2pressed()) fl |= COOP_POSE_FLAG_ACTION;
    out->flags = fl;

    out->hp = ray.hit_points;
    out->max_hp = status_bar.max_hitp;
    out->follow_id = ray.follow_id;
    out->ring_id = (ray.main_etat == 7) ? id_obj_grapped : -1;
    out->cam_x = xmap;
    out->cam_y = ymap;

    if (poing.is_active && poing_obj != NULL && poing_obj->is_active) {
        out->fist_active = 1u;
        out->fist_sub_etat = poing_obj->sub_etat;
        out->fist_flip_x = poing_obj->flags.flip_x ? 1u : 0u;
        out->fist_anim_index = poing_obj->anim_index;
        out->fist_anim_frame = poing_obj->anim_frame;
        out->fist_damage = poing.damage;
        out->fist_x = (int16_t)poing_obj->x;
        out->fist_y = (int16_t)poing_obj->y;
        out->fist_speed_x = poing_obj->speed_x;
    }

    /* Own Anti-Rayman once it is visible (it chases this player's own rayStack) */
    if (!dans_la_map_monde && level.objects != NULL &&
        black_ray_obj_id >= 0 && black_ray_obj_id < level.nb_objects) {
        const obj_t* br = &level.objects[black_ray_obj_id];
        if (br->flags.alive && br->is_active && br->display_prio != 0) {
            out->shadow_x = (int16_t)br->x;
            out->shadow_y = (int16_t)br->y;
            out->shadow_anim_index = br->anim_index;
            out->shadow_anim_frame = br->anim_frame;
            out->shadow_scale = br->scale;
            out->shadow_flags = (uint8_t)(COOP_SHADOW_VISIBLE |
                                          (br->flags.flip_x ? COOP_SHADOW_FLIP_X : 0u));
        }
    }

    /* Track per-player held falling O-ring (while hanging) or departed start-cloud/platform */
    out->start_plat_id = -1;
    if (!dans_la_map_monde && level.objects != NULL) {
        bool reported_ring = false;
        if (ray.main_etat == 7 && id_obj_grapped >= 0 && id_obj_grapped < level.nb_objects) {
            const obj_t* rg = &level.objects[id_obj_grapped];
            if (rg->type == TYPE_140_PT_GRAPPIN && rg->flags.alive && rg->is_active) {
                out->start_plat_id = rg->id;
                out->start_plat_x = (int16_t)rg->x;
                out->start_plat_y = (int16_t)rg->y;
                out->start_plat_anim_index = rg->anim_index;
                out->start_plat_anim_frame = rg->anim_frame;
                out->start_plat_flip_x = rg->flags.flip_x ? 1u : 0u;
                reported_ring = true;
            }
        }
        /* Frying pan being ridden: teammates draw it as a ghost in this player's colour */
        if (!reported_ring && ray_on_poelle) {
            for (s16 i = 0; i < level.nb_objects; ++i) {
                const obj_t* pan = &level.objects[i];
                if (pan->type == TYPE_207_POELLE && pan->is_active && pan->flags.alive &&
                    pan->main_etat == 0 && pan->sub_etat == 1) {
                    out->start_plat_id = pan->id;
                    out->start_plat_x = (int16_t)pan->x;
                    out->start_plat_y = (int16_t)pan->y;
                    out->start_plat_anim_index = pan->anim_index;
                    out->start_plat_anim_frame = pan->anim_frame;
                    out->start_plat_flip_x = pan->flags.flip_x ? 1u : 0u;
                    reported_ring = true;
                    break;
                }
            }
        }
        if (ray.follow_id >= 0 && ray.follow_id < level.nb_objects) {
            u16 ft = level.objects[ray.follow_id].type;
            if (ft == TYPE_17_LIFTPLAT || ft == TYPE_49_MOVE_START_PLAT || ft == TYPE_63_MOVE_START_NUA ||
                ft == TYPE_162_UFO_IDC || ft == TYPE_214_BOUEE_JOE) {
                g_coop.local_start_plat_id = ray.follow_id;
            }
        }
        if (!reported_ring && g_coop.local_start_plat_id >= 0 && g_coop.local_start_plat_id < level.nb_objects) {
            const obj_t* sp = &level.objects[g_coop.local_start_plat_id];
            if ((sp->type == TYPE_17_LIFTPLAT || sp->type == TYPE_49_MOVE_START_PLAT ||
                 sp->type == TYPE_63_MOVE_START_NUA || sp->type == TYPE_162_UFO_IDC ||
                 sp->type == TYPE_214_BOUEE_JOE) &&
                sp->flags.alive && sp->is_active &&
                (Abs(sp->x - sp->init_x) > 2 ||
                 (sp->type != TYPE_214_BOUEE_JOE && Abs(sp->y - sp->init_y) > 2) || /* buoy y bobs on the waves */
                 ray.follow_id == sp->id)) {
                out->start_plat_id = sp->id;
                out->start_plat_x = (int16_t)sp->x;
                out->start_plat_y = (int16_t)sp->y;
                out->start_plat_anim_index = sp->anim_index;
                out->start_plat_anim_frame = sp->anim_frame;
                out->start_plat_flip_x = sp->flags.flip_x ? 1u : 0u;
            } else if (!sp->is_active || !sp->flags.alive) {
                g_coop.local_start_plat_id = -1;
            }
        }
    }
}

/* --- Host: Build & Send World Header + Delta Object Updates --- */

static void host_capture_world_header(coop_world_header_t* h) {
    memset(h, 0, sizeof(*h));
    h->tick = g_coop.tick;
    h->epoch = g_coop.world_epoch;
    h->map_time = (uint32_t)map_time;
    if (g_coop.announced_world > 0 && g_coop.announced_level > 0) {
        h->world = (uint16_t)g_coop.announced_world;
        h->level = (uint16_t)g_coop.announced_level;
    } else {
        h->world = (uint16_t)num_world;
        h->level = (uint16_t)num_level;
    }

    uint16_t fl = 0u;
    if (scrollLocked)             fl |= COOP_WHDR_SCROLL_LOCKED;
    if (g_coop.host_paused)       fl |= COOP_WHDR_HOST_PAUSED;
    if (fin_boss)                 fl |= COOP_WHDR_FIN_BOSS;
    if (boss_mort)                fl |= COOP_WHDR_BOSS_MORT;
    if (IsBossThere)              fl |= COOP_WHDR_IS_BOSS_THERE;
    if (MapAvecPluieOuNeige)      fl |= COOP_WHDR_SNOW_ACTIVE;
    if (g_coop.game_over_waiting) fl |= COOP_WHDR_GAME_OVER_WAIT;
    if (dans_la_map_monde && g_coop.announced_world <= 0) fl |= COOP_WHDR_IN_WORLD_MAP;
    if (bonus_map)                fl |= COOP_WHDR_BONUS_MAP;
    if (eau_obj_id >= 0 && num_world == world_3_mountain) fl |= COOP_WHDR_WATER_CLAMP;
    if (num_world == world_5_cave && num_level == 10 && pixels_enfonce > 0) fl |= COOP_WHDR_LAVA_CLAMP;
    if (!dans_la_map_monde &&
        (gele == 2 ||
         (ray.main_etat == 3 && (ray.sub_etat == 23 || ray.sub_etat == 7)) ||
         (ray.main_etat == 6 && ray.sub_etat == 14))) {
        fl |= COOP_WHDR_SIGNPOST_WIN;
    }
    if (!dans_la_map_monde && gele == 1) {
        fl |= COOP_WHDR_MEDAILLON_GELE;
    }
    h->flags = fl;

    h->team_lives = status_bar.lives;
    h->team_tings = status_bar.num_wiz;
    h->occupied_color_mask = g_coop.occupied_color_mask;
    h->fin_boss_mask = coop_pack_fin_boss_mask();
    h->ray_evts_mask = coop_pack_ray_evts_mask();

    h->boss_phase = Phase;
    h->sax_saved_hp = (uint8_t)Sax.saved_hp;

    /* Find active boss HP for guest HUD bar */
    if (level.objects != NULL) {
        for (s16 i = 0; i < level.nb_objects; ++i) {
            const obj_t* o = &level.objects[i];
            if ((flags[o->type] & flags0_0x80_boss) && o->flags.alive) {
                h->boss_hp = o->hit_points;
                h->boss_max_hp = o->init_hit_points;
                break;
            }
        }
    }

    h->boss_scroll_start_x = scroll_start_x;
    h->boss_scroll_end_x = scroll_end_x;
    h->boss_scroll_start_y = scroll_start_y;
    h->boss_scroll_end_y = scroll_end_y;
    h->checkpoint_obj_id = g_coop.active_checkpoint_id;
    h->pixels_enfonce = (int16_t)pixels_enfonce;
    h->env_scroll_end_y = scroll_end_y;

    /* World map state */
    h->world_map_node = (uint8_t)num_world_choice;
    h->world_map_dir = (uint8_t)ray.flags.flip_x;
    h->world_map_x = (int16_t)ray.x;
    h->world_map_y = (int16_t)ray.y;
    h->world_map_cam_x = xmap;
    h->world_map_cam_y = ymap;
    h->world_map_jum_x = (int16_t)JumellePosX;
    h->world_map_jum_y = (int16_t)JumellePosY;
    h->world_map_jum_amp = (uint16_t)MAX(0, MIN(65535, JumelleZoomAmp));
    h->world_map_jum_r = (uint8_t)MAX(25, MIN(64, RayonJumelle));
    h->world_map_jum_auto = ModeAutoJumelle;
    if (dans_la_map_monde && (ray.main_etat == 1 || ray.speed_x != 0 || ray.speed_y != 0)) {
        h->flags |= COOP_WHDR_WORLD_MAP_MOV;
    }
    for (size_t i = 0u; i < COOP_MAX_WORLD_NODES; ++i) {
        h->world_map_state[i] = t_world_info[i].state;
        h->world_map_cages[i] = t_world_info[i].nb_cages;
    }
}

static void host_send_world_objs_to_peer(coop_peer_conn_t* peer,
                                         const coop_obj_wire_t* objs,
                                         uint16_t count,
                                         uint8_t full_sync) {
    uint8_t buf[COOP_NET_MAX_PAYLOAD];
    uint16_t offset = 0u;
    while (offset < count) {
        uint8_t chunk = (uint8_t)((count - offset) > COOP_OBJS_MAX_PER_PACKET
                                      ? COOP_OBJS_MAX_PER_PACKET
                                      : (count - offset));
        size_t n = coop_encode_world_objs(g_coop.tick, g_coop.world_epoch, full_sync,
                                          objs + offset, chunk, buf, sizeof(buf));
        if (n > 0u) {
            (void)coop_net_send_unreliable(&g_coop.udp, &peer->addr, &peer->rel,
                                           COOP_MSG_WORLD_OBJS, 0u, buf, n);
        }
        offset = (uint16_t)(offset + chunk);
    }
}

static void host_broadcast_frame(void) {
    uint8_t hdr_buf[COOP_NET_MAX_PAYLOAD];
    coop_world_header_t hdr;
    host_capture_world_header(&hdr);
    size_t hdr_len = coop_encode_world_header(&hdr, hdr_buf, sizeof(hdr_buf));

    /* Capture host pose into slot 0 */
    capture_local_pose(&g_coop.players[0]);
    g_coop.player_last_rx_ms[0] = coop_now_ms();

    /* Collect changed objects + a rolling baseline slice (12 objects/tick) so any lost UDP packet self-heals */
    coop_obj_wire_t delta_objs[COOP_MAX_LEVEL_OBJECTS];
    uint16_t delta_count = 0u;
    coop_obj_wire_t all_objs[COOP_MAX_LEVEL_OBJECTS];
    uint16_t all_count = 0u;

    bool any_needs_full = false;
    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        if (g_coop.peers[s].active && g_coop.peers[s].needs_full_sync) {
            any_needs_full = true;
            break;
        }
    }

    if (!dans_la_map_monde && level.objects != NULL && level.nb_objects > 0) {
        s16 nb = level.nb_objects;
        if ((uint16_t)nb > COOP_MAX_LEVEL_OBJECTS) nb = (s16)COOP_MAX_LEVEL_OBJECTS;

        uint16_t sweep_start = g_coop.baseline_sweep_cursor;
        uint16_t sweep_end = (uint16_t)(sweep_start + 12u);
        g_coop.baseline_sweep_cursor = (sweep_end >= (uint16_t)nb) ? 0u : sweep_end;

        for (s16 i = 0; i < nb; ++i) {
            const obj_t* o = &level.objects[i];
            if (coop_client_owns_object_type(o->type) && o->type != TYPE_204_BLACK_RAY) continue;
            coop_obj_wire_t cur;
            pack_obj_to_wire(o, &cur);

            if (any_needs_full) {
                all_objs[all_count++] = cur;
            }
            bool changed = !g_coop.last_sent_valid[i] ||
                           !coop_obj_wire_equal(&cur, &g_coop.last_sent_objs[i]);
            bool in_sweep = ((uint16_t)i >= sweep_start && (uint16_t)i < sweep_end);
            if (changed || in_sweep) {
                delta_objs[delta_count++] = cur;
                g_coop.last_sent_objs[i] = cur;
                g_coop.last_sent_valid[i] = true;
            }
        }
    }

    /* Send header, player poses, and world objects to each active peer */
    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        coop_peer_conn_t* peer = &g_coop.peers[s];
        if (!peer->active) continue;

        if (hdr_len > 0u) {
            (void)coop_net_send_unreliable(&g_coop.udp, &peer->addr, &peer->rel,
                                           COOP_MSG_WORLD_HEADER, 0u, hdr_buf, hdr_len);
        }

        /* Broadcast every other player's pose to this peer */
        for (uint8_t ps = 0u; ps < COOP_MAX_PLAYERS; ++ps) {
            if (ps == s || !g_coop.players[ps].occupied) continue;
            uint8_t pbuf[COOP_NET_MAX_PAYLOAD];
            size_t pn = coop_encode_player_pose(&g_coop.players[ps], pbuf, sizeof(pbuf));
            if (pn > 0u) {
                (void)coop_net_send_unreliable(&g_coop.udp, &peer->addr, &peer->rel,
                                               COOP_MSG_PLAYER_POSE, ps, pbuf, pn);
            }
        }

        if (!dans_la_map_monde) {
            if (peer->needs_full_sync && all_count > 0u) {
                host_send_world_objs_to_peer(peer, all_objs, all_count, 1u);
                peer->needs_full_sync = false;
            } else if (delta_count > 0u) {
                host_send_world_objs_to_peer(peer, delta_objs, delta_count, 0u);
            }
        }
    }
}

/* --- Host: Handle Reliable Guest Interaction Events --- */

static void host_handle_guest_fist_hit(uint8_t slot, const coop_client_event_t* ev) {
    if (level.objects == NULL || ev->obj_id < 0 || ev->obj_id >= level.nb_objects) return;
    if (poing_obj == NULL) return;
    obj_t* obj = &level.objects[ev->obj_id];
    if (!obj->flags.alive || obj->display_prio == 0) return;

    /* Temporarily ensure object is active if it was just outside host view */
    s32 prev_active = obj->is_active;
    obj->is_active = 1;
    calc_obj_pos(obj);

    /* Save Host poing & ray state */
    poing_t saved_poing = poing;
    obj_t saved_poing_obj = *poing_obj;
    obj_t saved_ray = ray;
    s16 saved_zdc_x = ray_zdc_x, saved_zdc_y = ray_zdc_y;
    s16 saved_zdc_w = ray_zdc_w, saved_zdc_h = ray_zdc_h;

    /* Bind Guest fist + ray geometry */
    poing.is_active = 1;
    poing.damage = ev->damage > 0u ? ev->damage : 1u;
    poing.is_returning = (ev->flags & 2u) ? 1 : 0;
    poing.charge = ev->charge;
    poing_obj->x = ev->x;
    poing_obj->y = ev->y;
    poing_obj->speed_x = ev->speed_x;
    poing_obj->speed_y = ev->speed_y;
    poing_obj->flags.flip_x = (ev->flags & 1u) ? 1 : 0;
    poing_obj->is_active = 1;
    poing_obj->flags.alive = 1;
    calc_obj_pos(poing_obj);

    ray.x = ev->ray_x;
    ray.y = ev->ray_y;
    ray.flags.flip_x = (ev->flags & 4u) ? 1 : 0;
    calc_obj_pos(&ray);
    GET_RAY_ZDC(&ray, &ray_zdc_x, &ray_zdc_y, &ray_zdc_w, &ray_zdc_h);

    /* Run EXACT VANILLA poing_collision callback! */
    if (obj->hit_points != 0 && (get_eta(obj)->flags & 8)) {
        u8 old_cages = t_world_info[world_index].nb_cages;
        s16 old_lives = status_bar.lives;
        uint16_t old_boss_mask = coop_pack_fin_boss_mask();

        ObjectsFonctions[obj->type].poing_collision(obj, ev->sprite_id);
        obj->gravity_value_1 = 0;
        s32 anim_spd = get_eta(obj)->anim_speed >> 4;
        if (!(anim_spd == 10 || anim_spd == 11)) {
            obj->gravity_value_2 = 0;
        }

        if (t_world_info[world_index].nb_cages > old_cages) {
            coop_host_broadcast_pickup(COOP_PICKUP_CAGE, slot, (int16_t)world_index,
                                       (int16_t)t_world_info[world_index].nb_cages);
        }
        if (status_bar.lives > old_lives) {
            coop_host_broadcast_pickup(COOP_PICKUP_ONEUP, slot, status_bar.lives, 0);
        }
        uint16_t new_boss_mask = coop_pack_fin_boss_mask();
        if (new_boss_mask != old_boss_mask) {
            coop_host_event_t bev;
            memset(&bev, 0, sizeof(bev));
            bev.kind = COOP_HEVT_BOSS_VICTORY;
            bev.mask = new_boss_mask;
            coop_broadcast_host_event(&bev);
        }
    }

    if (!prev_active && !obj->flags.alive) {
        obj->is_active = 0;
    }

    /* Restore Host state */
    poing = saved_poing;
    *poing_obj = saved_poing_obj;
    ray = saved_ray;
    ray_zdc_x = saved_zdc_x;
    ray_zdc_y = saved_zdc_y;
    ray_zdc_w = saved_zdc_w;
    ray_zdc_h = saved_zdc_h;
}


/* Per-player Mr Dark triggers. In vanilla the first step off the spawn point scrolls the camera
   and wakes Mr Dark, so a player counts as having entered his zone once they left their own
   spawn point (only checked while alive). */
static bool coop_local_left_spawn(void) {
    if (!g_coop.spawn_valid) {
        g_coop.spawn_valid = true;
        g_coop.spawn_x = ray.x;
    }
    return Abs(ray.x - g_coop.spawn_x) >= 8;
}

/* Anti-Rayman: Mr Dark's spell (TYPE_215_DARK_SORT sub_etat 4, host-run and synced) arms
   it; each player spawns their own once they have left their spawn point. */
static void coop_black_ray_trigger_tick(void) {
    if (level.objects == NULL || black_ray_obj_id < 0 || black_ray_obj_id >= level.nb_objects) return;
    if (!g_coop.br_armed) {
        for (s16 i = 0; i < level.nb_objects; ++i) {
            const obj_t* o = &level.objects[i];
            if (o->type == TYPE_215_DARK_SORT && o->is_active && o->main_etat == 0 && o->sub_etat == 4) {
                g_coop.br_armed = true;
                break;
            }
        }
    }
    if (g_coop.local_lifecycle != COOP_LIFE_ALIVE || !ray.flags.alive || ray_mode == 3) return;
    if (!coop_local_left_spawn() || !g_coop.br_armed || g_coop.br_triggered) return;
    g_coop.br_triggered = true;
    obj_t* br = &level.objects[black_ray_obj_id];
    if (br->flags.alive) return;
    br->hit_points = 0xFE;
    br->flags.flip_x = 0;
    set_main_and_sub_etat(br, 0, 0);
    br->x = ray.x;
    br->y = ray.y;
    br->init_x = ray.x;
    br->init_y = ray.y;
    br->display_prio = 0;
    ray_stack_is_full = false;
    ray_pos_in_stack = 0;
    black_pos_in_stack = 0;
    br->flags.alive = 1;
    br->is_active = 1;
    add_alwobj(br);
}

/* Mr Dark's curse spells (TYPE_215_DARK_SORT sub_etat 0..3: forced run, reversed controls, tiny,
   no fist) home onto one player. When a curse lands, the Host records its type and landing spot
   and broadcasts COOP_HEVT_DARK_CURSE reliably. Each player is cursed locally, once, when their
   own Rayman is at that spot: right away for whoever was hit, later for a teammate who arrives
   there. Forced run stays on until the spell-cancel sparkles (TYPE_236) end it. */
static void coop_record_landed_curse(int16_t type, int16_t x, int16_t y) {
    if (type < 0 || type > 3) return;
    for (uint8_t i = 0u; i < g_coop.dark_curse_count; ++i) {
        const coop_landed_curse_t* c = &g_coop.dark_curses[i];
        if (c->type == type && Abs(c->x - x) <= 16 && Abs(c->y - y) <= 16) {
            return;
        }
    }
    if (g_coop.dark_curse_count < COOP_MAX_LANDED_CURSES) {
        coop_landed_curse_t* dst = &g_coop.dark_curses[g_coop.dark_curse_count++];
        dst->type = type;
        dst->x = x;
        dst->y = y;
        dst->applied = false;
    }
}

void coop_host_record_dark_curse(int16_t sub_etat, int16_t x, int16_t y) {
    if (!coop_is_host() || sub_etat < 0 || sub_etat > 3) return;
    coop_record_landed_curse(sub_etat, x, y);
    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_DARK_CURSE;
    ev.arg_u8 = (uint8_t)sub_etat;
    ev.epoch = g_coop.world_epoch;
    ev.a = x;
    ev.b = y;
    coop_broadcast_host_event(&ev);
}

void coop_dark_curse_cancelled(void) {
    g_coop.force_run_cursed = false;
}

static void coop_dark_curse_tick(void) {
    if (level.objects == NULL) return;
    if (g_coop.local_lifecycle != COOP_LIFE_ALIVE || !ray.flags.alive || ray_mode == 3) return;
    if (g_coop.force_run_cursed && RayEvts.force_run == 0) {
        RayEvts.force_run = 2;
        RayEvts.run = 1;
    }
    s32 rx = ray.x + ray.offset_bx;
    s32 ry = ray.y + ray.offset_by;
    for (u8 i = 0u; i < g_coop.dark_curse_count; ++i) {
        coop_landed_curse_t* c = &g_coop.dark_curses[i];
        if (c->applied || Abs(rx - c->x) > 160 || Abs(ry - c->y) > 240) continue;
        c->applied = true;
        if (!(c->type == 2 && RayEvts.tiny)) { /* RAY_DEMIRAY toggles: never undo tiny */
            DARK_SORT_CURSE_RAY(c->type);
        }
        if (c->type == 0) {
            g_coop.force_run_cursed = true;
        }
    }
}
/* Mr Dark's fight: while Rayman has no fist, his fist object is a scene prop that hangs on Mr
   Dark's rope and is later carried back by two electoons (TYPE_108). The Host moves its own
   poing_obj; a Guest's poing_obj is its own local fist, so mirror the prop there. */
static void coop_client_dark_fist_prop_tick(void) {
    if (!coop_is_client() || poing_obj == NULL || corde_dark_obj_id == -1 || level.objects == NULL) {
        g_coop.fist_prop_shown = false;
        return;
    }
    if (RayEvts.poing) {
        if (g_coop.fist_prop_shown) {
            /* Electoons handed the fist back (ToonDonnePoing): a golden fist from now on */
            g_coop.fist_prop_shown = false;
            poing_obj->init_sub_etat = 8;
            poing_obj->is_active = false;
            poing_obj->flags.alive = false;
        }
        return;
    }
    if (poing.is_active) return;

    s16 px = 0, py = 0;
    bool found = false;
    for (s16 i = 0; i < level.nb_objects && !found; ++i) {
        const obj_t* toon = &level.objects[i];
        if (toon->type != TYPE_108_DARK2_PINK_FLY || toon->param == 0 ||
            toon->link < 0 || toon->link >= level.nb_objects) {
            continue;
        }
        const obj_t* other = &level.objects[toon->link];
        if (other->param == 0 || (!toon->is_active && !other->is_active)) continue;
        if (toon->is_active && other->is_active) {
            px = (s16)(((toon->x + toon->offset_bx + other->x + other->offset_bx) >> 1) - poing_obj->offset_bx);
            py = (s16)(((toon->y + toon->offset_by + other->y + other->offset_by) >> 1) - poing_obj->offset_by);
        } else {
            const obj_t* carrier = toon->is_active ? toon : other;
            px = (s16)(carrier->x + carrier->offset_bx - poing_obj->offset_bx);
            py = (s16)(carrier->y + carrier->offset_by - poing_obj->offset_by);
        }
        found = true;
    }
    if (!found) {
        const obj_t* rope = &level.objects[corde_dark_obj_id];
        if (!rope->is_active) {
            g_coop.fist_prop_shown = false;
            return;
        }
        px = (s16)(rope->x + rope->offset_bx - poing_obj->offset_bx);
        py = (s16)(rope->y + rope->offset_by - poing_obj->offset_by - 5);
    }
    if (poing_obj->main_etat != 5 || poing_obj->sub_etat != 64) {
        set_main_and_sub_etat(poing_obj, 5, 64);
    }
    poing_obj->x = px;
    poing_obj->y = py;
    if (!poing_obj->is_active) {
        add_alwobj(poing_obj);
    }
    poing_obj->is_active = true;
    poing_obj->flags.alive = true;
    g_coop.fist_prop_shown = true;
}

/* Mr Dark's phase 2 taunt ("You're doomed, Rayman"): DO_DARK_PHASE2_COMMAND runs only on the
   Host and shows it while Mr Dark is in 0/33. His state is wire-synced, so replay the same text
   pass on the Guest. */
static void coop_client_dark2_text_tick(void) {
    if (!coop_is_client() || level.objects == NULL) {
        g_coop.dark2_text_on = false;
        return;
    }
    bool taunting = false;
    for (s16 i = 0; i < level.nb_objects; ++i) {
        const obj_t* o = &level.objects[i];
        if (o->type == TYPE_32_DARK_PHASE2 && o->is_active && o->main_etat == 0 && o->sub_etat == 33) {
            taunting = true;
            break;
        }
    }
    if (!taunting) {
        if (g_coop.dark2_text_on) {
            g_coop.dark2_text_on = false;
            TextDark2_Affiche = false;
        }
        return;
    }
    if (!g_coop.dark2_text_on) {
        g_coop.dark2_text_on = true;
        num_dark2_phrase = 0;
        TextDark2_Affiche = true;
    }
    /* Same steps as DO_DARK_PHASE2_COMMAND's sub_etat 33 */
    if (num_dark2_phrase == 0) {
        strcpy(txt_dark2, language_txt[95]);
        XText = SCREEN_WIDTH / 2;
        YText = -10;
        VitesseYText = 40;
        temps_text = 0;
        num_dark2_phrase = 1;
    } else if (num_dark2_phrase == 1) {
        if (YText < -20) {
            TextDark2_Affiche = false;
            temps_text = 0;
            XText = SCREEN_WIDTH / 2;
            YText = -10;
            VitesseYText = 40;
            ++num_dark2_phrase;
        } else {
            YText += ashr16(VitesseYText, 4);
            if ((VitesseYText != 0 && horloge[4] == 0) || (VitesseYText == 0 && horloge[6] == 0)) {
                --VitesseYText;
            }
        }
    }
}

/* Mr Dark's fight phase 3: the Host flags the current hybrid boss type as a boss (boss HP bar)
   while it fights, i.e. while its param is 2 (DARK_phase3). param is wire-synced, so mirror the
   flag on the Guest from it. Spaxkito (third boss) also shrinks every player while it
   fights; the engine's own shrink can hit a pushed teammate instead of the Host. */
static void coop_dark_boss_tick(void) {
    if (level.objects == NULL) return;
    const s16 ids[3] = { stosko_obj_id, moskitomama_droite_obj_id, moskitosaxo_obj_id };
    for (u8 i = 0u; i < 3u; ++i) {
        if (ids[i] < 0 || ids[i] >= level.nb_objects) continue;
        const obj_t* boss = &level.objects[ids[i]];
        s16 fighting = (boss->param == 2 && boss->flags.alive) ? 1 : 0;
        if (fighting == g_coop.dark_boss_param[i]) continue;
        if (coop_is_client()) {
            if (fighting) {
                flags[boss->type] |= flags0_0x80_boss;
                g_coop.dark_boss_flag_types[i] = (int16_t)boss->type;
            } else if (g_coop.dark_boss_param[i] == 1) {
                flags[boss->type] &= ~flags0_0x80_boss;
                g_coop.dark_boss_flag_types[i] = -1;
            }
        }
        if (i == 2u && (fighting || g_coop.dark_boss_param[i] == 1)) {
            /* allocateMOSKITOSAXO / goto_phase5 skip their shrink and grow in co-op */
            g_coop.dark_tiny_pending = fighting ? 1 : -1;
        }
        g_coop.dark_boss_param[i] = fighting;
    }
    if (g_coop.dark_tiny_pending != 0 && g_coop.local_lifecycle == COOP_LIFE_ALIVE &&
        ray.flags.alive && ray_mode != 3) {
        if ((g_coop.dark_tiny_pending > 0) != (RayEvts.tiny != 0)) {
            if (!coop_is_client()) {
                DO_NOVA(&ray);
            }
            RAY_DEMIRAY();
        }
        g_coop.dark_tiny_pending = 0;
    }
}

static void coop_host_broadcast_fee_trigger(void) {
    g_coop.fee_triggered = true;
    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_FEE_TRIGGER;
    ev.epoch = g_coop.world_epoch;
    coop_broadcast_host_event(&ev);
}

static void coop_fee_trigger_tick(void) {
    if (level.objects == NULL || fee_obj_id < 0 || fee_obj_id >= level.nb_objects) return;
    obj_t* fee = &level.objects[fee_obj_id];
    if (!g_coop.fee_triggered && (fee->detect_zone_flag != 0 || fee->sub_etat != 0)) {
        if (coop_is_host()) {
            coop_host_broadcast_fee_trigger();
        } else if (coop_is_client()) {
            g_coop.fee_triggered = true;
            coop_client_event_t ev;
            memset(&ev, 0, sizeof(ev));
            ev.kind = COOP_CEVT_RAY_COLL;
            ev.obj_id = -4;
            ev.arg = TYPE_153_FEE;
            coop_send_client_event(&ev);
        }
    }
    if (g_coop.fee_triggered && fee->sub_etat == 0) {
        if (!fee->is_active) {
            add_alwobj(fee);
        }
        fee->is_active = 1;
        fee->flags.alive = 1;
        fee->detect_zone_flag = 1;
        if (g_coop.local_lifecycle == COOP_LIFE_BUBBLE) {
            remoteRayXToReach = (s16)((fee->x - ray.offset_bx - 2) & ~1);
        } else if (g_coop.local_lifecycle == COOP_LIFE_ALIVE && ray.flags.alive && ray_mode != 3) {
            DoFeeRaymanZDD(fee);
        }
    }
}

static bool coop_ray_in_win_pose(void) {
    return ray.main_etat == 3 && (ray.sub_etat == 23 || ray.sub_etat == 7);
}

static void host_handle_guest_ray_coll(uint8_t slot, const coop_client_event_t* ev) {
    /* Special zone-exit sentinel (obj_id == -2, e.g., W2:L15 Mr. Sax chase exit) */
    if (ev->obj_id == -2) {
        if (num_world == world_2_music && num_level == 15 && !new_level && !new_world) {
            coop_host_sync_sax_saved_hp_before_exit();
            ChangeLevel();
        }
        return;
    }
    /* Special Betilla shared trigger sentinel (obj_id == -4) */
    if (ev->obj_id == -4 && ev->arg == TYPE_153_FEE) {
        if (!g_coop.fee_triggered) {
            coop_host_broadcast_fee_trigger();
        }
        return;
    }
    /* Special Tarayzan magic-seed plant sentinel (obj_id == -3, W1:L10) */
    if (ev->obj_id == -3 && ev->arg == TYPE_38_GRAINE) {
        if (RayEvts.magicseed && ray.animations != NULL && ray.anim_index < ray.anim_count) {
            obj_t saved_ray = ray;
            bool saved_latch = seed_plant_latched;
            ray.x = ev->ray_x;
            ray.y = ev->ray_y;
            ray.anim_frame = (u8)(ray.animations[ray.anim_index].frames_count > 0u
                                      ? ray.animations[ray.anim_index].frames_count - 1u
                                      : 0u);
            seed_plant_latched = false;
            DO_GROWING_PLATFORM();
            if (eau_obj_id != -1) {
                level.objects[eau_obj_id].iframes_timer = 1;
            }
            seed_plant_latched = saved_latch;
            ray = saved_ray;
        }
        return;
    }
    if (level.objects == NULL || ev->obj_id < 0 || ev->obj_id >= level.nb_objects) return;
    obj_t* obj = &level.objects[ev->obj_id];
    if (!obj->flags.alive) return;

    u16 type = obj->type;

    /* Handle shared pickups / triggers with Host authority */
    switch (type) {
        case TYPE_161_WIZ: {
            if (obj->sub_etat != 23) {
                obj->sub_etat = 23;
                obj->is_active = 1;
                if (bonus_map) {
                    if (nb_wiz > 0) --nb_wiz;
                    ++nb_wiz_collected;
                    status_bar.num_wiz = nb_wiz_collected;
                    if (nb_wiz == 0) {
                        loop_time = -32;
                        INIT_FADE_OUT();
                    }
                } else {
                    ++status_bar.num_wiz;
                }
                if (status_bar.num_wiz >= 100) {
                    DO_NOVA(obj);
                    status_bar.num_wiz = 0;
                    if (!bonus_map) {
                        if (id_Cling_1up != -1) {
                            Add_One_RAY_lives();
                            level.objects[id_Cling_1up].flags.alive = 0;
                        }
                        fixontemp = 300;
                        id_Cling_1up = NOVA_STATUS_BAR();
                        if (id_Cling_1up == -1) {
                            Add_One_RAY_lives();
                        }
                        life_becoz_wiz = 1;
                    } else {
                        Add_One_RAY_lives();
                    }
                    coop_host_broadcast_pickup(COOP_PICKUP_ONEUP, slot,
                                               (int16_t)(status_bar.lives + (id_Cling_1up != -1 ? 1 : 0)), -1);
                }
                coop_host_broadcast_pickup(COOP_PICKUP_TING, slot, status_bar.num_wiz, ev->obj_id);
            }
            return;
        }
        case TYPE_142_ONEUP: {
            DO_NOVA(obj);
            PlaySnd(194, obj->id);
            if (id_Cling_1up != -1) {
                Add_One_RAY_lives();
                level.objects[id_Cling_1up].flags.alive = 0;
            }
            fixontemp = 300;
            id_Cling_1up = NOVA_STATUS_BAR();
            if (id_Cling_1up == -1) {
                Add_One_RAY_lives();
            }
            obj->flags.alive = 0;
            obj->is_active = 0;
            take_bonus(obj->id);
            coop_host_broadcast_pickup(COOP_PICKUP_ONEUP, slot,
                                       (int16_t)(status_bar.lives + (id_Cling_1up != -1 ? 1 : 0)), ev->obj_id);
            return;
        }
        case TYPE_95_POING_POWERUP: {
            uint8_t se = obj->sub_etat;
            DO_NOVA(obj);
            PlaySnd(11, obj->id);
            obj->flags.alive = 0;
            obj->is_active = 0;
            coop_apply_fist_upgrade_award(se);
            coop_host_broadcast_pickup(COOP_PICKUP_FIST_UPGRADE, slot, (int16_t)se, ev->obj_id);
            return;
        }
        case TYPE_2_POWERUP: {
            int16_t heal = obj->hit_points > 0 ? (int16_t)obj->hit_points
                                               : ((obj->sub_etat == 1 || obj->sub_etat == 2) ? 2 : 1);
            DO_NOVA(obj);
            PlaySnd(8, obj->id);
            obj->flags.alive = 0;
            obj->is_active = 0;
            coop_host_broadcast_pickup(COOP_PICKUP_POWERUP, slot, heal, ev->obj_id);
            return;
        }
        case TYPE_82_JAUGEUP: {
            DO_NOVA(obj);
            PlaySnd(12, obj->id);
            obj->flags.alive = 0;
            obj->is_active = 0;
            coop_host_broadcast_pickup(COOP_PICKUP_JAUGEUP, slot, 4, ev->obj_id);
            return;
        }
        case TYPE_38_GRAINE: {
            PlaySnd(10, obj->id);
            obj->flags.alive = 0;
            obj->is_active = 0;
            RayEvts.magicseed = 1;
            coop_host_broadcast_pickup(COOP_PICKUP_MAGIC_SEED, slot, 1, ev->obj_id);
            return;
        }
        case TYPE_133_SUPERHELICO: {
            PlaySnd(213, obj->id);
            DO_NOVA(obj);
            obj->flags.alive = 0;
            obj->is_active = 0;
            RayEvts.super_helico = 1;
            coop_host_broadcast_pickup(COOP_PICKUP_SUPER_HELICO, slot, 1, ev->obj_id);
            return;
        }
        case TYPE_42_SIGNPOST: {
            /* Save Mr. Sax HP if guest reached W2:L15 exit before host! */
            coop_host_sync_sax_saved_hp_before_exit();
            if (gele == 0) {
                /* The guest keeps reporting the signpost while it touches it. Once Host is in
                   the win pose (3/23, 3/7) only let it run on, or the reset below restarts the
                   win animation every event and the level never ends. */
                if (coop_ray_in_win_pose()) {
                    g_coop.guest_exit_pending = true;
                    return;
                }
                /* Ensure signpost triggers reliably even if host is mid-air, hurt, or bubbled
                   (preserve main_etat == 6 during Bzzit Flight so Bzzit win animation runs!) */
                if (coop_bubble_is_local_bubbled()) {
                    coop_bubble_self_revive_debug();
                }
                if (ray.main_etat != 6) {
                    ray.main_etat = 0;
                    ray.sub_etat = 0;
                }
                ray.iframes_timer = -1;
                ObjectsFonctions[type].rayman_collision(obj);
                g_coop.guest_exit_pending = coop_ray_in_win_pose();
            }
            return;
        }
        case TYPE_164_GENERATING_DOOR:
        case TYPE_78_PIRATE_BOMB:
        case TYPE_119_TNT_BOMB:
        case TYPE_108_DARK2_PINK_FLY:
        case TYPE_148_GRAP_BONUS: {
            obj_t saved_ray = ray;
            ray.x = ev->ray_x;
            ray.y = ev->ray_y;
            ray.flags.flip_x = (ev->flags & 4u) ? 1 : 0;
            ObjectsFonctions[type].rayman_collision(obj);
            ray = saved_ray;
            return;
        }
        default:
            break;
    }
}

static void host_handle_guest_land_obj(uint8_t slot, const coop_client_event_t* ev) {
    if (level.objects == NULL || ev->obj_id < 0 || ev->obj_id >= level.nb_objects) return;
    obj_t* cur_obj = &level.objects[ev->obj_id];
    if (!cur_obj->flags.alive) return;
    if (coop_client_owns_object_type(cur_obj->type)) return;

    /* First-contact claim for rideable objects (e.g. plum in water) */
    if (slot < COOP_MAX_PLAYERS && (uint16_t)ev->obj_id < COOP_MAX_LEVEL_OBJECTS) {
        g_coop.players[slot].follow_id = ev->obj_id;
        int8_t owner = g_coop.rider_owner[ev->obj_id];
        bool owner_valid = false;
        if (owner == 0) {
            owner_valid = (ray.follow_id == ev->obj_id && g_coop.local_lifecycle == COOP_LIFE_ALIVE);
        } else if (owner > 0 && owner < (int8_t)COOP_MAX_PLAYERS) {
            owner_valid = (g_coop.players[owner].occupied &&
                           g_coop.players[owner].lifecycle == COOP_LIFE_ALIVE &&
                           g_coop.players[owner].follow_id == ev->obj_id);
        }
        if (!owner_valid) {
            g_coop.rider_owner[ev->obj_id] = (int8_t)slot;
        }
    }

    /* Run the EXACT vanilla rayMayLandOnAnObject activation switch on Host! */
    switch (cur_obj->type) {
        case TYPE_CYMBALE:
            cur_obj->link = 0;
            break;
        case TYPE_FALLING_OBJ:
        case TYPE_FALLING_OBJ2:
        case TYPE_FALLING_OBJ3:
            if (cur_obj->main_etat == 0 && cur_obj->sub_etat == 13)
                set_main_and_sub_etat(cur_obj, 0, 15);
            break;
        case TYPE_BAG3:
            if (cur_obj->sub_etat == 3)
                skipToLabel(cur_obj, 0, true);
            break;
        case TYPE_MARACAS:
            if (cur_obj->sub_etat == 4) {
                if (cur_obj->hit_points == 0)
                    set_sub_etat(cur_obj, 5);
                else
                    MARACAS_GO(cur_obj);
            }
            break;
        case TYPE_TAMBOUR1:
            cur_obj->config = 0x10;
            if (cur_obj->main_etat == 0) {
                if (cur_obj->sub_etat == 7) {
                    set_main_and_sub_etat(cur_obj, 2, 0);
                    PlaySnd(110, cur_obj->id);
                } else if (cur_obj->sub_etat == 9) {
                    set_main_and_sub_etat(cur_obj, 2, 2);
                    PlaySnd(112, cur_obj->id);
                }
            }
            break;
        case TYPE_TAMBOUR2:
            cur_obj->config = 0x10;
            set_main_and_sub_etat(cur_obj, 2, 1);
            PlaySnd(111, cur_obj->id);
            break;
        case TYPE_CYMBAL2:
            if (cur_obj->main_etat == 0 && cur_obj->sub_etat == 13)
                START_2_PARTS_CYMBAL_ACTION(cur_obj);
            break;
        case TYPE_ROULETTE:
            if (cur_obj->main_etat == 0 && cur_obj->sub_etat == 10)
                skipToLabel(cur_obj, 1, true);
            break;
        case TYPE_ROULETTE2:
            if (cur_obj->main_etat == 0 && cur_obj->sub_etat == 13)
                skipToLabel(cur_obj, 1, true);
            break;
        case TYPE_ROULETTE3:
            if (cur_obj->main_etat == 0 && cur_obj->sub_etat == 15)
                skipToLabel(cur_obj, 1, true);
            break;
        case TYPE_MOVE_START_PLAT:
            if (cur_obj->main_etat == 0 && cur_obj->sub_etat == 0)
                skipToLabel(cur_obj, 0, true);
            break;
        case TYPE_MOVE_START_NUA:
            if (!(cur_obj->main_etat == 0 && cur_obj->sub_etat == 10))
                skipToLabel(cur_obj, 0, true);
            break;
        case TYPE_FALLPLAT:
        case TYPE_LIFTPLAT:
            skipToLabel(cur_obj, 0, true);
            break;
        case TYPE_UFO_IDC:
            if (finBosslevel.helped_joe_2)
                START_UFO(cur_obj);
            break;
        case TYPE_SWING_PLAT:
            if (cur_obj->main_etat == 0 && cur_obj->sub_etat == 2)
                set_sub_etat(cur_obj, 9);
            break;
        case TYPE_BOING_PLAT:
        case TYPE_BIG_BOING_PLAT:
            cur_obj->follow_id = MAX(ev->speed_y, 2);
            break;
        default:
            break;
    }
}

/* --- Host: Incoming Packet Handler --- */

static coop_peer_conn_t* host_find_peer_by_addr(const coop_addr_t* addr) {
    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        if (g_coop.peers[s].active && coop_addr_equal(&g_coop.peers[s].addr, addr)) {
            return &g_coop.peers[s];
        }
    }
    return NULL;
}

static void host_handle_hello(const coop_addr_t* src, const uint8_t* payload, size_t len, uint64_t now) {
    coop_hello_t hello;
    if (!coop_decode_hello(payload, len, &hello)) return;

    if (s_session_password_hash != 0u && hello.password_hash != s_session_password_hash) {
        coop_welcome_t rej;
        memset(&rej, 0, sizeof(rej));
        rej.accepted = (hello.password_hash == 0u) ? COOP_WELCOME_NEED_PASSWORD
                                                   : COOP_WELCOME_BAD_PASSWORD;
        uint8_t buf[COOP_NET_MAX_PAYLOAD];
        size_t n = coop_encode_welcome(&rej, buf, sizeof(buf));
        if (n > 0u) {
            (void)coop_net_send_unreliable(&g_coop.udp, src, NULL, COOP_MSG_WELCOME, 0u, buf, n);
        }
        return;
    }

    coop_peer_conn_t* peer = host_find_peer_by_addr(src);
    if (peer == NULL) {
        /* Reuse existing slot for same account_id (reconnect) or allocate free slot */
        for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
            if (g_coop.peers[s].active && g_coop.peers[s].account_id == hello.account_id) {
                peer = &g_coop.peers[s];
                peer->addr = *src;
                break;
            }
        }
    }
    if (peer == NULL) {
        for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
            if (!g_coop.peers[s].active) {
                peer = &g_coop.peers[s];
                memset(peer, 0, sizeof(*peer));
                peer->active = true;
                peer->slot = s;
                peer->account_id = hello.account_id;
                peer->addr = *src;
                peer->color_id = coop_alloc_free_color(hello.preferred_color);
                coop_rel_peer_init(&peer->rel);
                g_coop.players[s].slot = s;
                g_coop.players[s].occupied = 1u;
                g_coop.players[s].color_id = peer->color_id;
                coop_recompute_color_mask();
                break;
            }
        }
    }

    coop_welcome_t wel;
    memset(&wel, 0, sizeof(wel));
    if (peer != NULL && hello.protocol_version == COOP_PROTOCOL_VERSION) {
        peer->last_rx_ms = now;
        peer->needs_full_sync = true;
        wel.accepted = 1u;
        wel.assigned_slot = peer->slot;
        wel.assigned_color = peer->color_id;
        wel.occupied_color_mask = g_coop.occupied_color_mask;
        if (g_coop.announced_world > 0 && g_coop.announced_level > 0) {
            wel.world = (uint16_t)g_coop.announced_world;
            wel.level = (uint16_t)g_coop.announced_level;
            wel.in_world_map = 0u;
        } else {
            wel.world = (uint16_t)num_world;
            wel.level = (uint16_t)num_level;
            wel.in_world_map = dans_la_map_monde ? 1u : 0u;
        }
        wel.epoch = g_coop.world_epoch;
        wel.team_lives = status_bar.lives;
        wel.team_tings = status_bar.num_wiz;
        wel.fin_boss_mask = coop_pack_fin_boss_mask();
        wel.ray_evts_mask = coop_pack_ray_evts_mask();

        uint8_t buf[COOP_NET_MAX_PAYLOAD];
        size_t n = coop_encode_welcome(&wel, buf, sizeof(buf));
        if (n > 0u) {
            (void)coop_net_send_reliable(&g_coop.udp, &peer->addr, &peer->rel,
                                         COOP_MSG_WELCOME, 0u, buf, n, now);
        }
        /* Send already-landed Mr. Dark curses to late-joining Guests */
        if (!dans_la_map_monde && g_coop.dark_curse_count > 0u) {
            for (u8 i = 0u; i < g_coop.dark_curse_count; ++i) {
                coop_host_event_t cev;
                memset(&cev, 0, sizeof(cev));
                cev.kind = COOP_HEVT_DARK_CURSE;
                cev.arg_u8 = (uint8_t)g_coop.dark_curses[i].type;
                cev.epoch = g_coop.world_epoch;
                cev.a = g_coop.dark_curses[i].x;
                cev.b = g_coop.dark_curses[i].y;
                size_t cn = coop_encode_host_event(&cev, buf, sizeof(buf));
                if (cn > 0u) {
                    (void)coop_net_send_reliable(&g_coop.udp, &peer->addr, &peer->rel,
                                                 COOP_MSG_HOST_EVENT, 0u, buf, cn, now);
                }
            }
        }
        if (!dans_la_map_monde && g_coop.fee_triggered) {
            coop_host_event_t fev;
            memset(&fev, 0, sizeof(fev));
            fev.kind = COOP_HEVT_FEE_TRIGGER;
            fev.epoch = g_coop.world_epoch;
            size_t fn = coop_encode_host_event(&fev, buf, sizeof(buf));
            if (fn > 0u) {
                (void)coop_net_send_reliable(&g_coop.udp, &peer->addr, &peer->rel,
                                             COOP_MSG_HOST_EVENT, 0u, buf, fn, now);
            }
        }
    } else {
        wel.accepted = 0u;
        uint8_t buf[COOP_NET_MAX_PAYLOAD];
        size_t n = coop_encode_welcome(&wel, buf, sizeof(buf));
        if (n > 0u) {
            (void)coop_net_send_unreliable(&g_coop.udp, src, NULL, COOP_MSG_WELCOME, 0u, buf, n);
        }
    }
}

static void host_poll_network(uint64_t now) {
    uint8_t dgram[COOP_NET_MAX_DGRAM];
    coop_addr_t src;

    coop_lan_update(&g_coop.lan, true, g_coop.bind_port, now);

    for (int iter = 0; iter < 128; ++iter) {
        int n = coop_udp_recv_raw(&g_coop.udp, dgram, sizeof(dgram), &src);
        if (n <= 0) break;

        uint8_t msg_type = 0u, sender_slot = 0u;
        bool is_rel = false;
        if (!coop_net_peek_header(dgram, (size_t)n, &msg_type, &sender_slot, &is_rel)) {
            continue;
        }
        if (msg_type == COOP_MSG_HELLO) {
            host_handle_hello(&src, dgram + COOP_NET_HDR_SIZE, (size_t)n - COOP_NET_HDR_SIZE, now);
            continue;
        }

        coop_peer_conn_t* peer = host_find_peer_by_addr(&src);
        if (peer == NULL && sender_slot >= 1u && sender_slot < COOP_MAX_PLAYERS &&
            g_coop.peers[sender_slot].active) {
            peer = &g_coop.peers[sender_slot];
            peer->addr = src;
        }
        if (peer == NULL) continue;
        peer->last_rx_ms = now;

        const uint8_t* payload = NULL;
        size_t payload_len = 0u;
        if (!coop_net_process_incoming(&peer->rel, dgram, (size_t)n,
                                       &msg_type, &sender_slot, &is_rel,
                                       &payload, &payload_len)) {
            continue;
        }

        if (msg_type == COOP_MSG_PLAYER_POSE) {
            coop_player_pose_t pose;
            if (coop_decode_player_pose(payload, payload_len, &pose)) {
                pose.slot = peer->slot;
                pose.occupied = 1u;
                pose.color_id = peer->color_id;
                g_coop.players[peer->slot] = pose;
                g_coop.player_last_rx_ms[peer->slot] = now;
                /* Once peer is actually in the level sending poses, guarantee a fresh full object sync */
                if (!dans_la_map_monde && RaymanDansUneMapDuJeu &&
                    (pose.flags & COOP_POSE_FLAG_ACTIVE) != 0u &&
                    peer->synced_epoch != g_coop.world_epoch) {
                    peer->synced_epoch = g_coop.world_epoch;
                    peer->needs_full_sync = true;
                }
            }
        } else if (msg_type == COOP_MSG_CLIENT_EVENT) {
            coop_client_event_t ev;
            if (coop_decode_client_event(payload, payload_len, &ev)) {
                switch (ev.kind) {
                    case COOP_CEVT_FIST_HIT:
                        host_handle_guest_fist_hit(peer->slot, &ev);
                        break;
                    case COOP_CEVT_RAY_COLL:
                        host_handle_guest_ray_coll(peer->slot, &ev);
                        break;
                    case COOP_CEVT_LAND_OBJ:
                        host_handle_guest_land_obj(peer->slot, &ev);
                        break;
                    case COOP_CEVT_BUBBLE_STATE:
                        g_coop.players[peer->slot].lifecycle = ev.arg;
                        g_coop.players[peer->slot].x = ev.x;
                        g_coop.players[peer->slot].y = ev.y;
                        break;
                    case COOP_CEVT_COLOR_CHOICE: {
                        uint8_t c = ev.arg % COOP_MAX_PLAYERS;
                        peer->color_id = c;
                        g_coop.players[peer->slot].color_id = c;
                        coop_recompute_color_mask();
                        coop_host_event_t hev;
                        memset(&hev, 0, sizeof(hev));
                        hev.kind = COOP_HEVT_COLOR_ASSIGN;
                        hev.slot = peer->slot;
                        hev.arg_u8 = c;
                        hev.arg2_u8 = g_coop.occupied_color_mask;
                        coop_broadcast_host_event(&hev);
                        break;
                    }
                    case COOP_CEVT_DISCONNECT:
                        peer->active = false;
                        memset(&g_coop.players[peer->slot], 0, sizeof(g_coop.players[peer->slot]));
                        coop_recompute_color_mask();
                        break;
                    default:
                        break;
                }
            }
        }
    }

    /* Flush reliable packets and time out dead peers (15s) */
    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        coop_peer_conn_t* peer = &g_coop.peers[s];
        if (!peer->active) continue;
        if (now > peer->last_rx_ms + 15000u) {
            peer->active = false;
            memset(&g_coop.players[s], 0, sizeof(g_coop.players[s]));
            coop_recompute_color_mask();
            continue;
        }
        coop_net_flush_reliable(&g_coop.udp, &peer->addr, &peer->rel, now);
    }

    /* Heartbeat every 200ms so ACKs flow even during pause/menus */
    if (now >= g_coop.last_heartbeat_ms + 200u) {
        g_coop.last_heartbeat_ms = now;
        for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
            if (!g_coop.peers[s].active) continue;
            (void)coop_net_send_unreliable(&g_coop.udp, &g_coop.peers[s].addr,
                                           &g_coop.peers[s].rel, COOP_MSG_HEARTBEAT, 0u, NULL, 0u);
        }
    }
}

/* --- Client: Incoming Packet Handler --- */

static void coop_warp_into_locked_arena_if_outside(void);
static void coop_snap_save1_to_checkpoint(const obj_t* cp_obj);

static void client_apply_world_header(const coop_world_header_t* h) {
    g_coop.latest_header = *h;
    g_coop.has_latest_header = true;

    status_bar.lives = h->team_lives;
    status_bar.num_wiz = h->team_tings;
    g_coop.occupied_color_mask = h->occupied_color_mask;
    coop_unpack_fin_boss_mask(h->fin_boss_mask);
    coop_unpack_ray_evts_mask(h->ray_evts_mask);

    g_coop.host_paused = (h->flags & COOP_WHDR_HOST_PAUSED) != 0u;
    g_coop.game_over_waiting = (h->flags & COOP_WHDR_GAME_OVER_WAIT) != 0u;

    /* Sync world map unlocks & cages */
    s32 total_cages = 0;
    for (size_t i = 0u; i < COOP_MAX_WORLD_NODES; ++i) {
        t_world_info[i].state = h->world_map_state[i];
        t_world_info[i].nb_cages = h->world_map_cages[i];
        total_cages += h->world_map_cages[i];
        if (dans_la_map_monde && i < 17u &&
            (t_world_info[i].state & 4) == 0 && mapobj[i].sub_etat != 46) {
            u8 cages = t_world_info[i].nb_cages;
            if (cages > 0u && mapobj[i].sub_etat == 39) {
                set_sub_etat(&mapobj[i], (u8)(cages >= 6u ? 52u : (46u + cages)));
            } else if (cages == 0u && mapobj[i].sub_etat >= 47 && mapobj[i].sub_etat <= 52) {
                set_sub_etat(&mapobj[i], 39);
            }
        }
    }
    if (dans_la_map_monde) {
        Nb_total_cages = (s16)total_cages;
    }

    /* Sync level-wide state only when on the matching level & epoch */
    if (!dans_la_map_monde && h->world == (uint16_t)num_world && h->level == (uint16_t)num_level) {
        /* Sync horloge / map_time parity only AFTER frame-0 fades() has triggered INIT_FADE_IN(),
           and never overwrite map_time during gele == 2 (Signpost dance) so local pile_snd
           follow-up sounds (e.g. snd 239 "Yeah!" -> snd_bis 23 laugh) play seamlessly! */
        if (RaymanDansUneMapDuJeu && map_time > 0 && gele != 2) {
            map_time = (s32)h->map_time;
        }
        Phase = h->boss_phase;
        Sax.saved_hp = h->sax_saved_hp;
        IsBossThere = (h->flags & COOP_WHDR_IS_BOSS_THERE) != 0u ? 1 : 0;
        fin_boss = (h->flags & COOP_WHDR_FIN_BOSS) != 0u ? 1 : 0;
        boss_mort = (h->flags & COOP_WHDR_BOSS_MORT) != 0u ? 1 : 0;
        pixels_enfonce = h->pixels_enfonce;

        bool want_lock = (h->flags & COOP_WHDR_SCROLL_LOCKED) != 0u;
        scrollLocked = want_lock ? 1 : 0;
        if (want_lock) {
            scroll_start_x = h->boss_scroll_start_x;
            scroll_end_x = h->boss_scroll_end_x;
            scroll_start_y = h->boss_scroll_start_y;
            scroll_end_y = h->boss_scroll_end_y;
            bossScrollStartX = h->boss_scroll_start_x;
            bossScrollEndX = h->boss_scroll_end_x;
            bossScrollStartY = h->boss_scroll_start_y;
            bossScrollEndY = h->boss_scroll_end_y;
            /* Gently clamp guest camera into locked boss arena */
            if (xmap < scroll_start_x) xmap = scroll_start_x;
            if (xmap > scroll_end_x) xmap = scroll_end_x;
            if (ymap < scroll_start_y) ymap = scroll_start_y;
            if (ymap > scroll_end_y) ymap = scroll_end_y;
            coop_warp_into_locked_arena_if_outside();
        } else if ((h->flags & (COOP_WHDR_WATER_CLAMP | COOP_WHDR_LAVA_CLAMP)) != 0u) {
            scroll_end_y = h->env_scroll_end_y;
        }
        /* Keep PC lava heat-haze height in sync on Guest in W5:L10 */
        if (num_world == world_5_cave && num_level == 10 && level.objects != NULL) {
            for (s16 li = 0; li < level.nb_objects; ++li) {
                if (level.objects[li].type == TYPE_234_LAVE) {
                    PosLave_Y = level.objects[li].y;
                    break;
                }
            }
        }
        /* Sync vanilla Electoon cage medallion freeze (gele == 1) from Host to Client */
        if (RaymanDansUneMapDuJeu) {
            if ((h->flags & COOP_WHDR_MEDAILLON_GELE) != 0u) {
                if (gele == 0) {
                    gele = 1;
                    h_scroll_speed = 0;
                    v_scroll_speed = 0;
                    xmap_old = xmap;
                    ymap_old = ymap;
                }
            } else if (gele == 1) {
                gele = 0;
                if (snd_flag_medaillon) {
                    snd_flag_medaillon = false;
                    PlaySnd(61, -1);
                }
            }
        }
        /* Play vanilla Rayman victory dance on Client when Host triggers the exit signpost! */
        if (RaymanDansUneMapDuJeu && (h->flags & COOP_WHDR_SIGNPOST_WIN) != 0u) {
            bool already_winning = (gele == 2) ||
                                   (ray.main_etat == 3 && (ray.sub_etat == 23 || ray.sub_etat == 7)) ||
                                   (ray.main_etat == 6 && ray.sub_etat == 14);
            if (!already_winning) {
                if (coop_bubble_is_local_bubbled()) {
                    coop_bubble_self_revive_debug();
                }
                if (poing.is_active) {
                    poing.is_active = false;
                    if (poing_obj != NULL) {
                        poing_obj->flags.alive = 0;
                        DO_NOVA(poing_obj);
                    }
                    fin_poing_follow(0);
                }
                if (ray_on_poelle) {
                    RayEvts = SauveRayEvts;
                    ray_on_poelle = false;
                }
                ray.speed_x = 0;
                ray.speed_y = 0;
                decalage_en_cours = 0;
                ray.iframes_timer = -1;
                stop_all_snd();
                if (ray.main_etat == 6) {
                    set_sub_etat(&ray, 14);
                    ray.anim_frame = 0;
                    gele = 2;
                } else if (fin_boss) {
                    set_main_and_sub_etat(&ray, 3, 7);
                    ray.anim_frame = 0;
                } else {
                    set_main_and_sub_etat(&ray, 3, 23);
                    ray.anim_frame = 0;
                    if (num_world != world_6_cake) {
                        gele = 2;
                    }
                }
                start_cd_gagne();
            }
        }
    }

    /* If host is on a different level than client (late join or missed transition), follow host!
       Ignore stale WORLD_HEADER packets from older epochs (e.g. in-flight World Map header right
       after host already announced a new level with a newer epoch). */
    if (h->epoch >= g_coop.world_epoch) {
        if (RaymanDansUneMapDuJeu && !dans_la_map_monde && (h->flags & COOP_WHDR_IN_WORLD_MAP) != 0u) {
            new_world = 1;
            new_level = 1;
        } else if (RaymanDansUneMapDuJeu && !dans_la_map_monde &&
                   (h->world != (uint16_t)num_world || h->level != (uint16_t)num_level ||
                    h->epoch > g_coop.world_epoch)) {
            bool entering_bonus = (!bonus_map && (h->flags & COOP_WHDR_BONUS_MAP) != 0u);
            bool leaving_bonus = (bonus_map && (h->flags & COOP_WHDR_BONUS_MAP) == 0u);
            if (entering_bonus) {
                ray_X_main_pos_init = ray.x;
                ray_Y_main_pos_init = ray.y;
                xmapsave = xmap;
                ymapsave = ymap;
                pal_id_at_wizard = current_pal_id;
                save_save = save1.is_just_saved;
            }
            g_coop.pending_world = (int16_t)h->world;
            g_coop.pending_level = (int16_t)h->level;
            g_coop.pending_epoch = h->epoch;
            g_coop.pending_departlevel = leaving_bonus ? 0u : 1u;
            g_coop.pending_bonus_map = (h->flags & COOP_WHDR_BONUS_MAP) ? 1u : 0u;
            g_coop.level_change_pending = true;
            if (leaving_bonus) {
                g_coop.late_join_warp_pending = true;
            }
        } else if (dans_la_map_monde && (h->flags & COOP_WHDR_IN_WORLD_MAP) == 0u && h->world > 0u) {
            g_coop.pending_world = (int16_t)h->world;
            g_coop.pending_level = (int16_t)h->level;
            g_coop.pending_epoch = h->epoch;
            g_coop.world_map_enter_requested = true;
            if (h->map_time > 90u) {
                g_coop.late_join_warp_pending = true;
            }
        }
    }
}

static s16 coop_client_alloc_status_nova(void) {
    if (level.objects == NULL) return -1;
    /* Allocate from the back of level_alw so Client HUD clings never collide with
       Host's forward-allocated world DO_NOVA() objects! */
    for (s32 i = level_alw.nb_objects - 1; i >= 0; --i) {
        s16 id = level_alw.obj_ids[i];
        if (id == id_Cling_1up || id == id_Cling_Pow) continue;
        obj_t* obj = level.objects + id;
        if (obj->type == TYPE_143_NOVA2 && !obj->is_active) {
            set_main_and_sub_etat(obj, 5, 20);
            obj->flags.alive = 1;
            add_alwobj(obj);
            obj->anim_index = get_eta(obj)->anim_index;
            obj->anim_frame = 0;
            obj->display_prio = 0;
            obj->timer = 10;
            obj->param = 255;
            obj->is_active = 1;
            obj->x = xmap + obj->offset_bx;
            obj->y = ymap + obj->offset_by;
            return obj->id;
        }
    }
    return -1;
}

static void client_handle_host_event(const coop_host_event_t* ev) {
    switch (ev->kind) {
        case COOP_HEVT_LEVEL_CHANGE: {
            bool entering_bonus = (ev->arg2_u8 != 0u && !bonus_map);
            bool leaving_bonus = (ev->arg_u8 == 0u && ev->arg2_u8 == 0u);
            if (entering_bonus && RaymanDansUneMapDuJeu && !dans_la_map_monde) {
                ray_X_main_pos_init = ray.x;
                ray_Y_main_pos_init = ray.y;
                xmapsave = xmap;
                ymapsave = ymap;
                pal_id_at_wizard = current_pal_id;
                save_save = save1.is_just_saved;
            }
            g_coop.pending_world = ev->a;
            g_coop.pending_level = ev->b;
            g_coop.pending_epoch = ev->epoch;
            g_coop.pending_departlevel = ev->arg_u8;
            g_coop.pending_bonus_map = ev->arg2_u8;
            g_coop.level_change_pending = true;
            g_coop.late_join_warp_pending = leaving_bonus;
            if (dans_la_map_monde) {
                g_coop.world_map_enter_requested = true;
            }
            break;
        }
        case COOP_HEVT_RETURN_TO_MAP:
            g_coop.world_epoch = ev->epoch;
            g_coop.host_paused = false;
            g_coop.late_join_warp_pending = false;
            g_coop.pending_return_to_map = true;
            new_world = 1;
            new_level = 1;
            break;
        case COOP_HEVT_PICKUP_AWARD:
            switch ((coop_pickup_kind_t)ev->arg_u8) {
                case COOP_PICKUP_TING:
                    status_bar.num_wiz = (u8)ev->a;
                    if (ev->slot == g_coop.local_slot) {
                        PlaySnd(14, -1);
                        if (level.objects != NULL && ev->b >= 0 && ev->b < level.nb_objects) {
                            obj_t* wobj = &level.objects[ev->b];
                            start_pix_gerbe((s16)(wobj->screen_x + 10), (s16)(wobj->screen_y + 10));
                        }
                    }
                    break;
                case COOP_PICKUP_ONEUP:
                    status_bar.lives = ev->a;
                    if (!bonus_map && RaymanDansUneMapDuJeu) {
                        if (id_Cling_1up != -1 && level.objects != NULL) {
                            level.objects[id_Cling_1up].flags.alive = 0;
                            level.objects[id_Cling_1up].is_active = 0;
                        }
                        fixontemp = 300;
                        id_Cling_1up = coop_client_alloc_status_nova();
                    }
                    PlaySnd(ev->b >= 0 ? 194 : 192, -1);
                    break;
                case COOP_PICKUP_FIST_UPGRADE:
                    coop_apply_fist_upgrade_award((uint8_t)ev->a);
                    PlaySnd(11, -1);
                    break;
                case COOP_PICKUP_POWERUP:
                    if (ev->slot == g_coop.local_slot) {
                        ray.hit_points = (u8)MIN((int)status_bar.max_hitp, (int)ray.hit_points + ev->a);
                        PlaySnd(8, -1);
                    }
                    break;
                case COOP_PICKUP_JAUGEUP:
                    if (ev->slot == g_coop.local_slot) {
                        if (id_Cling_Pow != -1 && level.objects != NULL) {
                            level.objects[id_Cling_Pow].flags.alive = 0;
                            level.objects[id_Cling_Pow].is_active = 0;
                        }
                        fixontemp = 300;
                        id_Cling_Pow = coop_client_alloc_status_nova();
                        status_bar.max_hitp = 4;
                        ray.hit_points = 4;
                        PlaySnd(12, -1);
                    }
                    break;
                case COOP_PICKUP_CAGE:
                    if (ev->a >= 0 && ev->a < (int16_t)COOP_MAX_WORLD_NODES) {
                        t_world_info[ev->a].nb_cages = (u8)ev->b;
                    }
                    PlaySnd(17, -1);
                    break;
                case COOP_PICKUP_MAGIC_SEED:
                    RayEvts.magicseed = 1;
                    PlaySnd(10, -1);
                    break;
                case COOP_PICKUP_SUPER_HELICO:
                    RayEvts.super_helico = 1;
                    PlaySnd(213, -1);
                    break;
                default:
                    break;
            }
            break;
        case COOP_HEVT_CHECKPOINT:
            g_coop.active_checkpoint_id = ev->a;
            if (level.objects != NULL && ev->a >= 0 && ev->a < level.nb_objects) {
                saveGameState(&level.objects[ev->a], &save1);
                coop_snap_save1_to_checkpoint(&level.objects[ev->a]);
            }
            ProchainEclair = 1;
            numero_palette_special = 0;
            PlaySnd(181, -1);
            break;
        case COOP_HEVT_TEAM_WIPE:
            g_coop.late_join_warp_pending = false;
            coop_bubble_on_team_wipe_received(ev->a, ev->b, ev->arg_u8 != 0u);
            break;
        case COOP_HEVT_CONTINUE_CHOICE:
            g_coop.continue_decision = (ev->arg_u8 != 0u) ? 1 : -1;
            if (g_coop.game_over_waiting) {
                g_coop.game_over_waiting = false;
                g_coop.team_wipe_in_progress = false;
                g_coop.team_wipe_anim_started = false;
                g_coop.team_wipe_need_continue = false;
                if (ev->arg_u8 != 0u) {
                    status_bar.lives = 3;
                    status_bar.max_hitp = 2;
                    ray.hit_points = 2;
                    fin_continue = 1;
                    dead_time = 0;
                    ray.flags.alive = 0;
                    g_coop.team_wipe_restart_pending = true;
                } else {
                    status_bar.lives = 3;
                    new_world = 1;
                    new_level = 1;
                }
            }
            break;
        case COOP_HEVT_PAUSE_STATE:
            g_coop.host_paused = ev->arg_u8 != 0u;
            break;
        case COOP_HEVT_BOSS_VICTORY:
            coop_unpack_fin_boss_mask(ev->mask);
            fin_boss = 1;
            break;
        case COOP_HEVT_DARK_CURSE:
            if (ev->epoch == 0u || ev->epoch == g_coop.world_epoch) {
                coop_record_landed_curse((int16_t)ev->arg_u8, ev->a, ev->b);
            }
            break;
        case COOP_HEVT_FEE_TRIGGER:
            if (ev->epoch == 0u || ev->epoch == g_coop.world_epoch) {
                g_coop.fee_triggered = true;
            }
            break;
        case COOP_HEVT_SFX:
            PlaySnd(ev->a, ev->b);
            break;
        case COOP_HEVT_GAME_WON:
            /* From the final level, or from the World Map when the Host picks Candy Chateau
               after Mr Dark is beaten (vanilla replays the ending there) */
            if (!You_Win) {
                g_coop.level_change_pending = false;
                new_world = 1;
                You_Win = 1;
                fin_du_jeu = 1;
                fin_dark = 1;
                finBosslevel.mr_dark = 1;
            }
            break;
        case COOP_HEVT_VIGNETTE:
            if (ev->arg_u8 == 1u) {
                g_coop.vignette_active = true;
                g_coop.vignette_target_page = 0u;
                Vignet_To_Display = 1;
            } else if (ev->arg_u8 == 2u) {
                g_coop.vignette_target_page = ev->arg2_u8;
                if (ev->arg2_u8 >= 10u) {
                    g_coop.vignette_active = false;
                }
            } else {
                g_coop.vignette_active = false;
                g_coop.vignette_target_page = 10u;
            }
            break;
        case COOP_HEVT_BONUS_PERFECT:
            if (ev->arg_u8 == 2u) {
                g_coop.bonus_perfect_done = true;
            } else {
                left_time = ev->a;
                map_time = ev->b;
                if (ev->arg_u8 == 1u) {
                    set_bonus_map_complete(num_world, num_level);
                }
                g_coop.bonus_perfect_done = false;
                loop_time = -2;
            }
            break;
        case COOP_HEVT_COLOR_ASSIGN:
            g_coop.occupied_color_mask = ev->arg2_u8;
            if (ev->slot == g_coop.local_slot) {
                g_coop.local_color = ev->arg_u8;
                g_coop.color_request_pending = false;
            }
            if (ev->slot < COOP_MAX_PLAYERS) {
                g_coop.players[ev->slot].color_id = ev->arg_u8;
            }
            break;
        default:
            break;
    }
}

static void client_poll_network(uint64_t now) {
    uint8_t dgram[COOP_NET_MAX_DGRAM];
    coop_addr_t src;

    if (!g_coop.connected && s_client_reject_reason == 0u &&
        coop_online_is_room_ready() && now >= g_coop.last_hello_ms + 250u) {
        g_coop.last_hello_ms = now;
        coop_hello_t hello;
        hello.protocol_version = COOP_PROTOCOL_VERSION;
        hello.account_id = g_coop.local_account_id;
        hello.build_hash = coop_build_hash();
        hello.preferred_color = g_coop.local_color;
        hello.password_hash = s_session_password_hash;
        uint8_t buf[COOP_NET_MAX_PAYLOAD];
        size_t n = coop_encode_hello(&hello, buf, sizeof(buf));
        if (n > 0u) {
            (void)coop_net_send_unreliable(&g_coop.udp, &g_coop.host_addr, &g_coop.host_rel,
                                           COOP_MSG_HELLO, 0xFFu, buf, n);
        }
    }

    for (int iter = 0; iter < 128; ++iter) {
        int n = coop_udp_recv_raw(&g_coop.udp, dgram, sizeof(dgram), &src);
        if (n <= 0) break;

        uint8_t msg_type = 0u, sender_slot = 0u;
        bool is_rel = false;
        const uint8_t* payload = NULL;
        size_t payload_len = 0u;
        if (!coop_net_process_incoming(&g_coop.host_rel, dgram, (size_t)n,
                                       &msg_type, &sender_slot, &is_rel,
                                       &payload, &payload_len)) {
            continue;
        }
        g_coop.last_host_rx_ms = now;

        switch (msg_type) {
            case COOP_MSG_WELCOME: {
                coop_welcome_t wel;
                if (coop_decode_welcome(payload, payload_len, &wel)) {
                    if (wel.accepted == COOP_WELCOME_ACCEPTED) {
                        g_coop.connected = true;
                        s_client_reject_reason = 0u;
                        g_coop.local_slot = wel.assigned_slot;
                        g_coop.local_color = wel.assigned_color;
                        g_coop.occupied_color_mask = wel.occupied_color_mask;
                        g_coop.world_epoch = wel.epoch;
                        if (getenv("RAYMAN_COOP_CHARACTER_PICKER") != NULL) {
                            g_coop.character_picker_auto_pending = true;
                        }
                        status_bar.lives = wel.team_lives;
                        status_bar.num_wiz = wel.team_tings;
                        coop_unpack_fin_boss_mask(wel.fin_boss_mask);
                        coop_unpack_ray_evts_mask(wel.ray_evts_mask);
                        if (!wel.in_world_map && wel.world > 0u) {
                            g_coop.pending_world = (int16_t)wel.world;
                            g_coop.pending_level = (int16_t)wel.level;
                            g_coop.pending_epoch = wel.epoch;
                            g_coop.world_map_enter_requested = true;
                            g_coop.level_change_pending = true;
                            g_coop.late_join_warp_pending = true;
                        }
                        fprintf(stderr, "[coop] joined as slot %u (color %u)\n",
                                (unsigned)g_coop.local_slot, (unsigned)g_coop.local_color);
                    } else if (wel.accepted == COOP_WELCOME_BAD_PASSWORD ||
                               wel.accepted == COOP_WELCOME_NEED_PASSWORD) {
                        s_client_reject_reason = wel.accepted;
                    }
                }
                break;
            }
            case COOP_MSG_PLAYER_POSE: {
                coop_player_pose_t pose;
                if (coop_decode_player_pose(payload, payload_len, &pose) &&
                    pose.slot < COOP_MAX_PLAYERS && pose.slot != g_coop.local_slot) {
                    g_coop.players[pose.slot] = pose;
                    g_coop.player_last_rx_ms[pose.slot] = now;
                }
                break;
            }
            case COOP_MSG_WORLD_HEADER: {
                coop_world_header_t hdr;
                if (coop_decode_world_header(payload, payload_len, &hdr)) {
                    client_apply_world_header(&hdr);
                }
                break;
            }
            case COOP_MSG_WORLD_OBJS: {
                uint32_t tick = 0u, epoch = 0u;
                uint8_t full_sync = 0u, count = 0u;
                coop_obj_wire_t objs[COOP_OBJS_MAX_PER_PACKET];
                if (coop_decode_world_objs(payload, payload_len, &tick, &epoch, &full_sync,
                                           objs, COOP_OBJS_MAX_PER_PACKET, &count)) {
                    if (!dans_la_map_monde && epoch >= g_coop.world_epoch) {
                        for (uint8_t i = 0u; i < count; ++i) {
                            apply_wire_to_obj(&objs[i]);
                        }
                    }
                }
                break;
            }
            case COOP_MSG_HOST_EVENT: {
                coop_host_event_t ev;
                if (coop_decode_host_event(payload, payload_len, &ev)) {
                    client_handle_host_event(&ev);
                }
                break;
            }
            default:
                break;
        }
    }

    if (g_coop.connected) {
        coop_net_flush_reliable(&g_coop.udp, &g_coop.host_addr, &g_coop.host_rel, now);
        if (now >= g_coop.last_heartbeat_ms + 200u) {
            g_coop.last_heartbeat_ms = now;
            (void)coop_net_send_unreliable(&g_coop.udp, &g_coop.host_addr, &g_coop.host_rel,
                                           COOP_MSG_HEARTBEAT, g_coop.local_slot, NULL, 0u);
        }
    }
}

/* --- Public Engine Tick & Level Lifecycle Hooks --- */

void coop_pump_idle(void) {
    if (!coop_is_active()) return;
    coop_online_session_tick();
    uint64_t now = coop_now_ms();
    if (coop_is_host()) {
        host_poll_network(now);
    } else if (coop_is_client()) {
        client_poll_network(now);
    }
}

static void coop_play_remote_ray_snd(s16 snd, s16 rx, s16 ry) {
    if (!CarteSonAutorisee || dans_la_map_monde || snd <= 0 || snd >= 256) return;
    /* Skip continuous looping sounds (flag 0x10), idle yawn (15), and signpost duplicate (239) */
    if ((sound_table[snd] & 0x10) != 0 || snd == 15 || snd == 239) return;
    u8 prog = hard_sound_table[snd].prog;
    if (prog == 255u) return;

    s32 cam_cx = (s32)xmap + 160;
    s32 cam_cy = (s32)ymap + 100;
    s32 dist = Abs((s32)rx - cam_cx) + Abs((s32)ry - cam_cy);
    if (dist > 480) return;

    s32 atten = (dist <= 200) ? 96 : (96 * (480 - dist)) / 280;
    s32 vol = ((s32)Volume_Snd * atten * (s32)hard_sound_table[snd].volume) >> 14;
    if (vol <= 0) return;
    if (vol > 127) vol = 127;

    s32 pan = (((s32)rx - (s32)xmap) * 127) / 320;
    if (pan < 0) pan = 0;
    if (pan > 127) pan = 127;

    (void)KeyOn(bank_to_use[snd], prog,
                hard_sound_table[snd].tone,
                hard_sound_table[snd].note,
                (u8)vol, (u8)pan);
}

static void coop_update_remote_player_sfx(void) {
    if (!RaymanDansUneMapDuJeu || dans_la_map_monde || !CarteSonAutorisee) return;
    const obj_t* base_ray = (RayEvts.tiny && rms.eta != NULL) ? &rms : &ray;

    for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
        if (s == g_coop.local_slot) continue;
        const coop_player_pose_t* p = &g_coop.players[s];
        coop_remote_sfx_state_t* st = &g_coop.remote_sfx[s];
        if (!p->occupied) {
            st->initialized = false;
            continue;
        }
        uint8_t tiny = (p->flags & COOP_POSE_FLAG_TINY) ? 1u : 0u;
        if (!st->initialized) {
            st->initialized = true;
            st->main_etat = p->main_etat;
            st->sub_etat = p->sub_etat;
            st->lifecycle = p->lifecycle;
            st->fist_active = p->fist_active;
            st->tiny = tiny;
            continue;
        }

        /* State transition -> play exact vanilla Rayman eta->sound_index */
        if (p->lifecycle == COOP_LIFE_ALIVE &&
            (p->main_etat != st->main_etat || p->sub_etat != st->sub_etat)) {
            if (base_ray->eta != NULL && p->main_etat < 8u && base_ray->eta[p->main_etat] != NULL) {
                s16 snd = base_ray->eta[p->main_etat][p->sub_etat].sound_index;
                if (snd > 0) {
                    coop_play_remote_ray_snd(snd, p->x, p->y);
                }
            }
        }
        /* Fist throw transition -> play vanilla poing eta->sound_index */
        if (p->fist_active && !st->fist_active) {
            s16 fsnd = 0;
            if (poing_obj != NULL && poing_obj->eta != NULL && poing_obj->eta[0] != NULL) {
                fsnd = poing_obj->eta[0][p->fist_sub_etat].sound_index;
            }
            if (fsnd <= 0) fsnd = 2;
            coop_play_remote_ray_snd(fsnd, p->fist_x, p->fist_y);
        }
        /* Bubble enter / revive pop */
        if (p->lifecycle != st->lifecycle) {
            if (p->lifecycle == COOP_LIFE_BUBBLE && st->lifecycle == COOP_LIFE_ALIVE) {
                coop_play_remote_ray_snd(18, p->x, p->y);
            } else if (p->lifecycle == COOP_LIFE_ALIVE && st->lifecycle == COOP_LIFE_BUBBLE) {
                coop_play_remote_ray_snd(68, p->x, p->y);
            }
        }
        /* Mini Rayman shrink / grow */
        if (tiny != st->tiny) {
            coop_play_remote_ray_snd(tiny ? 206 : 207, p->x, p->y);
        }

        st->main_etat = p->main_etat;
        st->sub_etat = p->sub_etat;
        st->lifecycle = p->lifecycle;
        st->fist_active = p->fist_active;
        st->tiny = tiny;
    }
}

/* Host-authoritative water splash for remote players: TYPE_19_SPLASH is Host-synced, so a
   Client's local allocate_splash() never survives. The Host spawns it when a teammate's pose
   enters the drowning state (3/22); the snapshot then shows it to everyone. */
static void coop_host_spawn_remote_drown_splashes(void) {
    static bool s_drowning[COOP_MAX_PLAYERS];
    if (!coop_is_host() || !RaymanDansUneMapDuJeu || dans_la_map_monde || level.objects == NULL) {
        memset(s_drowning, 0, sizeof(s_drowning));
        return;
    }
    for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
        if (s == g_coop.local_slot) continue;
        const coop_player_pose_t* p = &g_coop.players[s];
        bool drowning = p->occupied && p->main_etat == 3u && p->sub_etat == 22u;
        if (drowning && !s_drowning[s]) {
            obj_t src = ray;
            src.x = p->x;
            src.y = p->y;
            src.btypes[0] = BTYP_WATER;
            allocate_splash(&src);
        }
        s_drowning[s] = drowning;
    }
}

static void coop_client_warp_to_host_pose(void) {
    const coop_player_pose_t* hp = &g_coop.players[0];
    if (!hp->occupied) return;

    bool want_tiny = (hp->flags & COOP_POSE_FLAG_TINY) != 0u;
    if (want_tiny != (RayEvts.tiny != 0)) {
        if (!want_tiny || (reduced_rayman_id >= 0 && reduced_rayman_id < level.nb_objects)) {
            RAY_DEMIRAY();
        }
    }

    int32_t min_rx = -ray.offset_bx;
    int32_t max_rx = MAX(min_rx, (int32_t)xmapmax + SCREEN_WIDTH - 1 - ray.offset_bx);
    int32_t min_ry = -ray.offset_by;
    int32_t max_ry = MAX(min_ry, (int32_t)ymapmax + SCREEN_HEIGHT - 1 - ray.offset_by);
    int32_t tx = MAX(min_rx, MIN(max_rx, (int32_t)hp->x));
    int32_t ty = MAX(min_ry, MIN(max_ry, (int32_t)hp->y));

    ray.x = (s16)tx;
    ray.y = (s16)ty;
    ray.flags.flip_x = (hp->flags & COOP_POSE_FLAG_FLIP_X) ? 1 : 0;
    ray.speed_x = 0;
    ray.speed_y = 0;
    decalage_en_cours = 0;
    ray.follow_id = -1;
    ray.iframes_timer = 90;
    ray_se_noie = 0;
    in_air_because_hit = 0;

    if (ray_mode != MODE_2_RAY_ON_MS && ray_mode != MODE_4_MORT_DE_RAYMAN_ON_MS) {
        for (int tries = 0; tries < 6; ++tries) {
            int32_t fx = (int32_t)ray.x + ray.offset_bx;
            int32_t fy = (int32_t)ray.y + ray.offset_by;
            u8 foot_b = BTYP(fx >> 4, fy >> 4);
            u8 body_b = BTYP(fx >> 4, (fy - 8) >> 4);
            if (foot_b == BTYP_WATER || foot_b == BTYP_SPIKES || foot_b == BTYP_HURT ||
                (block_flags[body_b] & (1u << BLOCK_FULLY_SOLID))) {
                if ((int32_t)ray.y - 16 >= min_ry) {
                    ray.y = (s16)(ray.y - 16);
                } else {
                    break;
                }
            } else {
                break;
            }
        }
        set_main_and_sub_etat(&ray, 2, 1);
    }

    int32_t cx_target = hp->cam_x;
    int32_t cy_target = hp->cam_y;
    if (cx_target == 0 && cy_target == 0 && (tx > SCREEN_WIDTH || ty > SCREEN_HEIGHT)) {
        cx_target = tx + ray.offset_bx - (SCREEN_WIDTH / 2);
        cy_target = ty + ray.offset_by - (SCREEN_HEIGHT / 2);
    }
    int32_t max_cx = MAX(0, (int32_t)xmapmax);
    int32_t max_cy = MAX(0, (int32_t)ymapmax);
    s16 cam_x = (s16)MAX(0, MIN(max_cx, cx_target));
    s16 cam_y = (s16)MAX(0, MIN(max_cy, cy_target));

    if (cam_x < scroll_start_x) scroll_start_x = cam_x;
    if (cam_x > scroll_end_x)   scroll_end_x = cam_x;
    if (cam_y < scroll_start_y) scroll_start_y = cam_y;
    if (cam_y > scroll_end_y)   scroll_end_y = cam_y;

    xmap = cam_x;
    ymap = cam_y;
    xmap_old = cam_x;
    ymap_old = cam_y;
    scroll_x = -1;
    scroll_y = -1;
    h_scroll_speed = 0;
    v_scroll_speed = 0;
    calc_obj_pos(&ray);
    build_active_table();
}

static void coop_warp_into_locked_arena_if_outside(void) {
    if (!coop_is_active() || !scrollLocked || dans_la_map_monde || !RaymanDansUneMapDuJeu ||
        new_level || new_world) {
        return;
    }
    if (g_coop.local_lifecycle != COOP_LIFE_ALIVE || !ray.flags.alive ||
        ray_mode == MODE_3_MORT_DE_RAYMAN ||
        ray_mode == MODE_2_RAY_ON_MS ||
        ray_mode == MODE_4_MORT_DE_RAYMAN_ON_MS) {
        return;
    }

    int32_t arena_x1 = scroll_start_x;
    int32_t arena_x2 = scroll_end_x + SCREEN_WIDTH;
    int32_t arena_y1 = scroll_start_y;
    int32_t arena_y2 = scroll_end_y + SCREEN_HEIGHT;
    int32_t fx = (int32_t)ray.x + ray.offset_bx;
    int32_t fy = (int32_t)ray.y + ray.offset_by;
    if (fx >= arena_x1 + 8 && fx <= arena_x2 - 8 &&
        fy >= arena_y1 + 16 && fy <= arena_y2 - 4) {
        return;
    }

    int32_t min_rx = arena_x1 + 24 - ray.offset_bx;
    int32_t max_rx = MAX(min_rx, arena_x2 - 24 - ray.offset_bx);
    int32_t min_ry = arena_y1 + 24 - ray.offset_by;
    int32_t max_ry = MAX(min_ry, arena_y2 - 24 - ray.offset_by);

    bool found = false;
    int32_t tx = arena_x1 + (SCREEN_WIDTH / 2) - ray.offset_bx;
    int32_t ty = arena_y1 + 64 - ray.offset_by;
    for (uint8_t s = 0u; s < COOP_MAX_PLAYERS; ++s) {
        if (s == g_coop.local_slot) continue;
        const coop_player_pose_t* p = &g_coop.players[s];
        if (!p->occupied || p->lifecycle != COOP_LIFE_ALIVE ||
            (p->flags & COOP_POSE_FLAG_ALIVE) == 0u) {
            continue;
        }
        int32_t px = (int32_t)p->x + ray.offset_bx;
        int32_t py = (int32_t)p->y + ray.offset_by;
        if (px >= arena_x1 && px <= arena_x2 && py >= arena_y1 && py <= arena_y2) {
            tx = p->x;
            ty = p->y;
            found = true;
            break;
        }
    }
    (void)found;
    tx = MAX(min_rx, MIN(max_rx, tx));
    ty = MAX(min_ry, MIN(max_ry, ty));

    ray.x = (s16)tx;
    ray.y = (s16)ty;
    ray.speed_x = 0;
    ray.speed_y = 0;
    decalage_en_cours = 0;
    ray.follow_id = -1;
    ray.iframes_timer = 90;
    ray_se_noie = 0;
    in_air_because_hit = 0;

    for (int tries = 0; tries < 6; ++tries) {
        int32_t rfx = (int32_t)ray.x + ray.offset_bx;
        int32_t rfy = (int32_t)ray.y + ray.offset_by;
        u8 foot_b = BTYP(rfx >> 4, rfy >> 4);
        u8 body_b = BTYP(rfx >> 4, (rfy - 8) >> 4);
        if (foot_b == BTYP_WATER || foot_b == BTYP_SPIKES || foot_b == BTYP_HURT ||
            (block_flags[body_b] & (1u << BLOCK_FULLY_SOLID))) {
            if ((int32_t)ray.y - 16 >= min_ry) {
                ray.y = (s16)(ray.y - 16);
            } else {
                break;
            }
        } else {
            break;
        }
    }
    set_main_and_sub_etat(&ray, 2, 1);

    if (xmap < scroll_start_x) xmap = scroll_start_x;
    if (xmap > scroll_end_x) xmap = scroll_end_x;
    if (ymap < scroll_start_y) ymap = scroll_start_y;
    if (ymap > scroll_end_y) ymap = scroll_end_y;
    LEFT_MAP_BORDER = (s16)(xmap + 20 - ray.offset_bx);
    RIGHT_MAP_BORDER = (s16)(xmap + SCREEN_WIDTH - ray.offset_bx - 36);
    calc_obj_pos(&ray);
}

void coop_pre_tick(void) {
    if (!coop_is_active()) return;
    ++g_coop.tick;
    if (g_coop.boss_target_lock_ticks > 0u) {
        --g_coop.boss_target_lock_ticks;
    }
    /* Clear per-tick local follow_x/y on Client multi-sprite platforms before receiving this
       tick's animation frame updates from Host (mirrors vanilla CALC_FOLLOW_SPRITE_SPEED=0
       on ticks where anim_frame did not advance). */
    if (coop_is_client() && !dans_la_map_monde && level.objects != NULL) {
        for (s32 i = 0; i < actobj.num_active_objects; ++i) {
            obj_t* o = &level.objects[actobj.objects[i]];
            if (o->type != TYPE_140_PT_GRAPPIN && !coop_client_owns_object_type(o->type)) {
                o->follow_x = 0;
                o->follow_y = 0;
            }
        }
    }
    coop_pump_idle();
    coop_warp_into_locked_arena_if_outside();
    coop_update_remote_player_sfx();
    coop_host_spawn_remote_drown_splashes();

    if (coop_is_client()) {
        /* Apply any pending level transition ordered by host (wait if a vignette cutscene is showing) */
        if (g_coop.level_change_pending && !g_coop.vignette_active && !Vignet_To_Display) {
            g_coop.level_change_pending = false;
            g_coop.world_epoch = g_coop.pending_epoch;
            departlevel = g_coop.pending_departlevel;
            if (g_coop.pending_world != num_world) {
                num_world_choice = g_coop.pending_world;
                num_level_choice = g_coop.pending_level;
                new_world = 1;
                new_level = 1;
            } else if (g_coop.pending_level != num_level) {
                num_level_choice = g_coop.pending_level;
                new_level = 1;
            }
        }
        /* Late mid-game join: warp Client directly to Host's current position once in-level pose arrives */
        if (g_coop.late_join_warp_pending && RaymanDansUneMapDuJeu && !dans_la_map_monde &&
            !new_level && !new_world) {
            if (g_coop.has_latest_header &&
                (g_coop.latest_header.flags & COOP_WHDR_IN_WORLD_MAP) == 0u &&
                g_coop.latest_header.world == (uint16_t)num_world &&
                g_coop.latest_header.level == (uint16_t)num_level &&
                g_coop.players[0].occupied &&
                g_coop.player_last_rx_ms[0] != 0u) {
                coop_client_warp_to_host_pose();
                g_coop.late_join_warp_pending = false;
            } else if (map_time > 120) {
                g_coop.late_join_warp_pending = false;
            }
        }
        /* Safety net: if a client entered a level with fade still black (66), kick off fade-in */
        if (RaymanDansUneMapDuJeu && !dans_la_map_monde &&
            fade == 66 && nb_fade == 0 && dead_time == 64 &&
            !new_level && !new_world && map_time > 0) {
            INIT_FADE_IN();
        }
        /* Check if guest caught inside a clapping cymbal should be released */
        coop_guest_check_cymbal_release();
    }
}

/* Vanilla DO_SKO() hurts Rayman right of Mr. Skops' centre every frame. On Host it runs with the
   boss's target pushed into `ray`, so a Guest target only ever hit a discarded shadow copy.
   Apply the rule to each player's own Rayman here, outside target pushing. */
static void coop_skops_behind_rule(void) {
    if (g_coop.local_lifecycle != COOP_LIFE_ALIVE || !ray.flags.alive || ray_mode == 3) return;
    obj_t* sko = coop_skops_chase_obj();
    if (sko != NULL && sko->x + sko->offset_bx < ray.x) {
        RAY_HIT(true, sko);
    }
}

void coop_post_tick(void) {
    if (!coop_is_active()) return;

    /* Guest-triggered level exit: vanilla re-runs TEST_SIGNPOST() each frame while Rayman touches
       the sign (or from DO_MOTEUR_GELE when gele == 2). Host's Rayman is not at the sign, and in
       W6 gele stays 0, so drive the win pose to its end-of-animation level change here. */
    if (g_coop.guest_exit_pending) {
        if (!coop_is_host() || new_level || !coop_ray_in_win_pose()) {
            g_coop.guest_exit_pending = false;
        } else if (gele == 0) {
            TEST_SIGNPOST();
        }
    }

    if (gele != 1 && !dans_la_map_monde) {
        coop_warp_into_locked_arena_if_outside();
        coop_skops_behind_rule();
        coop_fee_trigger_tick();
        coop_black_ray_trigger_tick();
        coop_dark_curse_tick();
        coop_client_dark_fist_prop_tick();
        coop_dark_boss_tick();
        coop_client_dark2_text_tick();
    }

    /* Run local bubble flight & revive checks (frozen during Electoon medallion) */
    if (gele != 1) {
        coop_bubble_tick_local();
    }

    if (coop_is_host()) {
        if (coop_online_is_session_online()) {
            coop_online_update_description("World Map");
        }
        host_broadcast_frame();
    } else if (coop_is_client() && g_coop.connected) {
        coop_player_pose_t my_pose;
        capture_local_pose(&my_pose);
        g_coop.players[g_coop.local_slot] = my_pose;
        uint8_t buf[COOP_NET_MAX_PAYLOAD];
        size_t n = coop_encode_player_pose(&my_pose, buf, sizeof(buf));
        if (n > 0u) {
            (void)coop_net_send_unreliable(&g_coop.udp, &g_coop.host_addr, &g_coop.host_rel,
                                           COOP_MSG_PLAYER_POSE, g_coop.local_slot, buf, n);
        }
    }
}

void coop_on_level_init(bool new_lvl) {
    if (!coop_is_active()) return;
    coop_render_capture_level_palette();
    coop_bubble_on_level_init();
    coop_clear_dark_boss_flags();
    if (g_coop.dark2_text_on) {
        TextDark2_Affiche = false;
    }
    g_coop.spawn_valid = false;
    g_coop.br_armed = false;
    g_coop.br_triggered = false;
    g_coop.dark_curse_count = 0u;
    g_coop.force_run_cursed = false;
    g_coop.fist_prop_shown = false;
    g_coop.dark2_text_on = false;
    g_coop.dark_tiny_pending = 0;
    g_coop.fee_triggered = false;
    g_coop.bonus_perfect_done = false;
    memset(g_coop.last_sent_valid, 0, sizeof(g_coop.last_sent_valid));
    memset(g_coop.client_obj_synced, 0, sizeof(g_coop.client_obj_synced));
    memset(g_coop.rider_owner, -1, sizeof(g_coop.rider_owner));
    memset(g_coop.remote_sfx, 0, sizeof(g_coop.remote_sfx));
    g_coop.local_start_plat_id = -1;
    g_coop.vignette_active = false;
    g_coop.vignette_target_page = 0u;
    g_coop.baseline_sweep_cursor = 0u;
    g_coop.boss_target_lock_ticks = 0u;

    if (coop_is_host()) {
        if (coop_online_is_session_online()) {
            char desc[64];
            snprintf(desc, sizeof(desc), "World %d - Level %d", (int)num_world, (int)num_level);
            coop_online_update_description(desc);
        }
        if (new_lvl) {
            g_coop.active_checkpoint_id = -1;
            if (g_coop.announced_world == num_world && g_coop.announced_level == num_level) {
                g_coop.announced_world = 0;
                g_coop.announced_level = 0;
            } else {
                g_coop.world_epoch++;
                coop_host_broadcast_level_change(num_world, num_level, departlevel, bonus_map);
            }
        }
        for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
            if (g_coop.peers[s].active) {
                g_coop.peers[s].needs_full_sync = true;
            }
        }
    } else if (coop_is_client()) {
        if (!new_lvl) {
            g_coop.late_join_warp_pending = false;
        } else if (g_coop.late_join_warp_pending) {
            /* Force waiting for a fresh post-init in-level pose packet from Host */
            g_coop.player_last_rx_ms[0] = 0u;
        }
    }
}

void coop_on_level_done(void) {
    if (!coop_is_active()) return;
    if (coop_is_host()) {
        coop_host_sync_sax_saved_hp_before_exit();
    }
}

/* --- Host & Client build_active_table --- */

/* Wrap one TYPE_157_EAU strip into [-166, 366] around cam_x exactly like vanilla
   DO_EAU_QUI_MONTE: a 505 wrap (5 strips) steps the 4-piece wave sprite (sub_etat) so the
   pattern stays seamless, and W5:L8's sloped water steps its height by 5 per wrap.
   Host follows vanilla init_y; Client steps the Host-synced y it received. */
static void coop_wrap_eau_strip(obj_t* obj, s16 cam_x, bool host) {
    bool jungle = (num_world == world_1_jungle);
    bool slope = (num_world == world_5_cave && num_level == 8);
    s16 stride = jungle ? 404 : 505;
    s16 min_y = (s16)(ymapmax + (Bloc_lim_H2 - 80));
    s16 sx = (s16)(obj->x - cam_x + 8);
    while (sx < -166) {
        obj->x = (s16)(obj->x + stride);
        sx = (s16)(sx + stride);
        if (!jungle && ++obj->sub_etat >= 4) obj->sub_etat = 0;
        if (slope) {
            s16 ny = (s16)((host ? obj->init_y : obj->y) - 5);
            if (host) obj->init_y = ny;
            obj->y = ny < min_y ? min_y : ny;
        }
    }
    while (sx > 366) {
        obj->x = (s16)(obj->x - stride);
        sx = (s16)(sx - stride);
        if (!jungle && --obj->sub_etat >= 4) obj->sub_etat = 3;
        if (slope) {
            s16 ny = (s16)((host ? obj->init_y : obj->y) + 5);
            if (host) obj->init_y = ny;
            obj->y = ny < min_y ? min_y : ny;
        }
    }
}

void coop_build_active_table_host(void) {
    actobj.objects[0] = -1;
    actobj.num_active_objects = 0;

    for (s32 i = 0; i < level_obj.nb_objects; ++i) {
        obj_t* obj = &level.objects[level_obj.obj_ids[i]];
        obj->field_1C = 0;
    }

    for (s32 i = level_obj.nb_objects - 1; i >= 0; --i) {
        obj_t* obj = &level.objects[level_obj.obj_ids[i]];
        if (obj->field_1C != 0) continue;

        /* Find closest connected player camera to test vanilla action zone! */
        s16 best_cam_x = xmap;
        s16 best_cam_y = ymap;
        bool in_broad_range = false;
        int64_t best_d2 = INT64_MAX;

        /* Check Host camera */
        {
            s32 cx = xmap + 160;
            s32 cy = ymap + 100;
            if (Abs(obj->x - cx) < 660 && Abs(obj->y - cy) < 600) {
                in_broad_range = true;
                int64_t dx = obj->x - cx, dy = obj->y - cy;
                best_d2 = dx * dx + dy * dy;
            }
        }
        /* Check every connected Guest camera (skip for per-player local objects & rising water!) */
        if (!coop_client_owns_object_type(obj->type) &&
            obj->type != TYPE_157_EAU) {
            for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
                if (!g_coop.peers[s].active || !g_coop.players[s].occupied) continue;
                s16 gcx = g_coop.players[s].cam_x;
                s16 gcy = g_coop.players[s].cam_y;
                s32 cx = gcx + 160;
                s32 cy = gcy + 100;
                if (Abs(obj->x - cx) < 660 && Abs(obj->y - cy) < 600) {
                    in_broad_range = true;
                    int64_t dx = obj->x - cx, dy = obj->y - cy;
                    int64_t d2 = dx * dx + dy * dy;
                    if (d2 < best_d2) {
                        best_d2 = d2;
                        best_cam_x = gcx;
                        best_cam_y = gcy;
                    }
                }
            }
        }

        if (obj->type == TYPE_157_EAU && obj->flags.alive &&
            (num_world != world_1_jungle || obj->is_active)) {
            /* Pre-wrap before SET_ACTIVE_FLAG so no strip ever leaves Host's action zone (e.g. while
               Host is bubbled and DO_EAU_QUI_MONTE does not run) and gets REINIT'd for good. */
            coop_wrap_eau_strip(obj, xmap, true);
        }

        if (in_broad_range ||
            (coop_client_owns_object_type(obj->type) &&
             (obj->is_active || obj->active_flag == 0 || obj->active_flag == 4)) ||
            (flags[obj->type] & flags0_0x10_keep_active) ||
            (flags[obj->type] & flags2_0x10_do_not_check_ray_collision)) {
            SET_ACTIVE_FLAG((s16)(obj->x - best_cam_x + 8), (s16)(obj->y - best_cam_y), obj);
        } else {
            obj->is_active = 0;
        }
    }

    for (s32 i = level_obj.nb_objects - 1; i >= 0; --i) {
        obj_t* obj = &level.objects[level_obj.obj_ids[i]];
        if (obj->is_active) {
            obj->screen_x = (s16)(obj->x - xmap + 8);
            obj->screen_y = (s16)(obj->y - ymap);
            if (actobj.num_active_objects < (s32)COUNT(actobj.objects)) {
                actobj.objects[actobj.num_active_objects++] = obj->id;
            }
        } else {
            if (flags[obj->type] & flags0_1_always) {
                del_alwobj(obj->id);
            }
        }
    }
    /* Keep all rising-water strips (TYPE_157_EAU) at one unified height (and wrapped in W1)
       so no strip ever falls out of Host's action zone and splits into two water heights! */
    if (!(num_world == world_5_cave && num_level == 8)) {
        bool have_eau_y = false;
        s16 eau_ref_y = 0;
        if (eau_obj_id >= 0 && eau_obj_id < level.nb_objects && level.objects[eau_obj_id].is_active) {
            have_eau_y = true;
            eau_ref_y = (s16)level.objects[eau_obj_id].y;
        }
        for (s32 i = 0; i < actobj.num_active_objects; ++i) {
            obj_t* obj = &level.objects[actobj.objects[i]];
            if (obj->type != TYPE_157_EAU) continue;
            if (!have_eau_y) {
                have_eau_y = true;
                eau_ref_y = (s16)obj->y;
            }
            obj->y = eau_ref_y;
            if (num_world == 1) {
                s16 sx = (s16)(obj->x - xmap + 8);
                while (sx < -166) { obj->x = (s16)(obj->x + 404); sx = (s16)(sx + 404); }
                while (sx > 366)  { obj->x = (s16)(obj->x - 404); sx = (s16)(sx - 404); }
            }
            obj->screen_x = (s16)(obj->x - xmap + 8);
            obj->screen_y = (s16)(obj->y - ymap);
        }
    }
    if (actobj.num_active_objects < (s32)COUNT(actobj.objects)) {
        actobj.objects[actobj.num_active_objects] = -1;
    }
}

void coop_build_active_table_client(void) {
    actobj.objects[0] = -1;
    actobj.num_active_objects = 0;
    if (level.objects == NULL) return;

    s32 cam_cx = xmap + 160;
    s32 cam_cy = ymap + 100;

    bool have_flat_eau_y = false;
    s16 flat_eau_y = 0;
    if (!(num_world == world_5_cave && num_level == 8)) {
        if (eau_obj_id >= 0 && eau_obj_id < level.nb_objects && level.objects[eau_obj_id].is_active) {
            have_flat_eau_y = true;
            flat_eau_y = (s16)level.objects[eau_obj_id].y;
        } else {
            for (s16 k = 0; k < level.nb_objects; ++k) {
                if (level.objects[k].type == TYPE_157_EAU && level.objects[k].is_active) {
                    have_flat_eau_y = true;
                    flat_eau_y = (s16)level.objects[k].y;
                    break;
                }
            }
        }
    }

    for (s16 i = level.nb_objects - 1; i >= 0; --i) {
        obj_t* obj = &level.objects[i];
        if (coop_client_owns_object_type(obj->type) && !obj->flags.alive) {
            obj->is_active = 0;
        }
        if (obj->type == TYPE_16_FALLPLAT ||
            obj->type == TYPE_17_LIFTPLAT ||
            obj->type == TYPE_26_CRUMBLE_PLAT ||
            obj->type == TYPE_49_MOVE_START_PLAT ||
            obj->type == TYPE_63_MOVE_START_NUA ||
            obj->type == TYPE_87_TAMBOUR1 ||
            obj->type == TYPE_88_TAMBOUR2 ||
            obj->type == TYPE_140_PT_GRAPPIN ||
            obj->type == TYPE_162_UFO_IDC ||
            obj->type == TYPE_214_BOUEE_JOE) {
            if (obj->is_active || obj->active_flag == 0 || obj->active_flag == 4 ||
                (Abs(obj->x - cam_cx) < 660 && Abs(obj->y - cam_cy) < 600) ||
                (Abs(obj->init_x - cam_cx) < 660 && Abs(obj->init_y - cam_cy) < 600)) {
                obj->field_1C = 0;
                SET_ACTIVE_FLAG((s16)(obj->x - xmap + 8), (s16)(obj->y - ymap), obj);
            } else {
                obj->is_active = 0;
            }
        } else if ((obj->type == TYPE_99_RAY_POS || obj->type == TYPE_204_BLACK_RAY ||
                    obj->type == TYPE_205_BLACK_FIST) && obj->flags.alive && !obj->is_active) {
            obj->is_active = 1;
        } else if ((obj->type == TYPE_64_SCROLL || obj->type == TYPE_137_REDUCTEUR ||
                    obj->type == TYPE_153_FEE || obj->type == TYPE_207_POELLE ||
                    obj->type == TYPE_236_ANNULE_SORT_DARK) &&
                   obj->flags.alive && !obj->is_active &&
                   Abs(obj->x - cam_cx) < 420 && Abs(obj->y - cam_cy) < 320) {
            obj->is_active = 1;
        } else if (obj->type == TYPE_21_PHOTOGRAPHE && obj->flags.alive && !obj->is_active &&
                   Abs(obj->x - cam_cx) < 420 && Abs(obj->y - cam_cy) < 320) {
            /* Static, always-alive checkpoint NPC: keep it visible on Client's own camera even
               when Host's activity bit for it blinks. Host still drives its animation. */
            obj->is_active = 1;
        }
        if (!obj->is_active) {
            if (flags[obj->type] & flags0_1_always) {
                del_alwobj(obj->id);
            }
            continue;
        }
        if (obj->eta == NULL) {
            continue;
        }
        bool keep = coop_client_owns_object_type(obj->type) ||
                    obj->type == TYPE_197_MEDAILLON_TOON ||
                    obj->type == TYPE_157_EAU ||
                    (flags[obj->type] & flags0_0x80_boss) ||
                    (flags[obj->type] & flags2_0x10_do_not_check_ray_collision) ||
                    (Abs(obj->x - cam_cx) < 660 && Abs(obj->y - cam_cy) < 600);
        if (!keep) continue;
        if (obj->type == TYPE_197_MEDAILLON_TOON) {
            obj->x = (s16)(xmap - (obj->offset_bx - 160));
            obj->y = (s16)(ymap - obj->offset_by);
        } else if (obj->type == TYPE_157_EAU) {
            /* Keep Host's authoritative unified water height (y), and tile the 4/5 water strips
               horizontally across Client's own camera viewport (xmap) like vanilla DO_EAU_QUI_MONTE! */
            if (have_flat_eau_y) {
                obj->y = flat_eau_y;
            }
            coop_wrap_eau_strip(obj, xmap, false);
        }
        obj->screen_x = (s16)(obj->x - xmap + 8);
        obj->screen_y = (s16)(obj->y - ymap);
        if (actobj.num_active_objects < (s32)COUNT(actobj.objects)) {
            actobj.objects[actobj.num_active_objects++] = obj->id;
        }
    }
    if (actobj.num_active_objects < (s32)COUNT(actobj.objects)) {
        actobj.objects[actobj.num_active_objects] = -1;
    }
}

/* Vanilla in_action_zone() for obj against the local player's own camera. Host reads its camera
   from its last captured pose because xmap may be swapped to a guest camera during targeting. */
static bool coop_obj_in_local_action_zone(obj_t* obj) {
    s16 cx = xmap;
    s16 cy = ymap;
    if (coop_is_host()) {
        cx = g_coop.players[0].cam_x;
        cy = g_coop.players[0].cam_y;
    }
    s16 saved_ot = ot;
    ot = (s16)obj->type;
    bool in_zone = in_action_zone((s16)(obj->x - cx + 8), (s16)(obj->y - cy), obj, 1);
    ot = saved_ot;
    return in_zone;
}

bool coop_buoy_push_allowed(void* poi2_ptr) {
    if (!coop_is_active() || poi2_ptr == NULL) return true;
    return coop_obj_in_local_action_zone((obj_t*)poi2_ptr);
}

/* Client mirror of DO_OBJ_COLLISIONS()' TYPE_BOUEE_JOE case for the Host-synced nose fish
   (TYPE_104_POI2) against Client's own buoys. The fish's reaction stays Host-driven, so a push
   only starts while the buoy is not already being pushed (config == 0). */
void coop_client_push_local_buoys(void) {
    if (!coop_is_client() || level.objects == NULL) return;
    for (s32 i = 0; i < actobj.num_active_objects; ++i) {
        obj_t* fish = &level.objects[actobj.objects[i]];
        if (fish->type != TYPE_104_POI2 || !fish->is_active || !fish->flags.alive) continue;
        if (!coop_obj_in_local_action_zone(fish)) continue;
        s16 in_x, in_y, in_w, in_h;
        GET_ANIM_POS(fish, &in_x, &in_y, &in_w, &in_h);
        in_x += 4;
        in_y += 4;
        in_w -= 8;
        in_h -= 8;
        for (s32 j = 0; j < actobj.num_active_objects; ++j) {
            obj_t* buoy = &level.objects[actobj.objects[j]];
            if (buoy->type != TYPE_214_BOUEE_JOE || !buoy->is_active || buoy->config != 0) continue;
            if (buoy->main_etat == 2 && buoy->sub_etat == 6) continue;
            s16 bx, by, bw, bh;
            if (!GET_SPRITE_POS(buoy, buoy->follow_sprite, &bx, &by, &bw, &bh) ||
                !inter_box(bx, by, bw, bh, in_x, in_y, in_w, in_h)) {
                continue;
            }
            s32 rel = (buoy->x + buoy->offset_bx) - fish->x - fish->offset_bx;
            if (fish->flags.flip_x && rel > -1) {
                buoy->config = 1;
                buoy->speed_x = 8;
            } else if (!fish->flags.flip_x && rel < 0) {
                buoy->config = 1;
                buoy->speed_x = -8;
            }
        }
    }
}

void coop_client_update_ray_dists(void) {
    if (!coop_is_client() || level.objects == NULL) return;
    for (s32 i = 0; i < actobj.num_active_objects; ++i) {
        obj_t* obj = &level.objects[actobj.objects[i]];
        if (obj->flags.follow_enabled) {
            SET_RAY_DIST(obj);
        } else {
            obj->ray_dist = 10000;
        }
        /* Exact vanilla wind push/suck when guest is in front of an actively blowing/sucking trumpet */
        if (obj->type == TYPE_70_TROMPETTE && obj->is_active && obj->flags.alive &&
            obj->main_etat == 0) {
            u8 se = obj->sub_etat;
            u8 saved_timer = obj->timer;
            if ((se == 2 && obj->anim_frame >= 10) || se == 4) {
                trompetteWind(obj, false);
            } else if ((se == 6 && obj->anim_frame >= 10) || se == 7) {
                trompetteWind(obj, true);
            }
            obj->timer = saved_timer;
        }
        /* Exact vanilla DO_SPECIAL_PLATFORM local-Rayman catapult / jump-boost / release on Client! */
        if (ray.follow_id == obj->id) {
            switch (obj->type) {
                case TYPE_BIG_BOING_PLAT:
                case TYPE_BOING_PLAT:
                    if (obj->main_etat == 2 && !(obj->y == obj->init_y && obj->speed_y > 0) &&
                        (button_released & 1) == 1 && options_jeu.test_fire1()) {
                        ray_jump();
                        if (ray.main_etat == 2) {
                            obj->ray_dist = 10000;
                        }
                        s16 spd = obj->speed_y;
                        if (obj->type == TYPE_BIG_BOING_PLAT) {
                            if ((u16)(spd + 2) >= 5u) {
                                if (spd < -2) {
                                    ray.speed_y -= 2;
                                    ray.speed_y += spd;
                                }
                            } else {
                                ray.speed_y -= 2;
                            }
                        } else {
                            if ((u16)(spd + 2) < 5u) {
                                ray.speed_y -= 2;
                            } else if (spd < -2) {
                                ray.speed_y += spd;
                                MAX_2(ray.speed_y, -7);
                            }
                        }
                    }
                    break;
                case TYPE_AUTOJUMP_PLAT:
                case TYPE_MOVE_AUTOJUMP_PLAT:
                case TYPE_CAISSE_CLAIRE:
                case TYPE_GOMME:
                case TYPE_MARK_AUTOJUMP_PLAT:
                    if (obj->iframes_timer == 0) {
                        button_released = 1;
                        if (ray.main_etat == 0 && (ray.sub_etat == 11 || ray.sub_etat == 12)) {
                            RAY_THROW_FIST();
                        }
                        set_main_and_sub_etat(&ray, 0, 0);
                        ray_jump();
                        obj->ray_dist = 10000;
                        jump_time = 12;
                        ray.speed_y -= 3;
                        s16 px = 0, py = 0, pw = 0, ph = 0;
                        GET_SPRITE_POS(obj, obj->follow_sprite, &px, &py, &pw, &ph);
                        decalage_en_cours = (ray.x + ray.offset_bx - px < (pw >> 1)) ? -0x0200 : 0x0200;
                    }
                    break;
                case TYPE_COUTEAU:
                    if (obj->main_etat == 0 && (obj->sub_etat == 9 || obj->sub_etat == 10) &&
                        obj->iframes_timer == 0) {
                        button_released = 1;
                        if (ray.main_etat == 0 && (ray.sub_etat == 11 || ray.sub_etat == 12)) {
                            RAY_THROW_FIST();
                        }
                        set_main_and_sub_etat(&ray, 0, 0);
                        ray_jump();
                        obj->ray_dist = 10000;
                        jump_time = 12;
                        ray.speed_y -= 4;
                        s16 px = 0, py = 0, pw = 0, ph = 0;
                        GET_SPRITE_POS(obj, obj->follow_sprite, &px, &py, &pw, &ph);
                        decalage_en_cours = (ray.x + ray.offset_bx - px < (pw >> 1)) ? -0x0200 : 0x0200;
                    }
                    break;
                case TYPE_INST_PLAT:
                    if (obj->iframes_timer == 0) {
                        s16 px = 0, py = 0, pw = 0, ph = 0;
                        GET_SPRITE_POS(obj, obj->follow_sprite, &px, &py, &pw, &ph);
                        RAY_HIT(false, NULL);
                        ray.flags.flip_x = (ray.x + ray.offset_bx - px < (pw >> 1)) ? 1 : 0;
                    }
                    break;
                case TYPE_CRUMBLE_PLAT:
                case TYPE_PAILLETTE:
                case TYPE_DESTROYING_DOOR:
                    if (!obj->flags.alive || !obj->flags.follow_enabled) {
                        s32 thresh = RayEvts.tiny ? 0x0100 : 0x0200;
                        u8 is_roll = thresh < Abs(decalage_en_cours);
                        ray.follow_id = -1;
                        set_main_and_sub_etat(&ray, 2, obj->type == TYPE_CRUMBLE_PLAT ? 1 : 2);
                        Reset_air_speed(is_roll);
                        jump_time = 0;
                        ray.link = 0;
                        ray.speed_y = 0;
                        obj->ray_dist = 10000;
                    }
                    break;
                default:
                    break;
            }
        }
    }
}

void coop_guest_check_cymbal_release(void) {
    if (!coop_is_client()) return;
    if (!ray.is_active && ray.follow_id >= 0 && level.objects != NULL &&
        ray.follow_id < level.nb_objects) {
        obj_t* cym = &level.objects[ray.follow_id];
        if (cym->type == TYPE_81_CYMBALE || cym->type == TYPE_169_CYMBAL2) {
            bool gone = !cym->is_active || !cym->flags.alive;
            bool opened = (cym->type == TYPE_81_CYMBALE)
                              ? (cym->sub_etat == 3 || cym->sub_etat == 0)
                              : (cym->sub_etat == 11 || cym->link == 5 || cym->sub_etat == 13);
            if (gone) {
                ray.is_active = 1;
                ray.iframes_timer = -1;
                ray.follow_id = -1;
                ray.speed_y = -4;
                set_main_and_sub_etat(&ray, 2, 2);
            } else if (opened) {
                /* Exact vanilla cymbal release (cymbal.c:146-151 & 278-282) */
                s16 sx = 0, sy = 0, sw = 0, sh = 0;
                ray.is_active = 1;
                ray.iframes_timer = -1;
                ray.x -= 4;
                if (GET_SPRITE_POS(cym, 1, &sx, &sy, &sw, &sh)) {
                    ray.y = (s16)(cym->offset_hy + sy - ray.offset_by);
                }
                set_main_and_sub_etat(&ray, 0, 8);
            }
        }
    }
}

/* --- Guest -> Host Interaction Forwarding --- */

bool coop_client_handle_poing_hit(int16_t obj_id, int16_t sprite_id) {
    if (!coop_is_client() || level.objects == NULL || obj_id < 0 || obj_id >= level.nb_objects) {
        return false;
    }
    obj_t* obj = &level.objects[obj_id];
    /* Grapple rings run locally for zero-latency swinging */
    if (obj->type == TYPE_140_PT_GRAPPIN) {
        return false;
    }

    coop_client_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_CEVT_FIST_HIT;
    ev.obj_id = obj_id;
    ev.sprite_id = sprite_id;
    ev.x = poing_obj ? (int16_t)poing_obj->x : 0;
    ev.y = poing_obj ? (int16_t)poing_obj->y : 0;
    ev.speed_x = poing_obj ? poing_obj->speed_x : 0;
    ev.speed_y = poing_obj ? poing_obj->speed_y : 0;
    ev.ray_x = (int16_t)ray.x;
    ev.ray_y = (int16_t)ray.y;
    ev.damage = poing.damage;
    ev.charge = (uint8_t)MIN(poing.charge, 255);
    if (poing_obj && poing_obj->flags.flip_x) ev.flags |= 1u;
    if (poing.is_returning) ev.flags |= 2u;
    if (ray.flags.flip_x) ev.flags |= 4u;
    coop_send_client_event(&ev);

    /* Instant local visual/audio bounce feedback */
    do_boum();
    if (flags[obj->type] & flags3_1_poing_collision_snd) {
        PlaySnd(214, obj->id);
    }
    return true;
}

bool coop_client_handle_ray_collision(int16_t obj_id, uint16_t obj_type) {
    if (!coop_is_client()) return false;
    switch (obj_type) {
        case TYPE_124_PANCARTE:
            /* Left-arrow return-to-map sign at level start must do nothing on Client! */
            return true;
        case TYPE_161_WIZ:
        case TYPE_142_ONEUP:
        case TYPE_95_POING_POWERUP:
        case TYPE_2_POWERUP:
        case TYPE_82_JAUGEUP:
        case TYPE_38_GRAINE:
        case TYPE_133_SUPERHELICO:
        case TYPE_42_SIGNPOST:
        case TYPE_164_GENERATING_DOOR:
        case TYPE_108_DARK2_PINK_FLY:
        case TYPE_148_GRAP_BONUS: {
            coop_client_event_t ev;
            memset(&ev, 0, sizeof(ev));
            ev.kind = COOP_CEVT_RAY_COLL;
            ev.obj_id = obj_id;
            ev.arg = (int16_t)obj_type;
            ev.ray_x = (int16_t)ray.x;
            ev.ray_y = (int16_t)ray.y;
            if (ray.flags.flip_x) ev.flags |= 4u;
            coop_send_client_event(&ev);
            /* Hide pickup optimistically on client until host confirms */
            if (obj_type == TYPE_161_WIZ && level.objects != NULL && obj_id >= 0 && obj_id < level.nb_objects) {
                level.objects[obj_id].sub_etat = 23;
            }
            return true; /* handled via host authority */
        }
        case TYPE_78_PIRATE_BOMB:
        case TYPE_119_TNT_BOMB: {
            coop_client_event_t ev;
            memset(&ev, 0, sizeof(ev));
            ev.kind = COOP_CEVT_RAY_COLL;
            ev.obj_id = obj_id;
            ev.arg = (int16_t)obj_type;
            ev.ray_x = (int16_t)ray.x;
            ev.ray_y = (int16_t)ray.y;
            coop_send_client_event(&ev);
            return false; /* ALSO allow local damage on guest! */
        }
        default:
            return false; /* run local damage/effect on guest */
    }
}

void coop_client_notify_land_on_object(int16_t obj_id, int16_t ray_speed_y) {
    if (!coop_is_client() || obj_id < 0) return;
    coop_client_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_CEVT_LAND_OBJ;
    ev.obj_id = obj_id;
    ev.speed_y = ray_speed_y;
    coop_send_client_event(&ev);
}

/* --- Host Broadcast Helpers --- */

void coop_host_broadcast_pickup(coop_pickup_kind_t kind, uint8_t collector_slot,
                                int16_t arg1, int16_t arg2) {
    if (!coop_is_host()) return;
    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_PICKUP_AWARD;
    ev.slot = collector_slot;
    ev.arg_u8 = (uint8_t)kind;
    ev.a = arg1;
    ev.b = arg2;
    coop_broadcast_host_event(&ev);
}

static void coop_snap_save1_to_checkpoint(const obj_t* cp_obj) {
    if (cp_obj == NULL || !save1.is_just_saved) return;
    s16 rx = (s16)(cp_obj->x + 44 - ray.offset_bx);
    s16 ry = (s16)(cp_obj->y + cp_obj->offset_by - ray.offset_by);
    s16 cx = (s16)MAX(scroll_start_x, MIN(scroll_end_x, (s32)rx + ray.offset_bx - SCREEN_WIDTH / 2));
    s16 cy = (s16)MAX(scroll_start_y, MIN(scroll_end_y, (s32)ry + ray.offset_by - SCREEN_HEIGHT / 2));
    save1.ray_x_pos = rx;
    save1.ray_y_pos = ry;
    save1.x_map = cx;
    save1.y_map = cy;
    save1.ray_screen_x = (s16)(rx - cx + 8);
    save1.ray_screen_y = (s16)(ry - cy);
    save1.ray_main_etat = 0;
    save1.ray_sub_etat = 0;
    save1.ray_anim_index = 0;
    save1.ray_anim_frame = 0;
}

bool coop_host_any_player_alive(void) {
    if (!coop_is_host()) return false;
    if (g_coop.local_lifecycle == COOP_LIFE_ALIVE && ray.flags.alive) return true;
    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        if (!g_coop.peers[s].active) continue;
        if (g_coop.players[s].occupied &&
            g_coop.players[s].lifecycle == COOP_LIFE_ALIVE &&
            (g_coop.players[s].flags & COOP_POSE_FLAG_ALIVE) != 0u) {
            return true;
        }
    }
    return false;
}

int16_t coop_host_water_ref_ymap(void) {
    if (!coop_is_host()) return ymap;
    if (g_coop.local_lifecycle == COOP_LIFE_ALIVE && ray.flags.alive) return ymap;
    bool found = false;
    s16 best_y = ymap;
    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
        if (!g_coop.peers[s].active) continue;
        if (g_coop.players[s].occupied &&
            g_coop.players[s].lifecycle == COOP_LIFE_ALIVE &&
            (g_coop.players[s].flags & COOP_POSE_FLAG_ALIVE) != 0u) {
            s16 gy = g_coop.players[s].cam_y;
            if (!found || gy < best_y) {
                best_y = gy;
                found = true;
            }
        }
    }
    return best_y;
}

void coop_host_broadcast_checkpoint(int16_t obj_id, int16_t x, int16_t y) {
    if (!coop_is_host()) return;
    g_coop.active_checkpoint_id = obj_id;
    if (level.objects != NULL && obj_id >= 0 && obj_id < level.nb_objects) {
        coop_snap_save1_to_checkpoint(&level.objects[obj_id]);
    }
    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_CHECKPOINT;
    ev.a = obj_id;
    ev.b = x;
    ev.c = y;
    coop_broadcast_host_event(&ev);
}

void coop_host_broadcast_level_change(int16_t world, int16_t level_num,
                                      uint8_t dep, uint8_t bonus) {
    if (!coop_is_host()) return;
    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_LEVEL_CHANGE;
    ev.epoch = g_coop.world_epoch;
    ev.a = world;
    ev.b = level_num;
    ev.arg_u8 = dep;
    ev.arg2_u8 = bonus;
    coop_broadcast_host_event(&ev);
}

void coop_host_on_world_map_level_selected(int16_t world, int16_t level_num) {
    if (!coop_is_host() || world <= 0 || level_num <= 0) return;
    g_coop.world_epoch++;
    g_coop.announced_world = world;
    g_coop.announced_level = level_num;
    coop_host_broadcast_level_change(world, level_num, 1u, 0u);
}

void coop_host_broadcast_sfx(int16_t sound_id, int16_t obj_id) {
    if (!coop_is_host()) return;
    coop_host_event_t ev;
    memset(&ev, 0, sizeof(ev));
    ev.kind = COOP_HEVT_SFX;
    ev.a = sound_id;
    ev.b = obj_id;
    coop_broadcast_host_event(&ev);
}

/* --- World Map Sync --- */

bool coop_world_map_client_mirrors_jumelle(void) {
    if (!coop_is_client() || !dans_la_map_monde || !g_coop.has_latest_header) {
        return false;
    }
    return g_coop.latest_header.world_map_jum_auto == 0u;
}

void coop_on_world_map_tick(void) {
    if (!coop_is_active()) return;
    ++g_coop.tick;
    coop_pump_idle();
    /* Allow any player on the World Map to cycle their character color with 'C' */
    {
        static bool s_c_held = false;
        bool c_now = TOUCHE(SC_C) != 0;
        if (c_now && !s_c_held) {
            uint8_t next_col = (uint8_t)((g_coop.local_color + 1u) % COOP_MAX_PLAYERS);
            for (uint8_t tries = 0u; tries < COOP_MAX_PLAYERS; ++tries) {
                uint8_t cand = (uint8_t)((next_col + tries) % COOP_MAX_PLAYERS);
                if (cand == g_coop.local_color || (g_coop.occupied_color_mask & (1u << cand)) == 0u) {
                    coop_request_color(cand);
                    break;
                }
            }
        }
        s_c_held = c_now;
    }
    if (coop_is_host()) {
        if (coop_online_is_session_online()) {
            coop_online_update_description("World Map");
        }
        host_broadcast_frame();
    } else if (coop_is_client() && g_coop.has_latest_header) {
        const coop_world_header_t* h = &g_coop.latest_header;
        static uint8_t s_prev_host_jum_auto = 0u;

        /* Mirror host Rayman position, facing, walk animation, and selected stage node */
        s16 target_x = h->world_map_x;
        s16 target_y = h->world_map_y;
        s16 dx = (s16)(target_x - ray.x);
        s16 dy = (s16)(target_y - ray.y);
        if (Abs(dx) > 64 || Abs(dy) > 64) {
            ray.x = target_x;
            ray.y = target_y;
        } else {
            ray.x += (s16)(dx / 2);
            ray.y += (s16)(dy / 2);
        }
        ray.flags.flip_x = h->world_map_dir != 0u;
        u8 want_etat = (h->flags & COOP_WHDR_WORLD_MAP_MOV) ? 1u : 0u;
        if (ray.main_etat != want_etat) {
            set_main_and_sub_etat(&ray, want_etat, 0);
        }
        if (h->world_map_node < COOP_MAX_WORLD_NODES && num_world_choice != (s16)h->world_map_node) {
            num_world_choice = (s16)h->world_map_node;
            CHANGE_STAGE_NAMES();
            old_num_world = num_world_choice;
        }

        /* Mirror Host binoculars exactly whenever Host is NOT in idle roaming mode;
           when Host enters idle roaming (world_map_jum_auto != 0), let Client roam freely! */
        if (h->world_map_jum_auto == 0u) {
            ModeAutoJumelle = 0;
            ChangeJumelleSizeOK &= ~4;
            CompteurJumelle = 0;

            xmap = h->world_map_cam_x;
            ymap = h->world_map_cam_y;
            s32 new_jx = (s32)h->world_map_jum_x;
            s32 new_jy = (s32)h->world_map_jum_y;
            s32 new_r = (s32)MAX(25u, MIN(64u, h->world_map_jum_r));
            s32 new_amp = (s32)h->world_map_jum_amp;
            bool need_zoom_recalc = (RayonJumelle != new_r) || (JumelleZoomAmp != new_amp);

            JumellePosX = new_jx;
            JumellePosY = new_jy;
            PositionJumelleX16 = 16 * JumellePosX;
            PositionJumelleY16 = 16 * JumellePosY;
            PositionJumelleDemandeX = JumellePosX;
            PositionJumelleDemandeY = JumellePosY;
            RayonJumelle = new_r;
            JumelleZoomAmp = new_amp;
            ChangeJumelleVariable();
            if (need_zoom_recalc && JumelleEffetAutorise) {
                JumelleZoomActif = (JumelleZoomAmp != 0) ? 1 : 0;
                PrepareJumelleZoom();
            }
        } else if (s_prev_host_jum_auto == 0u) {
            /* Host just entered idle roaming: kick off local free roaming on Client */
            ChangeJumelleSizeOK = 4;
            CompteurJumelle = 1799;
            ModeAutoJumelle = 0;
        }
        s_prev_host_jum_auto = h->world_map_jum_auto;

        CalcObjPosInWorldMap(&ray);
    }
}

bool coop_world_map_should_enter_level(void) {
    if (!coop_is_client() || !g_coop.world_map_enter_requested) return false;
    g_coop.world_map_enter_requested = false;
    g_coop.level_change_pending = false;
    g_coop.world_epoch = g_coop.pending_epoch;
    num_world_choice = g_coop.pending_world;
    num_level_choice = g_coop.pending_level;
    return true;
}

void coop_on_world_map_render(void) {
    /* World map overlays handled by coop_render_hud_overlays */
}
