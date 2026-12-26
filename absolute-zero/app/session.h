#ifndef AZ_SESSION_H
#define AZ_SESSION_H
#include <byward/clock.h>

/* The game's own rate. Every session counts these steps, whatever the
 * display does. */
enum { TICK_HZ = 30 };

/* What the player can ask for. controls.c binds keys and pads to them. */
enum { LEFTWARD = 1, RIGHTWARD = 2, UPWARD = 4, DOWNWARD = 8, PULSE = 16, WARP = 32 };
enum { RUN_BUTTON = 64, TURN_BUTTON = 128, BLOCK_BUTTON = 256,
       HIGH_PUNCH = 512, LOW_PUNCH = 1024, HIGH_KICK = 2048, LOW_KICK = 4096,
       USE_BUTTON = 8192, RESTART_BUTTON = 16384, INVENTORY_BUTTON = 32768, SAVE_REPLAY_BUTTON = 65536, QUICK_RESET_BUTTON = 131072 };

/* One run of the game, the practice modes or Night Signal. */
typedef struct {
    Clock clock, second; /* one simulation tick, two timestamp queues */
    uint64_t epoch;  /* completed ticks at the last rate change */
    uint64_t now;    /* time of the last advance */
    uint32_t digest; /* trace of what was simulated */
} Session;

void session_open(Session *s);
/* False if time went backwards. Sets the tick that `now` completes. */
bool session_reach(Session *s, uint64_t now, uint64_t *target);
/* Held and newly pressed actions of the next step. */
unsigned session_input(Session *s, unsigned *pressed);

/* What a frame shows of a session. x, y and what follows belong to the
 * practice modes and Night Signal. */
typedef struct {
    uint64_t tick;
    double alpha;
    bool cut;
    double x, y, time;
    unsigned held, flashes;
} View;
/* The previous step is shown moving into the last one, or only the last. */
View session_view(const Session *s);
#endif
