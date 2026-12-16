#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LOBBY_RECENT_LIMIT = 4, LOBBY_FAVORITE_LIMIT = 4, LOBBY_ENDPOINT_SIZE = 256 };

static char lobby_recent[LOBBY_RECENT_LIMIT][LOBBY_ENDPOINT_SIZE];
static char lobby_favorites[LOBBY_FAVORITE_LIMIT][LOBBY_ENDPOINT_SIZE];

static const char lobby_recent_path[] = "coop-recent.txt";
static const char lobby_favorites_path[] = "coop-favorites.txt";

static bool lobby_servers_equal(const char* left, const char* right) {
    while (*left && tolower((unsigned char)*left) == tolower((unsigned char)*right)) {
        ++left;
        ++right;
    }
    return *left == *right;
}

static size_t lobby_servers_index(char entries[][LOBBY_ENDPOINT_SIZE], size_t limit,
                                  const char* address) {
    size_t i = 0;
    while (i < limit && entries[i][0] && !lobby_servers_equal(entries[i], address)) ++i;
    return i;
}

static bool lobby_servers_valid(const char* address) {
    if (!address || !*address) return false;
    size_t size = strcspn(address, "\r\n");
    return size < LOBBY_ENDPOINT_SIZE && !address[size];
}

static void lobby_servers_read(const char* path, char entries[][LOBBY_ENDPOINT_SIZE], size_t limit) {
    memset(entries, 0, limit * sizeof(*entries));
    FILE* file = fopen(path, "r");
    if (!file) return;
    char line[LOBBY_ENDPOINT_SIZE + 2];
    size_t count = 0;
    while (count < limit && fgets(line, sizeof(line), file)) {
        if (!strchr(line, '\n') && !feof(file)) {
            int ch;
            while ((ch = fgetc(file)) != EOF && ch != '\n') {}
            continue;
        }
        line[strcspn(line, "\r\n")] = '\0';
        if (lobby_servers_valid(line) && lobby_servers_index(entries, count, line) == count) {
            strcpy(entries[count++], line);
        }
    }
    fclose(file);
}

static void lobby_servers_write(const char* path, char entries[][LOBBY_ENDPOINT_SIZE], size_t limit) {
    FILE* file = fopen(path, "w");
    if (!file) return;
    for (size_t i = 0; i < limit && entries[i][0]; ++i) fprintf(file, "%s\n", entries[i]);
    fclose(file);
}

static void lobby_servers_load(void) {
    lobby_servers_read(lobby_recent_path, lobby_recent, LOBBY_RECENT_LIMIT);
    lobby_servers_read(lobby_favorites_path, lobby_favorites, LOBBY_FAVORITE_LIMIT);
}

static void lobby_servers_record(const char* address) {
    if (!lobby_servers_valid(address) || !strcmp(lobby_recent[0], address)) return;
    char entry[LOBBY_ENDPOINT_SIZE];
    strcpy(entry, address);
    size_t i = lobby_servers_index(lobby_recent, LOBBY_RECENT_LIMIT, entry);
    if (i == LOBBY_RECENT_LIMIT) --i;
    memmove(lobby_recent + 1, lobby_recent, i * sizeof(*lobby_recent));
    strcpy(lobby_recent[0], entry);
    lobby_servers_write(lobby_recent_path, lobby_recent, LOBBY_RECENT_LIMIT);
}

static bool lobby_servers_is_favorite(const char* address) {
    size_t i = lobby_servers_index(lobby_favorites, LOBBY_FAVORITE_LIMIT, address);
    return i < LOBBY_FAVORITE_LIMIT && lobby_favorites[i][0];
}

static bool lobby_servers_toggle_favorite(const char* address) {
    if (!lobby_servers_valid(address)) return false;
    size_t i = lobby_servers_index(lobby_favorites, LOBBY_FAVORITE_LIMIT, address);
    if (i == LOBBY_FAVORITE_LIMIT) return false;
    if (lobby_favorites[i][0]) {
        memmove(lobby_favorites + i, lobby_favorites + i + 1,
                (LOBBY_FAVORITE_LIMIT - i - 1) * sizeof(*lobby_favorites));
        lobby_favorites[LOBBY_FAVORITE_LIMIT - 1][0] = '\0';
    } else {
        strcpy(lobby_favorites[i], address);
    }
    lobby_servers_write(lobby_favorites_path, lobby_favorites, LOBBY_FAVORITE_LIMIT);
    return true;
}
