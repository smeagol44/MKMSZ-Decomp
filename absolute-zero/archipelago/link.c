#include "link.h"
#include <SDL3/SDL.h>
#include <byward/files.h>
#include <stdlib.h>

enum { GREETING_TIME = 15000, FIRST_PAUSE = 2000, LONGEST_PAUSE = 60000 };

/* ---- Names of the games, on disk ------------------------------------------- */

static char *cache_path(const Link *l, const char *game, const char *checksum)
{
    char name[2 * AP_NAME + 8];
    size_t n = 0;
    for (; *game && n < 40; ++game) name[n++] = SDL_isalnum(*game) && !(*game & 0x80) ? *game : '-';
    SDL_snprintf(name + n, sizeof name - n, "-%s.json", checksum);
    return l->cache ? join_path(l->cache, name) : NULL;
}

static char *load(void *context, const char *game, const char *checksum, size_t *size)
{
    char *path = cache_path(context, game, checksum), *copy = NULL;
    char *text = path ? SDL_LoadFile(path, size) : NULL;
    if (text && (copy = malloc(*size + 1))) SDL_memcpy(copy, text, *size + 1);
    SDL_free(text);
    SDL_free(path);
    return copy;
}

static void store(void *context, const char *game, const char *checksum, const char *text, size_t size)
{
    const Link *l = context;
    char *path = cache_path(l, game, checksum);
    /* Without it they are only fetched again next time. */
    if (path && (!SDL_CreateDirectory(l->cache) || !replace_file(path, text, size))) SDL_Log("Archipelago: %s", SDL_GetError());
    SDL_free(path);
}

/* ---- The connection -------------------------------------------------------- */

static void go(Link *l, uint64_t now)
{
    client_again(&l->client);
    l->bare = false;
    l->wire = wire_open(&l->address, NULL);
    l->state = l->wire ? LINK_TRYING : LINK_FAILED;
    l->since = now;
    if (!l->wire) SDL_strlcpy(l->error, "There is no memory for a connection.", sizeof l->error);
}

bool link_open(Link *l, const char *server, const ClientLogin *login, const char *cache, bool lasting, uint64_t now)
{
    SDL_zerop(l);
    if (!wire_address(server, AP_PORT, &l->address)) {
        l->state = LINK_FAILED;
        SDL_strlcpy(l->error, "This is no server's address. It looks like archipelago.gg:38281.", sizeof l->error);
        return false;
    }
    SDL_strlcpy(l->server, server, sizeof l->server);
    l->cache = cache ? SDL_strdup(cache) : NULL;
    l->lasting = lasting;
    client_open(&l->client, login);
    l->client.login.context = l;
    l->client.login.load = load;
    l->client.login.store = store;
    go(l, now);
    return true;
}

static void lost(Link *l, uint64_t now, const char *reason)
{
    SDL_strlcpy(l->error, reason, sizeof l->error);
    wire_close(l->wire, 0);
    l->wire = NULL;
    /* A server is known once it let him in. From then on it comes back. */
    if (!l->lasting) {
        l->state = LINK_FAILED;
        return;
    }
    const uint64_t pause = l->tries < 5 ? (uint64_t)FIRST_PAUSE << l->tries : LONGEST_PAUSE;
    ++l->tries;
    l->state = LINK_WAITING;
    l->again = now + pause;
}

void link_retry(Link *l, uint64_t now)
{
    if (l->state != LINK_WAITING && l->state != LINK_FAILED) return;
    if (!*l->server) return;
    l->tries = 0;
    go(l, now);
}

void link_refuse(Link *l, const char *reason)
{
    SDL_strlcpy(l->error, reason, sizeof l->error);
    if (l->wire) wire_close(l->wire, 0);
    l->wire = NULL;
    l->state = LINK_FAILED;
}

void link_poll(Link *l, uint64_t now)
{
    if (l->state == LINK_WAITING && now >= l->again) go(l, now);
    if (!l->wire) return;
    /* First how it stands, so that the last words of a server are heard. */
    const WireState wire = wire_state(l->wire);
    size_t size;
    char *text;
    while ((text = wire_take(l->wire, &size)) != NULL) {
        client_hear(&l->client, text, size);
        free(text);
    }
    if (l->client.state == CLIENT_REFUSED) {
        link_refuse(l, l->client.error);
        return;
    }
    /* What the first try found out holds from then on, in the session's file
     * too, so that a server with TLS is never asked without. */
    if (wire == WIRE_OPEN && l->address.scheme == WIRE_ANY) {
        l->address.scheme = wire_secure(l->wire) ? WIRE_SECURE : WIRE_PLAIN;
        if (link_secure(l) && wire_near(l->address.host)) {
            SDL_memmove(l->server + 6, l->server, sizeof l->server - 6);
            SDL_memcpy(l->server, "wss://", 6);
            l->server[sizeof l->server - 1] = 0;
        }
    }
    if (wire == WIRE_OPEN && l->state == LINK_TRYING) {
        l->state = LINK_JOINING;
        l->since = now;
    }
    if (l->client.state == CLIENT_READY && l->state == LINK_JOINING) {
        l->state = LINK_ON;
        l->tries = 0;
        *l->error = 0;
    }
    while ((text = client_next(&l->client)) != NULL) {
        wire_send(l->wire, text, SDL_strlen(text));
        free(text);
    }
    if (wire == WIRE_CLOSED) {
        char reason[WIRE_ERROR];
        wire_error(l->wire, reason, sizeof reason);
        l->bare = wire_bare(l->wire);
        if (l->bare) SDL_strlcpy(reason, "This server offers no encrypted connection.", sizeof reason);
        lost(l, now, *reason ? reason : "The connection was lost.");
    } else if (l->state == LINK_JOINING && l->client.state == CLIENT_GREETING && now - l->since > GREETING_TIME)
        lost(l, now, "The server doesn't answer like one of Archipelago's.");
}

bool link_secure(const Link *l)
{
    return l->address.scheme == WIRE_SECURE;
}

void link_close(Link *l, unsigned patience)
{
    char *text;
    while (l->wire && (text = client_next(&l->client)) != NULL) {
        wire_send(l->wire, text, SDL_strlen(text));
        free(text);
    }
    if (l->wire) wire_close(l->wire, patience);
    client_close(&l->client);
    SDL_free(l->cache);
    SDL_zerop(l);
}
