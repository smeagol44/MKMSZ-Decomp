#ifndef AZ_LOBBY_H
#define AZ_LOBBY_H
/* Archipelago as the application sees it: the sessions on disk, the one that
 * is open, its connection, and what goes between the server and the game.
 * Items and places are exchanged here and nowhere else, in the menus as well
 * as during play, and what was exchanged is written down with the inventory
 * in one step. So whatever happens, an item comes exactly once. */
#include "link.h"
#include "seat.h"

typedef struct {
    char folder[SEAT_FOLDER], name[AP_NAME], server[SEAT_SERVER];
    unsigned found;
    int64_t played;
    bool won, damaged;
} SeatEntry;
enum { SEATS_MOST = 60, FEED = 8 };
/* What a message during play says. */
typedef struct {
    char text[128];
    uint64_t at; /* milliseconds */
    bool mine;   /* about the player's own items */
} FeedLine;

typedef struct Lobby {
    char *folder; /* archipelago/ in the application's data folder, or NULL */
    SeatEntry entry[SEATS_MOST]; /* the one played last comes first */
    unsigned count;
    Link link;
    bool seated;  /* `seat` and `plan` are of an open session */
    Seat seat;
    Plan plan;
    FeedLine feed[FEED]; /* a ring */
    unsigned feed_count;
    /* The rest is lobby.c's own. */
    Seat *written;        /* as it stands in the file */
    unsigned heard, news; /* lines of the server and finds in the stage that were told */
    uint64_t death_at;
    bool unsaved;         /* a disk that is full or read-only */
    uint64_t save_again;  /* and then not for every picture */
} Lobby;

void lobby_open(Lobby *l, const char *home);
/* Says goodbye to the server, which takes a moment at most. */
void lobby_close(Lobby *l);
void lobby_list(Lobby *l);
/* A server where the player wasn't yet, or is again. Seated once the state of
 * the link is LINK_ON. False: link.error says why. */
bool lobby_join(Lobby *l, const char *server, const char *name, const char *password, uint64_t now);
/* A session from the list. It goes on at once, with the server or without.
 * False if its file is damaged. */
bool lobby_sit(Lobby *l, unsigned entry, uint64_t now);
/* Another address or password for the open session. */
void lobby_move(Lobby *l, const char *server, const char *password, uint64_t now);
void lobby_leave(Lobby *l);
/* Everything into the file now, if it isn't there. False: it can't be written. */
bool lobby_save(Lobby *l);
/* The file of a session and all that belongs to it. */
bool lobby_delete(Lobby *l, unsigned entry);
void lobby_death_link(Lobby *l, bool on);

/* A stage of the session begins, or is over. */
void lobby_enter(Lobby *l);
void lobby_return(Lobby *l);
/* For every picture. stage: the one in play, after its last step, or NULL. */
void lobby_poll(Lobby *l, Stage *stage, uint64_t now);
/* Whether the last file could be written. */
bool lobby_kept(const Lobby *l);
/* "Online", "The connection was lost. Next try in 8 seconds." */
void lobby_state(const Lobby *l, uint64_t now, char *text, size_t size);
#endif
