/* Echo I timing experiment: fake game loop (30 Hz fixed-step simulation,
 * independently paced rendering, scripted stalls and a pause). Original code. */
#ifndef ECHO_GAME_H
#define ECHO_GAME_H

#include "echo_mixer.h"

#define ECHO_TICK_NS       (1000000000LL / ECHO_SIM_HZ)
#define ECHO_DEFAULT_TICKS 210            /* 7 s of simulated time; env ECHO_TICKS overrides */
#define ECHO_MAX_CATCHUP   10             /* ticks per frame before the sim drops time */
#define ECHO_MAX_EVENTS    1024

/* Scripted disturbances, in wall time since start. */
#define ECHO_STALL1_AT_NS  1500000000LL   /* 250 ms render stall: sim catches up */
#define ECHO_STALL1_NS      250000000LL
#define ECHO_STALL2_AT_NS  3000000000LL   /* 600 ms stall: over the catch-up cap, sim drops time */
#define ECHO_STALL2_NS      600000000LL
#define ECHO_PAUSE_AT_NS   4500000000LL   /* 500 ms pause: sim frozen, rendering continues */
#define ECHO_PAUSE_NS       500000000LL

typedef struct {
    int32_t id, tick, sound, segment, catchup;
    float pitch;
    int probe;
    int64_t ideal_wall_ns;  /* when this tick ends on the sim timeline (earliest a
                               real-time sim can know about the event) */
    int64_t post_wall_ns;   /* when the game thread actually posted it */
} EchoEventLog;

typedef struct EchoGame EchoGame;
typedef void (*EchoPostFn)(void *h, const EchoCmd *c, int64_t now_ns);
typedef void (*EchoPushFn)(void *h, const float *frames, int count, int64_t now_ns);

struct EchoGame {
    EchoStrategy strat;
    int fps;
    int64_t frame_ns;
    int started;
    int64_t t0, prev, acc, base;   /* base: wall time of tick 0 on the sim timeline */
    int32_t tick;
    int32_t total_ticks;
    int segment;
    int paused;
    int64_t pause_until;
    int stall1_done, stall2_done, pause_done;
    int64_t dropped_ns;
    int frames;
    EchoPostFn post; void *post_h;
    /* PUSH strategy: the game thread owns a mixer and pushes audio per tick */
    EchoMixer *push_mixer;
    EchoPushFn push; void *push_h;
    float push_buf[ECHO_SPT * ECHO_CHANNELS];
    EchoEventLog ev[ECHO_MAX_EVENTS];
    int nev;
    int32_t next_id;
    int ring_full;
};

void echo_game_init(EchoGame *g, EchoStrategy strat, int fps);
/* Run one rendered frame at wall time `now`. Returns extra nanoseconds the
 * frame should take (a scripted render stall), or 0. */
int64_t echo_game_frame(EchoGame *g, int64_t now);
int echo_game_done(const EchoGame *g);

/* The scripted sound events for one tick. Returns count written to `out`. */
typedef struct { int sound; float pitch; int probe; } EchoScriptEvent;
int echo_script_events(int32_t tick, EchoScriptEvent out[8]);

#endif
