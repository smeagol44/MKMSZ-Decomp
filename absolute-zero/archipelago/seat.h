#ifndef AZ_SEAT_H
#define AZ_SEAT_H
/* A player's seat in a multiworld: where its server is, what the player's
 * options decided, what lies where, and how far he has come. All of it is one
 * text file, so a session goes on without the server and after the program
 * was closed at any moment. */
#include "choices.h"
#include "client.h"

enum { SEAT_SERVER = 200, SEAT_FOLDER = 80, SEAT_FILE = 65536, SEAT_WHAT = 72 };
typedef struct {
    char server[SEAT_SERVER], name[AP_NAME], password[AP_NAME], room[AP_NAME * 2];
    int team, slot;
    ApRules rules;
    ApItem scout[PLACES_WITH_CLEARS];
    /* In words, for when the server isn't there: "Hookshot" and "Ana". */
    char what[PLACES_WITH_CLEARS][SEAT_WHAT], whose[PLACES_WITH_CLEARS][AP_NAME];
    bool death_link;   /* as the player has it now */
    uint32_t deaths;   /* of his own that were counted for it */
    Progress run;
    int64_t played;    /* seconds since 1970 */
} Seat;

/* From a client that is ready, for the first time. */
void seat_new(Seat *seat, const Client *c, const char *server);
/* What it knows better by now: other names and the address. */
void seat_renew(Seat *seat, const Client *c, const char *server);
void seat_options(const Seat *seat, RunOptions *options);
/* As the rows of a run show them. */
void seat_choices(const Seat *seat, Choices *choices);
size_t seat_write(const Seat *seat, char *text, size_t size);
bool seat_read(Seat *seat, const char *text);
/* One folder for each, by the multiworld and not by its address, which
 * changes when a room is opened again. */
void seat_folder(const Seat *seat, char folder[SEAT_FOLDER]);
#ifdef __cplusplus
extern "C"
#endif
bool seat_won(const Seat *seat);
/* "Potion", "Hookshot for Ana". The number of a power from the news, or 0. */
void seat_found(const Seat *seat, const Plan *plan, unsigned place, unsigned number, char *text, size_t size);
#endif
