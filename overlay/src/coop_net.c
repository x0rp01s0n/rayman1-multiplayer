#define _POSIX_C_SOURCE 200809L
#include "coop_net.h"
#include "coopnet/coopnet.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mswsock.h>
#include <windows.h>
#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif
typedef int coop_socklen_t;
#define COOP_NATIVE_FD(s) ((SOCKET)(s)->fd)
#define COOP_INVALID_FD ((uintptr_t)INVALID_SOCKET)
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
typedef socklen_t coop_socklen_t;
#define COOP_NATIVE_FD(s) ((int)(s)->fd)
#define COOP_INVALID_FD ((uintptr_t)-1)
#endif

#ifdef _WIN32
static int s_wsa_refcount = 0;

static bool coop_wsa_acquire(void) {
    if (s_wsa_refcount == 0) {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            return false;
        }
    }
    ++s_wsa_refcount;
    return true;
}

static void coop_wsa_release(void) {
    if (s_wsa_refcount > 0) {
        --s_wsa_refcount;
        if (s_wsa_refcount == 0) {
            WSACleanup();
        }
    }
}
#endif

uint64_t coop_now_ms(void) {
#ifdef _WIN32
    return (uint64_t)GetTickCount64();
#else
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0u;
    }
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)(ts.tv_nsec / 1000000L);
#endif
}

static void write_u16_le(uint8_t* p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static uint16_t read_u16_le(const uint8_t* p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static void write_u32_le(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static uint32_t read_u32_le(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool seq_more_recent(uint16_t a, uint16_t b) {
    return (int16_t)(a - b) > 0;
}

bool coop_addr_parse(const char* text, uint16_t default_port, coop_addr_t* out) {
    char host_buf[128];
    const char* colon;
    uint16_t port = default_port;
    struct in_addr in4;

    if (text == NULL || text[0] == '\0' || out == NULL) {
        return false;
    }

    colon = strrchr(text, ':');
    if (colon != NULL) {
        size_t host_len = (size_t)(colon - text);
        char* end = NULL;
        unsigned long parsed;
        if (host_len == 0u || host_len >= sizeof(host_buf)) {
            return false;
        }
        memcpy(host_buf, text, host_len);
        host_buf[host_len] = '\0';
        parsed = strtoul(colon + 1, &end, 10);
        if (end == NULL || *end != '\0' || parsed == 0ul || parsed > 65535ul) {
            return false;
        }
        port = (uint16_t)parsed;
    } else {
        size_t len = strlen(text);
        if (len >= sizeof(host_buf)) {
            return false;
        }
        memcpy(host_buf, text, len + 1u);
    }

    if (strcmp(host_buf, "localhost") == 0) {
        out->ipv4_host = 0x7F000001u;
        out->port = port;
        return true;
    }

    if (inet_pton(AF_INET, host_buf, &in4) == 1) {
        out->ipv4_host = ntohl(in4.s_addr);
        out->port = port;
        return true;
    }

#ifdef _WIN32
    if (!coop_wsa_acquire()) {
        return false;
    }
#endif
    struct addrinfo hints;
    struct addrinfo* res = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    bool ok = false;
    if (getaddrinfo(host_buf, NULL, &hints, &res) == 0 && res != NULL) {
        const struct sockaddr_in* sin = (const struct sockaddr_in*)res->ai_addr;
        out->ipv4_host = ntohl(sin->sin_addr.s_addr);
        out->port = port;
        ok = true;
        freeaddrinfo(res);
    }
#ifdef _WIN32
    coop_wsa_release();
#endif
    return ok;
}

bool coop_addr_equal(const coop_addr_t* a, const coop_addr_t* b) {
    if (a == NULL || b == NULL) return false;
    return a->ipv4_host == b->ipv4_host && a->port == b->port;
}

void coop_addr_format(const coop_addr_t* addr, char* buf, size_t buf_size) {
    if (addr == NULL || buf == NULL || buf_size == 0u) return;
    if (coop_addr_is_relay(addr)) {
        snprintf(buf, buf_size, "relay:peer%u", (unsigned)coop_addr_relay_peer_id(addr));
        return;
    }
    snprintf(buf, buf_size, "%u.%u.%u.%u:%u",
             (unsigned)((addr->ipv4_host >> 24) & 0xFFu),
             (unsigned)((addr->ipv4_host >> 16) & 0xFFu),
             (unsigned)((addr->ipv4_host >> 8) & 0xFFu),
             (unsigned)(addr->ipv4_host & 0xFFu),
             (unsigned)addr->port);
}

bool coop_addr_is_relay(const coop_addr_t* a) {
    return a != NULL && a->ipv4_host == COOP_ADDR_RELAY_IPV4 && a->port > 0u;
}

coop_addr_t coop_addr_make_relay(uint16_t peer_id) {
    coop_addr_t a;
    a.ipv4_host = COOP_ADDR_RELAY_IPV4;
    a.port = (uint16_t)(peer_id + 1u);
    return a;
}

uint16_t coop_addr_relay_peer_id(const coop_addr_t* a) {
    return (a != NULL && a->port > 0u) ? (uint16_t)(a->port - 1u) : 0u;
}

bool coop_udp_open(coop_udp_t* sock, uint32_t bind_ipv4_host, uint16_t port, bool broadcast) {
    struct sockaddr_in local;
    coop_socklen_t addr_len = (coop_socklen_t)sizeof(local);
    int buf_bytes = 512 * 1024;
    int one = 1;

    if (sock == NULL) return false;
    memset(sock, 0, sizeof(*sock));
    sock->fd = COOP_INVALID_FD;

#ifdef _WIN32
    if (!coop_wsa_acquire()) {
        return false;
    }
    SOCKET fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (fd == INVALID_SOCKET) {
        coop_wsa_release();
        return false;
    }
    u_long nonblock = 1;
    if (ioctlsocket(fd, FIONBIO, &nonblock) != 0) {
        closesocket(fd);
        coop_wsa_release();
        return false;
    }
    /* Suppress ICMP Port Unreachable WSAECONNRESET on Windows UDP */
    DWORD bytes_ret = 0;
    BOOL new_behavior = FALSE;
    WSAIoctl(fd, SIO_UDP_CONNRESET, &new_behavior, sizeof(new_behavior),
             NULL, 0, &bytes_ret, NULL, NULL);
#else
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        return false;
    }
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        close(fd);
        return false;
    }
#endif

    (void)setsockopt(fd, SOL_SOCKET, SO_RCVBUF, (const char*)&buf_bytes, sizeof(buf_bytes));
    (void)setsockopt(fd, SOL_SOCKET, SO_SNDBUF, (const char*)&buf_bytes, sizeof(buf_bytes));
    if (broadcast) {
        (void)setsockopt(fd, SOL_SOCKET, SO_BROADCAST, (const char*)&one, sizeof(one));
        (void)setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof(one));
    }

    memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(bind_ipv4_host);
    local.sin_port = htons(port);

    if (bind(fd, (const struct sockaddr*)&local, sizeof(local)) != 0) {
#ifdef _WIN32
        closesocket(fd);
        coop_wsa_release();
#else
        close(fd);
#endif
        return false;
    }

    if (getsockname(fd, (struct sockaddr*)&local, &addr_len) == 0) {
        sock->local_port = ntohs(local.sin_port);
    } else {
        sock->local_port = port;
    }

    sock->fd = (uintptr_t)fd;
    sock->open = true;
    return true;
}

void coop_udp_close(coop_udp_t* sock) {
    if (sock == NULL || !sock->open) return;
#ifdef _WIN32
    closesocket(COOP_NATIVE_FD(sock));
    coop_wsa_release();
#else
    close(COOP_NATIVE_FD(sock));
#endif
    sock->fd = COOP_INVALID_FD;
    sock->open = false;
    sock->local_port = 0u;
}

bool coop_udp_send_raw(const coop_udp_t* sock, const coop_addr_t* dst,
                       const uint8_t* data, size_t len) {
    struct sockaddr_in sin;
    if (sock == NULL || dst == NULL || data == NULL ||
        len == 0u || len > COOP_NET_MAX_DGRAM) {
        return false;
    }
    if (coop_addr_is_relay(dst)) {
        if (sock->relay == NULL) return false;
        return coopnet_send_packet(sock->relay, coop_addr_relay_peer_id(dst), data, len);
    }
    if (!sock->open) {
        return false;
    }
    memset(&sin, 0, sizeof(sin));
    sin.sin_family = AF_INET;
    sin.sin_addr.s_addr = htonl(dst->ipv4_host);
    sin.sin_port = htons(dst->port);
#ifdef _WIN32
    int sent = sendto(COOP_NATIVE_FD(sock), (const char*)data, (int)len, 0,
                      (const struct sockaddr*)&sin, (int)sizeof(sin));
    return sent == (int)len;
#else
    ssize_t sent = sendto(COOP_NATIVE_FD(sock), data, len, 0,
                          (const struct sockaddr*)&sin, sizeof(sin));
    return sent == (ssize_t)len;
#endif
}

int coop_udp_recv_raw(const coop_udp_t* sock, uint8_t* buf, size_t cap,
                      coop_addr_t* out_src) {
    struct sockaddr_in sin;
    coop_socklen_t slen = (coop_socklen_t)sizeof(sin);
    if (sock == NULL || buf == NULL || cap == 0u) {
        return 0;
    }
    if (sock->relay != NULL) {
        uint16_t from_peer = 0u;
        size_t rn = coopnet_poll_packet(sock->relay, &from_peer, buf, cap);
        if (rn > 0u) {
            if (out_src != NULL) {
                *out_src = coop_addr_make_relay(from_peer);
            }
            return (int)rn;
        }
    }
    if (!sock->open) {
        return 0;
    }
    memset(&sin, 0, sizeof(sin));
#ifdef _WIN32
    int n = recvfrom(COOP_NATIVE_FD(sock), (char*)buf, (int)cap, 0,
                     (struct sockaddr*)&sin, &slen);
    if (n <= 0) {
        return 0;
    }
#else
    ssize_t n = recvfrom(COOP_NATIVE_FD(sock), buf, cap, 0,
                         (struct sockaddr*)&sin, &slen);
    if (n <= 0) {
        return 0;
    }
#endif
    if (out_src != NULL) {
        out_src->ipv4_host = ntohl(sin.sin_addr.s_addr);
        out_src->port = ntohs(sin.sin_port);
    }
    return (int)n;
}

void coop_rel_peer_init(coop_rel_peer_t* peer) {
    if (peer == NULL) return;
    memset(peer, 0, sizeof(*peer));
    peer->next_tx_seq = 1u;
}

static bool send_framed(const coop_udp_t* sock, const coop_addr_t* dst,
                        const coop_rel_peer_t* peer, uint8_t msg_type,
                        bool reliable, uint8_t sender_slot, uint16_t seq,
                        const uint8_t* payload, size_t payload_len) {
    uint8_t dgram[COOP_NET_MAX_DGRAM];
    if (payload_len > COOP_NET_MAX_PAYLOAD) return false;
    write_u16_le(dgram + 0, COOP_NET_MAGIC);
    dgram[2] = (uint8_t)((msg_type & 0x7Fu) | (reliable ? COOP_NET_FLAG_REL : 0u));
    dgram[3] = sender_slot;
    write_u16_le(dgram + 4, seq);
    write_u16_le(dgram + 6, peer != NULL ? peer->rx_ack : 0u);
    write_u32_le(dgram + 8, peer != NULL ? peer->rx_ack_bits : 0u);
    if (payload_len > 0u && payload != NULL) {
        memcpy(dgram + COOP_NET_HDR_SIZE, payload, payload_len);
    }
    return coop_udp_send_raw(sock, dst, dgram, COOP_NET_HDR_SIZE + payload_len);
}

bool coop_net_send_unreliable(const coop_udp_t* sock, const coop_addr_t* dst,
                              const coop_rel_peer_t* peer, uint8_t msg_type,
                              uint8_t sender_slot, const uint8_t* payload,
                              size_t payload_len) {
    return send_framed(sock, dst, peer, msg_type, false, sender_slot, 0u,
                       payload, payload_len);
}

bool coop_net_send_reliable(const coop_udp_t* sock, const coop_addr_t* dst,
                            coop_rel_peer_t* peer, uint8_t msg_type,
                            uint8_t sender_slot, const uint8_t* payload,
                            size_t payload_len, uint64_t now_ms) {
    if (peer == NULL || payload_len > COOP_NET_MAX_PAYLOAD) return false;

    uint16_t seq = peer->next_tx_seq++;
    if (peer->next_tx_seq == 0u) peer->next_tx_seq = 1u;

    /* Find free slot or evict oldest slot if window is saturated */
    size_t idx = (size_t)(seq % COOP_NET_REL_WINDOW);
    coop_rel_slot_t* slot = &peer->tx_buf[idx];
    slot->in_use = true;
    slot->msg_type = msg_type & 0x7Fu;
    slot->sender_slot = sender_slot;
    slot->seq = seq;
    slot->payload_len = (uint16_t)payload_len;
    slot->last_sent_ms = now_ms;
    if (payload_len > 0u && payload != NULL) {
        memcpy(slot->payload, payload, payload_len);
    }

    return send_framed(sock, dst, peer, slot->msg_type, true, sender_slot, seq,
                       slot->payload, slot->payload_len);
}

void coop_net_flush_reliable(const coop_udp_t* sock, const coop_addr_t* dst,
                             coop_rel_peer_t* peer, uint64_t now_ms) {
    if (sock == NULL || dst == NULL || peer == NULL) return;
    for (size_t i = 0u; i < COOP_NET_REL_WINDOW; ++i) {
        coop_rel_slot_t* slot = &peer->tx_buf[i];
        if (!slot->in_use) continue;
        if (now_ms >= slot->last_sent_ms + COOP_NET_RESEND_MS) {
            slot->last_sent_ms = now_ms;
            (void)send_framed(sock, dst, peer, slot->msg_type, true,
                              slot->sender_slot, slot->seq,
                              slot->payload, slot->payload_len);
        }
    }
}

bool coop_net_peek_header(const uint8_t* dgram, size_t dgram_len,
                          uint8_t* out_msg_type, uint8_t* out_sender_slot,
                          bool* out_is_reliable) {
    if (dgram == NULL || dgram_len < COOP_NET_HDR_SIZE) return false;
    if (read_u16_le(dgram + 0) != COOP_NET_MAGIC) return false;
    if (out_msg_type != NULL) *out_msg_type = dgram[2] & 0x7Fu;
    if (out_is_reliable != NULL) *out_is_reliable = (dgram[2] & COOP_NET_FLAG_REL) != 0u;
    if (out_sender_slot != NULL) *out_sender_slot = dgram[3];
    return true;
}

static void apply_remote_acks(coop_rel_peer_t* peer, uint16_t ack, uint32_t ack_bits) {
    if (ack == 0u) return;
    for (size_t i = 0u; i < COOP_NET_REL_WINDOW; ++i) {
        coop_rel_slot_t* slot = &peer->tx_buf[i];
        if (!slot->in_use) continue;
        if (slot->seq == ack) {
            slot->in_use = false;
        } else if (seq_more_recent(ack, slot->seq)) {
            uint16_t diff = (uint16_t)(ack - slot->seq);
            if (diff >= 1u && diff <= 32u && (ack_bits & (1u << (diff - 1u))) != 0u) {
                slot->in_use = false;
            }
        }
    }
}

bool coop_net_process_incoming(coop_rel_peer_t* peer,
                               const uint8_t* dgram, size_t dgram_len,
                               uint8_t* out_msg_type, uint8_t* out_sender_slot,
                               bool* out_is_reliable,
                               const uint8_t** out_payload, size_t* out_payload_len) {
    uint8_t msg_type = 0u;
    uint8_t sender_slot = 0u;
    bool is_rel = false;

    if (!coop_net_peek_header(dgram, dgram_len, &msg_type, &sender_slot, &is_rel)) {
        return false;
    }

    uint16_t seq = read_u16_le(dgram + 4);
    uint16_t ack = read_u16_le(dgram + 6);
    uint32_t ack_bits = read_u32_le(dgram + 8);

    if (peer != NULL) {
        apply_remote_acks(peer, ack, ack_bits);

        if (is_rel && seq != 0u) {
            if (!peer->rx_initialized) {
                peer->rx_initialized = true;
                peer->rx_ack = seq;
                peer->rx_ack_bits = 0u;
            } else if (seq == peer->rx_ack) {
                return false; /* duplicate */
            } else if (seq_more_recent(seq, peer->rx_ack)) {
                uint16_t diff = (uint16_t)(seq - peer->rx_ack);
                if (diff <= 32u) {
                    peer->rx_ack_bits = (peer->rx_ack_bits << diff) | (1u << (diff - 1u));
                } else {
                    peer->rx_ack_bits = 0u;
                }
                peer->rx_ack = seq;
            } else {
                uint16_t diff = (uint16_t)(peer->rx_ack - seq);
                if (diff == 0u || diff > 32u) {
                    return false; /* too old */
                }
                uint32_t bit = 1u << (diff - 1u);
                if ((peer->rx_ack_bits & bit) != 0u) {
                    return false; /* duplicate */
                }
                peer->rx_ack_bits |= bit;
            }
        }
    }

    if (out_msg_type != NULL) *out_msg_type = msg_type;
    if (out_sender_slot != NULL) *out_sender_slot = sender_slot;
    if (out_is_reliable != NULL) *out_is_reliable = is_rel;
    if (out_payload != NULL) *out_payload = dgram + COOP_NET_HDR_SIZE;
    if (out_payload_len != NULL) *out_payload_len = dgram_len - COOP_NET_HDR_SIZE;
    return true;
}

/* --- Cross-platform LAN discovery --- */

static const char s_lan_query[] = "R1COOP-LAN?";
static const char s_lan_reply_prefix[] = "R1COOP-LAN!";

void coop_lan_init(coop_lan_t* lan) {
    if (lan == NULL) return;
    memset(lan, 0, sizeof(*lan));
    lan->listener.fd = COOP_INVALID_FD;
    lan->searcher.fd = COOP_INVALID_FD;
}

static void lan_send_probe(coop_lan_t* lan, uint64_t now_ms) {
    coop_addr_t bcast = { 0xFFFFFFFFu, 27889u };
    coop_addr_t loop  = { 0x7F000001u, 27889u };
    lan->last_probe_ms = now_ms;
    (void)coop_udp_send_raw(&lan->searcher, &bcast,
                            (const uint8_t*)s_lan_query, sizeof(s_lan_query));
    (void)coop_udp_send_raw(&lan->searcher, &loop,
                            (const uint8_t*)s_lan_query, sizeof(s_lan_query));
}

void coop_lan_start_search(coop_lan_t* lan, uint64_t now_ms) {
    if (lan == NULL) return;
    coop_udp_close(&lan->searcher);
    lan->host_count = 0u;
    if (coop_udp_open(&lan->searcher, 0u, 0u, true)) {
        lan_send_probe(lan, now_ms);
    }
}

void coop_lan_update(coop_lan_t* lan, bool hosting, uint16_t game_port, uint64_t now_ms) {
    uint8_t buf[64];
    coop_addr_t src;

    if (lan == NULL) return;
    lan->host_game_port = game_port;
    if (hosting && !lan->hosting) {
        (void)coop_udp_open(&lan->listener, 0u, 27889u, true);
    } else if (!hosting && lan->hosting) {
        coop_udp_close(&lan->listener);
    }
    lan->hosting = hosting;

    if (lan->listener.open) {
        for (int i = 0; i < 16; ++i) {
            int n = coop_udp_recv_raw(&lan->listener, buf, sizeof(buf), &src);
            if (n <= 0) break;
            if ((size_t)n == sizeof(s_lan_query) &&
                memcmp(buf, s_lan_query, sizeof(s_lan_query)) == 0) {
                uint8_t reply[sizeof(s_lan_reply_prefix) + 2u];
                memcpy(reply, s_lan_reply_prefix, sizeof(s_lan_reply_prefix));
                write_u16_le(reply + sizeof(s_lan_reply_prefix), game_port);
                (void)coop_udp_send_raw(&lan->listener, &src, reply, sizeof(reply));
            }
        }
    }

    if (lan->searcher.open) {
        for (int i = 0; i < 16; ++i) {
            int n = coop_udp_recv_raw(&lan->searcher, buf, sizeof(buf), &src);
            if (n <= 0) break;
            if ((size_t)n == sizeof(s_lan_reply_prefix) + 2u &&
                memcmp(buf, s_lan_reply_prefix, sizeof(s_lan_reply_prefix)) == 0) {
                uint16_t rport = read_u16_le(buf + sizeof(s_lan_reply_prefix));
                char ip_str[32];
                snprintf(ip_str, sizeof(ip_str), "%u.%u.%u.%u",
                         (unsigned)((src.ipv4_host >> 24) & 0xFFu),
                         (unsigned)((src.ipv4_host >> 16) & 0xFFu),
                         (unsigned)((src.ipv4_host >> 8) & 0xFFu),
                         (unsigned)(src.ipv4_host & 0xFFu));
                size_t idx = 0u;
                while (idx < lan->host_count &&
                       !(strcmp(lan->hosts[idx].address, ip_str) == 0 &&
                         lan->hosts[idx].port == rport)) {
                    ++idx;
                }
                if (idx == COOP_LAN_MAX_HOSTS) continue;
                if (idx == lan->host_count) {
                    ++lan->host_count;
                    snprintf(lan->hosts[idx].address, sizeof(lan->hosts[idx].address), "%s", ip_str);
                    lan->hosts[idx].port = rport;
                }
                lan->hosts[idx].last_seen_ms = now_ms;
            }
        }
        if (now_ms >= lan->last_probe_ms + 1500u) {
            lan_send_probe(lan, now_ms);
            size_t kept = 0u;
            for (size_t i = 0u; i < lan->host_count; ++i) {
                if (now_ms < lan->hosts[i].last_seen_ms + 7500u) {
                    lan->hosts[kept++] = lan->hosts[i];
                }
            }
            lan->host_count = kept;
        }
    }
}

void coop_lan_close(coop_lan_t* lan) {
    if (lan == NULL) return;
    coop_udp_close(&lan->listener);
    coop_udp_close(&lan->searcher);
    lan->hosting = false;
    lan->host_count = 0u;
}
