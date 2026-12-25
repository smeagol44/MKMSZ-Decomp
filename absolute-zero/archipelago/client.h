#ifndef AZ_CLIENT_H
#define AZ_CLIENT_H
/* The conversation with an Archipelago server, version 0.6 of its network
 * protocol: what comes in as text goes to client_hear, and what has to go out
 * waits in client_next. It knows no socket, no file and no clock, so a test
 * can play the server. The connection itself is link.h.
 * Everything from the server is somebody else's text. It is cut to length and
 * freed of control characters before anybody sees it, and a message that
 * makes no sense is passed over. */
#include "world.h"
#include "plan.h"
#include <stddef.h>
#include <stdint.h>

#define AP_GAME "Mortal Kombat Mythologies - Sub-Zero"
enum { AP_NAME = 64, AP_TEXT = 240, AP_LINES = 200, AP_FORMAT = 1, AP_PACKAGES = 512 };
/* Ids in the multiworld are one more than the numbers here. */
enum { AP_FIRST_ID = 1 };

typedef struct {
    int64_t item, place;
    int player;     /* of an item that came: who found it; of a scouted one: whose it is */
    unsigned flags; /* 1: opens something, 2: useful, 4: a trap */
} ApItem;
enum { AP_OPENS = 1, AP_USEFUL = 2, AP_TRAP = 4 };

/* What the options of the player's YAML file decided (world.py). */
typedef enum { AP_GOAL_FORTRESS, AP_GOAL_ALL_STAGES } ApGoal;
typedef enum { AP_POWERS_PROGRESSIVE, AP_POWERS_SINGLE, AP_POWERS_EXPERIENCE } ApPowers;
typedef struct {
    char seed[SEED_LENGTH + 1];
    uint8_t order[POWERS];
    int goal, required, powers, difficulty, lives, continues, amnesty;
    bool locked; /* stages open with items */
    bool enemies, keep_health, death_link;
} ApRules;

typedef struct {
    int slot, team;
    char name[AP_NAME], alias[AP_NAME], game[AP_NAME];
    bool group, mine; /* mine: a group that this player belongs to */
} ApPlayer;
typedef enum { HINT_UNSPECIFIED = 0, HINT_NO_PRIORITY = 10, HINT_AVOID = 20, HINT_PRIORITY = 30, HINT_FOUND = 40 } ApHintStatus;
typedef struct {
    int receiver, finder, status;
    int64_t item, place;
    unsigned flags;
    char entrance[AP_NAME];
} ApHint;

typedef enum { LINE_CHAT, LINE_ITEM, LINE_HINT, LINE_ROOM, LINE_ANSWER, LINE_GOAL, LINE_COUNTDOWN } ApLineKind;
typedef struct {
    char text[AP_TEXT];
    ApLineKind kind;
    bool loud; /* also worth a message during play */
} ApLine;

typedef enum {
    CLIENT_GREETING, /* until the server says which room it is */
    CLIENT_JOINING,  /* logging in, and learning names and places */
    CLIENT_READY,
    CLIENT_REFUSED   /* `error` says why, and another try would end the same */
} ClientState;

typedef struct {
    char name[AP_NAME], password[AP_NAME], uuid[40];
    bool death_link;
    /* The room of a session that goes on, or "" for any. */
    char room[AP_NAME * 2];
    /* Names of a game's items and places are kept between connections. `text`
     * of `load` is released with free(). Either may be NULL. */
    void *context;
    char *(*load)(void *context, const char *game, const char *checksum, size_t *size);
    void (*store)(void *context, const char *game, const char *checksum, const char *text, size_t size);
} ClientLogin;

typedef struct ApGame ApGame;
typedef struct {
    ClientLogin login;
    ClientState state;
    char error[160];
    bool wrong_password, wrong_name; /* the reason of a refusal */

    char room[AP_NAME * 2]; /* the name of the multiworld's seed */
    char server[16];        /* its version */
    int team, slot, hint_cost, hint_points, place_count;
    bool can_release, can_collect, has_password;
    ApRules rules;
    ApPlayer *players;
    unsigned player_count;
    ApGame *games;
    unsigned game_count, games_missing;

    uint8_t checked[(PLACES_WITH_CLEARS + 7) / 8]; /* as the server has it */
    uint8_t told[(PLACES_WITH_CLEARS + 7) / 8];    /* and what is on its way there */
    ApItem scout[PLACES_WITH_CLEARS];              /* what lies where */
    bool connected, scouted;
    uint8_t cleared; /* stages, a bit each, as the server's data storage has them */
    int status; /* the last one reported, or the goal if the server has it */

    ApItem *items; /* all that came, in the server's order */
    unsigned item_count, item_room;
    ApHint *hints;
    unsigned hint_count;
    ApLine line[AP_LINES]; /* a ring */
    unsigned line_count;

    unsigned deaths; /* of others, not yet dealt with */
    char death_by[AP_NAME], death_cause[AP_TEXT];
    double death_time;

    char **out; /* waiting to be sent */
    unsigned out_count, out_room;
} Client;

void client_open(Client *c, const ClientLogin *login);
/* The same after the connection was lost. What was said stays. */
void client_again(Client *c);
void client_close(Client *c);
/* A message of the server's. */
void client_hear(Client *c, const char *text, size_t size);
/* The next message for the server, to be released with free(), or NULL. */
char *client_next(Client *c);

/* Report these places, a bit each, as far as the server doesn't know them. */
void client_check(Client *c, const uint8_t *collected);
/* The stages that were really cleared, a bit for each of world_stages. That
 * the server has a stage's place as checked can also come from a !collect. It
 * keeps them for a computer that doesn't know them yet. */
void client_cleared(Client *c, uint8_t stages);
void client_playing(Client *c);
void client_won(Client *c);
bool client_has_won(const Client *c);
/* `now` in seconds since 1970. */
void client_died(Client *c, const char *cause, double now);
void client_death_link(Client *c, bool on);
/* Chat, or a command that begins with an exclamation mark. */
void client_say(Client *c, const char *text);
void client_hint_status(Client *c, unsigned hint, ApHintStatus status);
/* Points that one hint costs, or 0 if they are free. */
int client_hint_price(const Client *c);

#ifdef __cplusplus
extern "C" {
#endif
/* Never NULL, and never without a name. */
const char *client_player(const Client *c, int slot);
const char *client_item(const Client *c, int slot, int64_t item);   /* slot: whose item it is */
const char *client_place(const Client *c, int slot, int64_t place); /* slot: in whose world */
#ifdef __cplusplus
}
#endif
/* The reward for one of this game's item ids, or -1. */
int client_reward(int64_t item);
/* UTF-8 without control characters, cut between two letters. */
void client_clean(char *to, size_t size, const char *from);
#endif
