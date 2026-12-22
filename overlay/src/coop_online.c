/* Hybrid-UDP-Forwarder (coop-forwarder) integration & persistent Opt-In config.
   Included from coop_runtime.c (unity build). */

#include <ctype.h>
#include "coopnet/coopnet.h"
#include "coopnet_config.h"

#define COOP_ONLINE_MAX_ROOMS 32u

static const char s_coop_cfg_path[] = "coop-config.txt";

static bool s_cfg_loaded = false;
static bool s_cfg_online_accepted = false;
static bool s_cfg_censor_code = false;
static char s_cfg_room_name[COOPNET_MAX_ROOM_NAME_LEN + 1] = "Rayman Coop";

/* Resolved forwarder endpoint cache (only populated after opt-in) */
static bool s_ep_resolved = false;
static char s_ep_host[256] = "";
static uint16_t s_ep_port = 0u;

/* Active session online state (attached to g_coop.udp.relay) */
static bool s_session_online = false;
static bool s_session_room_ready = false;
static bool s_session_error = false;
static char s_session_err_msg[64] = "";
static char s_session_room_code[COOPNET_ROOM_CODE_LEN + 1] = "";
static char s_session_last_desc[COOPNET_MAX_DESC_LEN + 1] = "";

/* Server browser state (separate coopnet_client_t, only created after opt-in) */
static coopnet_client_t* s_browser_net = NULL;
static bool s_browser_loading = false;
static char s_browser_err_msg[64] = "";
static coopnet_room_info_t s_browser_rooms[COOP_ONLINE_MAX_ROOMS];
static size_t s_browser_room_count = 0u;

static void coop_online_sanitize_text(const char* in, char* out, size_t cap,
                                      const char* fallback) {
    if (out == NULL || cap == 0u) return;
    size_t w = 0u;
    if (in != NULL) {
        for (const char* p = in; *p != '\0' && w + 1u < cap; ++p) {
            unsigned char c = (unsigned char)*p;
            if (isalnum(c) || c == ' ' || c == '_' || c == '-' ||
                c == '#' || c == '?' || c == '=') {
                out[w++] = (char)c;
            }
        }
    }
    while (w > 0u && out[w - 1u] == ' ') --w;
    out[w] = '\0';
    if (w == 0u && fallback != NULL) {
        snprintf(out, cap, "%s", fallback);
    }
}

static void coop_config_save(void) {
    FILE* f = fopen(s_coop_cfg_path, "w");
    if (!f) return;
    fprintf(f, "onlineCoopAccepted=%d\n", s_cfg_online_accepted ? 1 : 0);
    fprintf(f, "censorCode=%d\n", s_cfg_censor_code ? 1 : 0);
    fprintf(f, "roomName=%s\n", s_cfg_room_name);
    fclose(f);
}

static void coop_config_ensure_loaded(void) {
    if (s_cfg_loaded) return;
    s_cfg_loaded = true;
    s_cfg_online_accepted = false;
    s_cfg_censor_code = false;
    snprintf(s_cfg_room_name, sizeof(s_cfg_room_name), "%s", "Rayman Coop");

    FILE* f = fopen(s_coop_cfg_path, "r");
    if (!f) return;
    char line[160];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (strncmp(line, "onlineCoopAccepted=", 19) == 0) {
            s_cfg_online_accepted = (line[19] == '1' || line[19] == 't' || line[19] == 'T');
        } else if (strncmp(line, "censorCode=", 11) == 0) {
            s_cfg_censor_code = (line[11] == '1' || line[11] == 't' || line[11] == 'T');
        } else if (strncmp(line, "roomName=", 9) == 0) {
            coop_online_sanitize_text(line + 9, s_cfg_room_name, sizeof(s_cfg_room_name), "Rayman Coop");
        }
    }
    fclose(f);
}

bool coop_config_online_accepted(void) {
    coop_config_ensure_loaded();
    return s_cfg_online_accepted;
}

void coop_config_set_online_accepted(bool accepted) {
    coop_config_ensure_loaded();
    s_cfg_online_accepted = accepted;
    coop_config_save();
    if (!accepted) {
        coop_online_browser_close();
        s_ep_resolved = false;
        s_ep_host[0] = '\0';
        s_ep_port = 0u;
    }
}

bool coop_config_censor_code(void) {
    coop_config_ensure_loaded();
    return s_cfg_censor_code;
}

void coop_config_set_censor_code(bool censor) {
    coop_config_ensure_loaded();
    s_cfg_censor_code = censor;
    coop_config_save();
}

const char* coop_config_room_name(void) {
    coop_config_ensure_loaded();
    return s_cfg_room_name;
}

void coop_config_set_room_name(const char* name) {
    coop_config_ensure_loaded();
    coop_online_sanitize_text(name, s_cfg_room_name, sizeof(s_cfg_room_name), "Rayman Coop");
    coop_config_save();
}

bool coop_online_is_room_code(const char* text) {
    if (text == NULL) return false;
    while (*text == ' ' || *text == '\t') ++text;
    size_t len = strlen(text);
    while (len > 0u && (text[len - 1u] == ' ' || text[len - 1u] == '\t')) --len;
    if (len != COOPNET_ROOM_CODE_LEN) return false;
    for (size_t i = 0u; i < len; ++i) {
        if (!isalnum((unsigned char)text[i])) return false;
    }
    return true;
}

static bool coop_online_ensure_endpoint(char* err_buf, size_t err_cap) {
    if (!coop_config_online_accepted()) {
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "%s", "online co-op disabled");
        return false;
    }
    if (s_ep_resolved && s_ep_host[0] != '\0' && s_ep_port > 0u) {
        return true;
    }

    char host[256];
    snprintf(host, sizeof(host), "%s", COOPNET_MOD_FALLBACK_HOST);
    uint16_t port = (uint16_t)COOPNET_MOD_FALLBACK_PORT;

    uint8_t dht_pk[32];
    const uint8_t* dht_ptr =
        (COOPNET_MOD_DHT_PUBKEY_HEX[0] != '\0' &&
         coopnet_parse_hex_pubkey(COOPNET_MOD_DHT_PUBKEY_HEX, dht_pk))
            ? dht_pk
            : NULL;
    const char* url = (COOPNET_MOD_DISCOVERY_URL[0] != '\0') ? COOPNET_MOD_DISCOVERY_URL : NULL;

    (void)coopnet_resolve_endpoint("coopnet_endpoint.txt", url, dht_ptr, 4500u,
                                   host, sizeof(host), &port);
    if (host[0] == '\0' || port == 0u) {
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "%s", "no relay configured");
        return false;
    }

    snprintf(s_ep_host, sizeof(s_ep_host), "%s", host);
    s_ep_port = port;
    s_ep_resolved = true;
    return true;
}

static coopnet_client_t* coop_online_create_client(char* err_buf, size_t err_cap) {
    if (!coop_online_ensure_endpoint(err_buf, err_cap)) {
        return NULL;
    }
    coopnet_config_t cfg;
    coopnet_config_init(&cfg);
    cfg.server_host = s_ep_host;
    cfg.server_port = s_ep_port;
    cfg.game_id = COOPNET_MOD_GAME_ID;
    coopnet_client_t* net = coopnet_create(&cfg);
    if (net == NULL && err_buf && err_cap) {
        snprintf(err_buf, err_cap, "%s", "could not reach relay");
    }
    return net;
}

static const char* coop_online_error_text(coopnet_error_t err) {
    switch (err) {
        case COOPNET_ERR_ROOM_NOT_FOUND: return "room not found";
        case COOPNET_ERR_ROOM_FULL:      return "room is full";
        case COOPNET_ERR_RATE_LIMITED:   return "rate limited";
        case COOPNET_ERR_SERVER_FULL:    return "relay server full";
        case COOPNET_ERR_INVALID_CHARS:  return "invalid room text";
        case COOPNET_ERR_TIMEOUT:        return "relay timed out";
        default:                         return "online error";
    }
}

static void coop_online_session_cleanup(void) {
    if (g_coop.udp.relay != NULL) {
        coopnet_leave_room(g_coop.udp.relay);
        coopnet_destroy(g_coop.udp.relay);
        g_coop.udp.relay = NULL;
    }
    s_session_online = false;
    s_session_room_ready = false;
    s_session_error = false;
    s_session_err_msg[0] = '\0';
    s_session_room_code[0] = '\0';
    s_session_last_desc[0] = '\0';
}

bool coop_start_host_online(bool is_public, const char* room_name) {
    if (!coop_config_online_accepted()) {
        snprintf(s_session_err_msg, sizeof(s_session_err_msg), "%s", "online co-op disabled");
        s_session_error = true;
        return false;
    }
    char clean_name[COOPNET_MAX_ROOM_NAME_LEN + 1];
    coop_online_sanitize_text(room_name, clean_name, sizeof(clean_name), "Rayman Coop");
    coop_config_set_room_name(clean_name);

    /* Close browser client while hosting so we don't keep idle sockets around */
    coop_online_browser_close();

    if (!coop_start_host(COOP_DEFAULT_PORT, "0.0.0.0", 0u)) {
        snprintf(s_session_err_msg, sizeof(s_session_err_msg), "%s", "could not open udp");
        s_session_error = true;
        return false;
    }

    coopnet_client_t* net = coop_online_create_client(s_session_err_msg, sizeof(s_session_err_msg));
    if (net == NULL) {
        coop_stop();
        s_session_error = true;
        return false;
    }

    g_coop.udp.relay = net;
    s_session_online = true;
    s_session_room_ready = false;
    s_session_error = false;
    s_session_err_msg[0] = '\0';
    s_session_room_code[0] = '\0';
    snprintf(s_session_last_desc, sizeof(s_session_last_desc), "%s",
             coop_has_session_password() ? "PW=1 World Map" : "World Map");

    if (coopnet_create_room(net, COOP_MAX_PLAYERS, is_public, clean_name, s_session_last_desc) == 0u) {
        coop_stop();
        snprintf(s_session_err_msg, sizeof(s_session_err_msg), "%s", "invalid room settings");
        s_session_error = true;
        return false;
    }
    fprintf(stderr, "[coop] creating %s online room '%s' on %s:%u\n",
            is_public ? "public" : "private", clean_name, s_ep_host, (unsigned)s_ep_port);
    return true;
}

bool coop_start_client_online(const char* room_code) {
    if (!coop_config_online_accepted()) {
        snprintf(s_session_err_msg, sizeof(s_session_err_msg), "%s", "online co-op disabled");
        s_session_error = true;
        return false;
    }
    if (!coop_online_is_room_code(room_code)) {
        snprintf(s_session_err_msg, sizeof(s_session_err_msg), "%s", "invalid room code");
        s_session_error = true;
        return false;
    }

    char code[COOPNET_ROOM_CODE_LEN + 1];
    while (*room_code == ' ' || *room_code == '\t') ++room_code;
    for (size_t i = 0u; i < COOPNET_ROOM_CODE_LEN; ++i) {
        code[i] = (char)toupper((unsigned char)room_code[i]);
    }
    code[COOPNET_ROOM_CODE_LEN] = '\0';

    coop_online_browser_close();

    bool menu_flag = g_coop.menu_enabled;
    uint32_t prev_account = g_coop.local_account_id;
    coop_stop();
    memset(&g_coop, 0, sizeof(g_coop));
    g_coop.menu_enabled = menu_flag;
    g_coop.local_account_id = prev_account ? prev_account : ((uint32_t)(coop_now_ms() & 0xFFFFu) + 2u);
    coop_reset_runtime_session_state();
    coop_lan_init(&g_coop.lan);

    coopnet_client_t* net = coop_online_create_client(s_session_err_msg, sizeof(s_session_err_msg));
    if (net == NULL) {
        s_session_error = true;
        return false;
    }

    g_coop.udp.relay = net;
    g_coop.host_addr = coop_addr_make_relay(COOPNET_HOST_PEER_ID);
    g_coop.mode = COOP_MODE_CLIENT;
    g_coop.running = true;
    g_coop.connected = false;
    g_coop.local_slot = 0xFFu;
    g_coop.local_color = 1u;
    g_coop.active_checkpoint_id = -1;
    coop_rel_peer_init(&g_coop.host_rel);

    s_session_online = true;
    s_session_room_ready = false;
    s_session_error = false;
    s_session_err_msg[0] = '\0';
    snprintf(s_session_room_code, sizeof(s_session_room_code), "%s", code);

    if (coopnet_join_room(net, code) == 0u) {
        coop_stop();
        snprintf(s_session_err_msg, sizeof(s_session_err_msg), "%s", "invalid room code");
        s_session_error = true;
        return false;
    }
    fprintf(stderr, "[coop] joining online room %s via %s:%u\n",
            code, s_ep_host, (unsigned)s_ep_port);
    return true;
}

static void coop_online_session_tick(void) {
    if (g_coop.udp.relay == NULL) return;
    coopnet_tick(g_coop.udp.relay);
    coopnet_event_t ev;
    while (coopnet_poll_event(g_coop.udp.relay, &ev)) {
        switch (ev.type) {
            case COOPNET_EVENT_ROOM_CREATED:
                snprintf(s_session_room_code, sizeof(s_session_room_code), "%s", ev.room_code);
                s_session_room_ready = true;
                s_session_error = false;
                s_session_err_msg[0] = '\0';
                fprintf(stderr, "[coop] online room created: %s\n", s_session_room_code);
                break;
            case COOPNET_EVENT_ROOM_JOINED:
                snprintf(s_session_room_code, sizeof(s_session_room_code), "%s", ev.room_code);
                s_session_room_ready = true;
                s_session_error = false;
                s_session_err_msg[0] = '\0';
                fprintf(stderr, "[coop] joined online room %s as peer %u\n",
                        s_session_room_code, (unsigned)ev.peer_id);
                break;
            case COOPNET_EVENT_PEER_LEFT:
                if (coop_is_host()) {
                    coop_addr_t raddr = coop_addr_make_relay(ev.peer_id);
                    for (uint8_t s = 1u; s < COOP_MAX_PLAYERS; ++s) {
                        if (g_coop.peers[s].active && coop_addr_equal(&g_coop.peers[s].addr, &raddr)) {
                            g_coop.peers[s].active = false;
                            memset(&g_coop.players[s], 0, sizeof(g_coop.players[s]));
                            coop_recompute_color_mask();
                            fprintf(stderr, "[coop] relay peer %u (slot %u) left\n",
                                    (unsigned)ev.peer_id, (unsigned)s);
                        }
                    }
                } else if (ev.leave_reason == COOPNET_LEAVE_HOST_CLOSED) {
                    snprintf(s_session_err_msg, sizeof(s_session_err_msg), "%s", "host closed room");
                    s_session_error = true;
                }
                break;
            case COOPNET_EVENT_ERROR:
                snprintf(s_session_err_msg, sizeof(s_session_err_msg), "%s",
                         coop_online_error_text(ev.error));
                s_session_error = true;
                fprintf(stderr, "[coop] online error: %s\n", s_session_err_msg);
                break;
            default:
                break;
        }
    }
}

void coop_online_update_description(const char* desc) {
    if (!coop_is_host() || g_coop.udp.relay == NULL || !s_session_room_ready) return;
    char raw[COOPNET_MAX_DESC_LEN + 1];
    char clean[COOPNET_MAX_DESC_LEN + 1];
    if (coop_has_session_password()) {
        snprintf(raw, sizeof(raw), "PW=1 %s", desc ? desc : "Playing");
    } else {
        snprintf(raw, sizeof(raw), "%s", desc ? desc : "Playing");
    }
    coop_online_sanitize_text(raw, clean, sizeof(clean), "Playing");
    if (strcmp(clean, s_session_last_desc) == 0) return;
    snprintf(s_session_last_desc, sizeof(s_session_last_desc), "%s", clean);
    coopnet_room_update_t upd;
    memset(&upd, 0, sizeof(upd));
    upd.mask = COOPNET_UPDATE_DESCRIPTION;
    upd.description = s_session_last_desc;
    (void)coopnet_update_room(g_coop.udp.relay, &upd);
}

bool coop_online_is_session_online(void) {
    return s_session_online && g_coop.udp.relay != NULL;
}

bool coop_online_is_room_ready(void) {
    if (!s_session_online) return true;
    return s_session_room_ready;
}

bool coop_online_has_error(void) {
    return s_session_error;
}

const char* coop_online_error_message(void) {
    return s_session_err_msg;
}

const char* coop_online_room_code(void) {
    return s_session_room_code;
}

const char* coop_online_conn_label(void) {
    if (g_coop.udp.relay == NULL) return "LAN";
    coopnet_conn_state_t st = coopnet_get_connection_state(g_coop.udp.relay);
    switch (st) {
        case COOPNET_STATE_DIRECT_P2P: return "P2P";
        case COOPNET_STATE_RELAYED:    return "RELAY";
        case COOPNET_STATE_CONNECTING: return "SYNC";
        default:                       return "ONLINE";
    }
}

/* --- Server Browser (strictly opt-in) --- */

void coop_online_browser_close(void) {
    if (s_browser_net != NULL) {
        coopnet_destroy(s_browser_net);
        s_browser_net = NULL;
    }
    s_browser_loading = false;
    s_browser_err_msg[0] = '\0';
    s_browser_room_count = 0u;
}

void coop_online_browser_refresh(void) {
    if (!coop_config_online_accepted()) {
        coop_online_browser_close();
        return;
    }
    s_browser_err_msg[0] = '\0';
    s_browser_room_count = 0u;
    if (s_browser_net == NULL) {
        s_browser_net = coop_online_create_client(s_browser_err_msg, sizeof(s_browser_err_msg));
        if (s_browser_net == NULL) {
            s_browser_loading = false;
            return;
        }
    }
    s_browser_loading = true;
    if (coopnet_list_rooms(s_browser_net, 0u) == 0u) {
        s_browser_loading = false;
        snprintf(s_browser_err_msg, sizeof(s_browser_err_msg), "%s", "list request failed");
    }
}

void coop_online_browser_tick(void) {
    if (!coop_config_online_accepted()) {
        if (s_browser_net != NULL) coop_online_browser_close();
        return;
    }
    if (s_browser_net == NULL) return;
    coopnet_tick(s_browser_net);
    coopnet_event_t ev;
    while (coopnet_poll_event(s_browser_net, &ev)) {
        switch (ev.type) {
            case COOPNET_EVENT_ROOM_LIST_ENTRY:
                if (s_browser_room_count < COOP_ONLINE_MAX_ROOMS) {
                    s_browser_rooms[s_browser_room_count++] = ev.room_info;
                }
                break;
            case COOPNET_EVENT_ROOM_LIST_DONE:
                s_browser_loading = false;
                break;
            case COOPNET_EVENT_ERROR:
                s_browser_loading = false;
                snprintf(s_browser_err_msg, sizeof(s_browser_err_msg), "%s",
                         coop_online_error_text(ev.error));
                break;
            default:
                break;
        }
    }
}

size_t coop_online_room_count(void) {
    return coop_config_online_accepted() ? s_browser_room_count : 0u;
}

bool coop_online_room_info(size_t idx, char* out_code, size_t code_cap,
                           char* out_name, size_t name_cap,
                           char* out_desc, size_t desc_cap,
                           uint8_t* out_cur, uint8_t* out_max) {
    if (!coop_config_online_accepted() || idx >= s_browser_room_count) return false;
    const coopnet_room_info_t* r = &s_browser_rooms[idx];
    if (out_code && code_cap) snprintf(out_code, code_cap, "%s", r->room_code);
    if (out_name && name_cap) snprintf(out_name, name_cap, "%s", r->room_name);
    if (out_desc && desc_cap) snprintf(out_desc, desc_cap, "%s", r->description);
    if (out_cur) *out_cur = r->current_players;
    if (out_max) *out_max = r->max_players;
    return true;
}

bool coop_online_browser_loading(void) {
    return s_browser_loading;
}

const char* coop_online_browser_error(void) {
    return s_browser_err_msg;
}
