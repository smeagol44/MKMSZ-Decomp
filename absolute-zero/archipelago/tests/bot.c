/* A player without a window: the application's own session and connection,
 * and in place of the stages the rules of what can be reached. It joins a
 * server, finds whatever it can, waits for what others send, and stops at its
 * goal. tests/multiworld.py runs several beside players of other games.
 *   archipelago_bot SERVER NAME FOLDER [password=X] [stop=N] [quit=N] [drop=N] [fall=N] [pace=MS] [rest=MS] [time=S]
 * stop: leave after so many finds, as if the program was closed, with code 3.
 * quit: the same without a word to anybody or to the disk, code 4.
 * drop: lose the connection after every so many finds. fall: and lose a life.
 * pace: between two finds. rest: to wait for more at the end. time: at most. */
#include "lobby.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

static Lobby lobby;

static const char *option(int argc, char **argv, const char *key)
{
    const size_t n = SDL_strlen(key);
    for (int i = 4; i < argc; ++i)
        if (!SDL_strncmp(argv[i], key, n)) return argv[i] + n;
    return NULL;
}

static unsigned number(int argc, char **argv, const char *key, unsigned other)
{
    const char *text = option(argc, argv, key);
    return text ? (unsigned)SDL_atoi(text) : other;
}

/* The bit of the stage whose end this place is. */
static uint8_t clears(unsigned place)
{
    return (uint8_t)(1u << (world_stage(places[place].stage) - world_stages));
}

/* The next place that can be reached: a pickup, the end of a stage, or
 * PLACES_WITH_CLEARS for the last fight, and -1 for none. */
static int reach(const Lobby *l)
{
    const Progress *run = &l->seat.run;
    const uint32_t keys = run_keys(run, &l->plan);
    /* A stage whose place somebody else emptied is still to be cleared. */
    for (unsigned i = 0; i < PLACES_WITH_CLEARS; ++i)
        if ((!run_has(run, i) || (i >= CLEARS && !(run->cleared & clears(i)))) && run_enters(run, &l->plan, places[i].stage) && !(places[i].needs & ~keys)) return (int)i;
    const uint32_t crystals = KEY(CRYSTAL_JATAAKA) | KEY(CRYSTAL_KIA) | KEY(CRYSTAL_SAREENA);
    const bool strong = !l->plan.powers || run->powers >= l->plan.required_powers;
    return !run->share.won && run_enters(run, &l->plan, 9) && (keys & crystals) == crystals && strong ? PLACES_WITH_CLEARS : -1;
}

static void report(const Lobby *l, const char *end)
{
    const Progress *run = &l->seat.run;
    unsigned found = 0, items = 0, owed = 0;
    for (unsigned i = 0; i < PLACES_WITH_CLEARS; ++i) found += run_has(run, i);
    for (int b = 0; b < BOXES; ++b)
        for (int i = 0; i < SLOTS; ++i) items += run->box[b][i] != NO_ITEM;
    for (int i = 0; i < FIRST_KEY; ++i) owed += run->share.owed[i];
    /* What one item too many or too few would change. */
    printf("%s %s found=%u received=%u keys=%x powers=%u have=%x stages=%x lives=%d sparks=%u consumables=%u traps=%u,%u,%u falls=%u mourned=%u\n", l->seat.name, end, found,
           run->share.received, run->share.keys, run->powers, run->share.have, run->share.stages, run->lives, run->sparks, items + owed, run->share.traps[0],
           run->share.traps[1], run->share.traps[2], run->falls, run->share.mourned);
    fflush(stdout);
}

int main(int argc, char **argv)
{
    if (argc < 4) return 2;
    const char *password = option(argc, argv, "password=");
    const unsigned stop = number(argc, argv, "stop=", 0), quit = number(argc, argv, "quit=", 0), drop = number(argc, argv, "drop=", 0),
                   pace = number(argc, argv, "pace=", 2), fall = number(argc, argv, "fall=", 0), limit = number(argc, argv, "time=", 60);
    unsigned finds = 0, dropped = 0, idle = 0;
    char last[256] = "";
    lobby_open(&lobby, argv[3]);
    lobby_list(&lobby);
    /* A session that is there already goes on as from the menu. */
    int known = -1;
    for (unsigned i = 0; i < lobby.count; ++i)
        if (!SDL_strcmp(lobby.entry[i].name, argv[2])) known = (int)i;
    const Uint64 begin = SDL_GetTicks();
    Uint64 next = 0;
    if (known >= 0) {
        if (!lobby_sit(&lobby, (unsigned)known, begin)) return fprintf(stderr, "%s: the session is damaged\n", argv[2]), 1;
        if (SDL_strcmp(lobby.seat.server, argv[1])) lobby_move(&lobby, argv[1], password ? password : "", begin);
    } else lobby_join(&lobby, argv[1], argv[2], password ? password : "", begin);
    for (;;) {
        const Uint64 now = SDL_GetTicks();
        char text[256];
        lobby_poll(&lobby, NULL, now);
        lobby_state(&lobby, now, text, sizeof text);
        if (SDL_strcmp(text, last) && lobby.link.state != LINK_WAITING) fprintf(stderr, "%s: %s\n", argv[2], text);
        SDL_strlcpy(last, text, sizeof last);
        if (lobby.link.state == LINK_FAILED) return printf("%s refused: %s\n", argv[2], lobby.link.error), 5;
        if (now - begin > limit * 1000) {
            report(&lobby, "stuck");
            return 1;
        }
        if (lobby.seated && now >= next) {
            next = now + pace;
            Progress *run = &lobby.seat.run;
            /* Fight on with what is there, also without the server. */
            const int place = reach(&lobby);
            if (place >= 0) {
                ++finds;
                if (place == PLACES_WITH_CLEARS) run->share.won = true;
                else run_find(run, &lobby.plan, (unsigned)place);
                if (place >= CLEARS && place < PLACES_WITH_CLEARS) run->cleared |= clears((unsigned)place);
                if (fall && finds % fall == 0) ++run->falls;
                run->stage = (int8_t)(place < PLACES_WITH_CLEARS ? places[place].stage : 9);
            }
            if (quit && finds >= quit) {
                report(&lobby, "gone");
                _Exit(4);
            }
            if (stop && finds >= stop) {
                report(&lobby, "left");
                lobby_close(&lobby);
                return 3;
            }
            if (drop && finds >= (dropped + 1) * drop && lobby.link.wire) {
                ++dropped;
                wire_close(lobby.link.wire, 0);
                lobby.link.wire = NULL;
                lobby.link.state = LINK_WAITING;
                lobby.link.again = now + 200;
            }
            /* Done: everything is told, and nothing more comes for a moment. */
            const bool done = seat_won(&lobby.seat) && place < 0 && lobby.link.state == LINK_ON && !lobby.link.client.out_count;
            idle = done ? idle + 1 : 0;
            if (idle * SDL_max(pace, 1) > number(argc, argv, "rest=", 1500)) {
                report(&lobby, "won");
                lobby_close(&lobby);
                return 0;
            }
        }
        SDL_Delay(1);
    }
}
