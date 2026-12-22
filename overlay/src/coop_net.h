#ifndef RAYMAN1_COOP_NET_H
#define RAYMAN1_COOP_NET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define COOP_NET_MAGIC        0x5231u /* 'R','1' */
#define COOP_NET_MAX_DGRAM    1280u
#define COOP_NET_HDR_SIZE     12u
#define COOP_NET_MAX_PAYLOAD  (COOP_NET_MAX_DGRAM - COOP_NET_HDR_SIZE)
#define COOP_NET_FLAG_REL     0x80u
#define COOP_NET_REL_WINDOW   64u
#define COOP_NET_RESEND_MS    40u
#define COOP_LAN_MAX_HOSTS    8u
#define COOP_ADDR_RELAY_IPV4  0x00000001u

struct coopnet_client;

typedef struct coop_addr_t {
    uint32_t ipv4_host; /* host byte order, e.g. 0x7F000001 for 127.0.0.1; COOP_ADDR_RELAY_IPV4 for relay */
    uint16_t port;      /* host byte order; (peer_id + 1) when ipv4_host == COOP_ADDR_RELAY_IPV4 */
} coop_addr_t;

typedef struct coop_udp_t {
    uintptr_t fd;
    bool open;
    uint16_t local_port;
    struct coopnet_client* relay;
} coop_udp_t;

typedef struct coop_rel_slot_t {
    bool in_use;
    uint8_t msg_type;
    uint8_t sender_slot;
    uint16_t seq;
    uint16_t payload_len;
    uint64_t last_sent_ms;
    uint8_t payload[COOP_NET_MAX_PAYLOAD];
} coop_rel_slot_t;

typedef struct coop_rel_peer_t {
    uint16_t next_tx_seq;
    uint16_t rx_ack;
    uint32_t rx_ack_bits;
    bool rx_initialized;
    coop_rel_slot_t tx_buf[COOP_NET_REL_WINDOW];
} coop_rel_peer_t;

typedef struct coop_lan_host_t {
    char address[32];
    uint16_t port;
    uint64_t last_seen_ms;
} coop_lan_host_t;

typedef struct coop_lan_t {
    coop_udp_t listener;
    coop_udp_t searcher;
    bool hosting;
    uint16_t host_game_port;
    uint64_t last_probe_ms;
    coop_lan_host_t hosts[COOP_LAN_MAX_HOSTS];
    size_t host_count;
} coop_lan_t;

/* Monotonic millisecond clock (cross-platform POSIX + Win32) */
uint64_t coop_now_ms(void);

/* Address helpers */
bool coop_addr_parse(const char* text, uint16_t default_port, coop_addr_t* out);
bool coop_addr_equal(const coop_addr_t* a, const coop_addr_t* b);
void coop_addr_format(const coop_addr_t* addr, char* buf, size_t buf_size);
bool coop_addr_is_relay(const coop_addr_t* a);
coop_addr_t coop_addr_make_relay(uint16_t peer_id);
uint16_t coop_addr_relay_peer_id(const coop_addr_t* a);

/* UDP socket lifecycle */
bool coop_udp_open(coop_udp_t* sock, uint32_t bind_ipv4_host, uint16_t port, bool broadcast);
void coop_udp_close(coop_udp_t* sock);
bool coop_udp_send_raw(const coop_udp_t* sock, const coop_addr_t* dst,
                       const uint8_t* data, size_t len);
int coop_udp_recv_raw(const coop_udp_t* sock, uint8_t* buf, size_t cap,
                      coop_addr_t* out_src);

/* Reliable framing layer */
void coop_rel_peer_init(coop_rel_peer_t* peer);
bool coop_net_send_unreliable(const coop_udp_t* sock, const coop_addr_t* dst,
                              const coop_rel_peer_t* peer, uint8_t msg_type,
                              uint8_t sender_slot, const uint8_t* payload,
                              size_t payload_len);
bool coop_net_send_reliable(const coop_udp_t* sock, const coop_addr_t* dst,
                            coop_rel_peer_t* peer, uint8_t msg_type,
                            uint8_t sender_slot, const uint8_t* payload,
                            size_t payload_len, uint64_t now_ms);
void coop_net_flush_reliable(const coop_udp_t* sock, const coop_addr_t* dst,
                             coop_rel_peer_t* peer, uint64_t now_ms);

/* Returns true if packet is valid and should be delivered to application
   (filters duplicate reliable messages and updates ACK state). */
bool coop_net_process_incoming(coop_rel_peer_t* peer,
                               const uint8_t* dgram, size_t dgram_len,
                               uint8_t* out_msg_type, uint8_t* out_sender_slot,
                               bool* out_is_reliable,
                               const uint8_t** out_payload, size_t* out_payload_len);

/* Peek header before peer lookup (for HELLO/WELCOME or slot dispatch) */
bool coop_net_peek_header(const uint8_t* dgram, size_t dgram_len,
                          uint8_t* out_msg_type, uint8_t* out_sender_slot,
                          bool* out_is_reliable);

/* Cross-platform LAN discovery */
void coop_lan_init(coop_lan_t* lan);
void coop_lan_start_search(coop_lan_t* lan, uint64_t now_ms);
void coop_lan_update(coop_lan_t* lan, bool hosting, uint16_t game_port, uint64_t now_ms);
void coop_lan_close(coop_lan_t* lan);

#ifdef __cplusplus
}
#endif

#endif /* RAYMAN1_COOP_NET_H */
