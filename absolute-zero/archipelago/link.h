#ifndef AZ_LINK_H
#define AZ_LINK_H
/* A Client on a real connection. It waits for nothing: link_poll, called for
 * every picture, moves it on. A connection that was lost comes back by
 * itself, if it is one that lasts. */
#include "client.h"
#include <byward/wire.h>

enum { AP_PORT = 38281 };
typedef enum {
    LINK_OFF,
    LINK_TRYING,  /* on the way to the server */
    LINK_JOINING, /* there, and logging in */
    LINK_ON,
    LINK_WAITING, /* lost, and it tries again soon */
    LINK_FAILED   /* `error` says why. Only the player can go on from here */
} LinkState;
typedef struct {
    Client client;
    LinkState state;
    bool lasting;
    bool bare; /* why it failed: a server without encryption, which the player has to allow with ws:// */
    char server[WIRE_HOST + 32], error[WIRE_ERROR];
    /* The rest is link.c's own. */
    WireAddress address;
    Wire *wire;
    char *cache;          /* folder for the names of the other games */
    unsigned tries;
    uint64_t since, again; /* milliseconds */
} Link;

/* cache: a folder that ends in a separator, or NULL. False if the server's
 * address can't be one. The login's room makes it a session that goes on. */
bool link_open(Link *l, const char *server, const ClientLogin *login, const char *cache, bool lasting, uint64_t now);
void link_poll(Link *l, uint64_t now);
/* Whether others on the way can't read along. Known from LINK_JOINING on. */
bool link_secure(const Link *l);
/* It isn't what the player wants, and trying again won't change that. */
void link_refuse(Link *l, const char *reason);
/* Lost or refused: now, instead of later or never. */
void link_retry(Link *l, uint64_t now);
/* patience: milliseconds for the last messages to leave. */
void link_close(Link *l, unsigned patience);
#endif
