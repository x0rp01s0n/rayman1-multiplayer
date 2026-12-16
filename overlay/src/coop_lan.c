#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET coop_lan_fd_t;
typedef int coop_lan_socklen_t;
#define COOP_LAN_INVALID_FD INVALID_SOCKET
#define COOP_LAN_FD_VALID(fd) ((fd) != INVALID_SOCKET)
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int coop_lan_fd_t;
typedef socklen_t coop_lan_socklen_t;
#define COOP_LAN_INVALID_FD (-1)
#define COOP_LAN_FD_VALID(fd) ((fd) >= 0)
#endif

enum { COOP_LAN_MAX_HOSTS = 4 };

static const char coop_lan_query[] = "rayverse-lan?";
static const char coop_lan_reply[] = "rayverse-lan!";
static coop_lan_fd_t coop_lan_listener = COOP_LAN_INVALID_FD;
static coop_lan_fd_t coop_lan_search = COOP_LAN_INVALID_FD;
static bool coop_lan_hosting;
static struct {
    char address[INET_ADDRSTRLEN];
    uint32_t last_seen;
} coop_lan_hosts[COOP_LAN_MAX_HOSTS];
static size_t coop_lan_host_count;
static uint32_t coop_lan_last_probe;

static void coop_lan_close_socket(coop_lan_fd_t* fd) {
    if (COOP_LAN_FD_VALID(*fd)) {
#ifdef _WIN32
        closesocket(*fd);
#else
        close(*fd);
#endif
    }
    *fd = COOP_LAN_INVALID_FD;
}

static coop_lan_fd_t coop_lan_socket(bool listener) {
#ifdef _WIN32
    static bool wsa_ready = false;
    if (!wsa_ready) {
        WSADATA wd;
        if (WSAStartup(MAKEWORD(2, 2), &wd) == 0) wsa_ready = true;
    }
#endif
    coop_lan_fd_t fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (!COOP_LAN_FD_VALID(fd)) return COOP_LAN_INVALID_FD;
    const int one = 1;
    struct sockaddr_in local;
    memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_port = htons(COOP_LAN_PORT);
#ifdef _WIN32
    u_long nb = 1u;
    if (ioctlsocket(fd, FIONBIO, &nb) != 0 ||
        setsockopt(fd, IPPROTO_IP, IP_TTL, (const char*)&one, sizeof(one)) != 0 ||
        (listener ? bind(fd, (const struct sockaddr*)&local, sizeof(local))
                  : setsockopt(fd, SOL_SOCKET, SO_BROADCAST, (const char*)&one, sizeof(one))) != 0) {
        coop_lan_close_socket(&fd);
    }
#else
    if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0 ||
        setsockopt(fd, IPPROTO_IP, IP_TTL, &one, sizeof(one)) < 0 ||
        (listener ? bind(fd, (const struct sockaddr*)&local, sizeof(local))
                  : setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &one, sizeof(one))) < 0) {
        coop_lan_close_socket(&fd);
    }
#endif
    return fd;
}

static void coop_lan_probe(uint32_t now) {
    coop_lan_last_probe = now;
    struct sockaddr_in target;
    memset(&target, 0, sizeof(target));
    target.sin_family = AF_INET;
    target.sin_port = htons(COOP_LAN_PORT);
    target.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    (void)sendto(coop_lan_search, coop_lan_query, (int)sizeof(coop_lan_query), 0,
                 (const struct sockaddr*)&target, sizeof(target));
    target.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    (void)sendto(coop_lan_search, coop_lan_query, (int)sizeof(coop_lan_query), 0,
                 (const struct sockaddr*)&target, sizeof(target));
}

static void lobby_lan_start_search(uint32_t now) {
    coop_lan_close_socket(&coop_lan_search);
    coop_lan_host_count = 0;
    coop_lan_search = coop_lan_socket(false);
    if (COOP_LAN_FD_VALID(coop_lan_search)) coop_lan_probe(now);
}

static void coop_lan_poll_socket(coop_lan_fd_t fd, bool listener, uint32_t now) {
    if (!COOP_LAN_FD_VALID(fd)) return;
    for (unsigned i = 0; i < 16; ++i) {
        struct sockaddr_in source;
        coop_lan_socklen_t address_size = (coop_lan_socklen_t)sizeof(source);
        char data[sizeof(coop_lan_query) + 1];
        int size = (int)recvfrom(fd, data, (int)sizeof(data), 0, (struct sockaddr*)&source, &address_size);
        if (size < 0) break;
        if (size != (int)sizeof(coop_lan_query)) continue;
        if (listener && !memcmp(data, coop_lan_query, sizeof(coop_lan_query))) {
            sendto(fd, coop_lan_reply, (int)sizeof(coop_lan_reply), 0,
                   (const struct sockaddr*)&source, address_size);
        } else if (!listener && source.sin_port == htons(COOP_LAN_PORT) &&
                   !memcmp(data, coop_lan_reply, sizeof(coop_lan_reply))) {
            char address[INET_ADDRSTRLEN];
            if (!inet_ntop(AF_INET, &source.sin_addr, address, sizeof(address))) continue;
            size_t index = 0;
            while (index < coop_lan_host_count && strcmp(coop_lan_hosts[index].address, address)) ++index;
            if (index == COOP_LAN_MAX_HOSTS) continue;
            if (index == coop_lan_host_count) strcpy(coop_lan_hosts[coop_lan_host_count++].address, address);
            coop_lan_hosts[index].last_seen = now;
        }
    }
}

static void lobby_lan_update(bool hosting, uint32_t now) {
    if (hosting && !coop_lan_hosting) coop_lan_listener = coop_lan_socket(true);
    if (!hosting && coop_lan_hosting) coop_lan_close_socket(&coop_lan_listener);
    coop_lan_hosting = hosting;
    coop_lan_poll_socket(coop_lan_listener, true, now);
    coop_lan_poll_socket(coop_lan_search, false, now);
    if (COOP_LAN_FD_VALID(coop_lan_search) && now - coop_lan_last_probe >= 1500u) {
        coop_lan_probe(now);
        size_t kept = 0;
        for (size_t i = 0; i < coop_lan_host_count; ++i) {
            if (now - coop_lan_hosts[i].last_seen < 7500u) coop_lan_hosts[kept++] = coop_lan_hosts[i];
        }
        coop_lan_host_count = kept;
    }
}

static size_t lobby_lan_count(void) {
    return coop_lan_host_count;
}

static const char* lobby_lan_address(size_t index) {
    return index < coop_lan_host_count ? coop_lan_hosts[index].address : NULL;
}

static void lobby_lan_close(void) {
    coop_lan_close_socket(&coop_lan_listener);
    coop_lan_close_socket(&coop_lan_search);
    coop_lan_hosting = false;
    coop_lan_host_count = 0;
}
