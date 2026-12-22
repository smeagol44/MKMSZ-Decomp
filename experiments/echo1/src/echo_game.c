/* Echo I timing experiment: fake game loop. Original code. */
#include "echo_game.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

int echo_script_events(int32_t tick, EchoScriptEvent out[8])
{
    int n = 0;
    const float fifth = (float)pow(2.0, 7.0 / 12.0);
    const float third = (float)pow(2.0, 3.0 / 12.0);
    if (tick % 6 == 0) out[n++] = (EchoScriptEvent){SND_CLICK, 1.0f, 0};
    if (tick % 30 == 5) out[n++] = (EchoScriptEvent){SND_TONE_A, 1.0f, 0};
    if (tick % 30 == 6) out[n++] = (EchoScriptEvent){SND_TONE_B, 1.0f, 0};   /* overlaps A */
    if (tick % 45 == 20) {                                                  /* three at once */
        out[n++] = (EchoScriptEvent){SND_CLICK, 1.0f, 0};
        out[n++] = (EchoScriptEvent){SND_TONE_A, fifth, 0};
        out[n++] = (EchoScriptEvent){SND_TONE_C, 1.0f, 0};
    }
    if (tick >= 50 && tick <= 53) out[n++] = (EchoScriptEvent){SND_CLICK, 1.0f, 0}; /* rapid */
    if (tick == 100) out[n++] = (EchoScriptEvent){SND_PROBE, 1.0f, 1};      /* 800 Hz */
    if (tick == 170) out[n++] = (EchoScriptEvent){SND_PROBE, third, 1};     /* 951.36 Hz */
    return n;
}

void echo_game_init(EchoGame *g, EchoStrategy strat, int fps)
{
    memset(g, 0, sizeof(*g));
    g->strat = strat;
    g->fps = fps;
    g->frame_ns = 1000000000LL / fps;
    const char *e = getenv("ECHO_TICKS");
    g->total_ticks = (e && atoi(e) > 0) ? atoi(e) : ECHO_DEFAULT_TICKS;
}

int echo_game_done(const EchoGame *g) { return g->tick >= g->total_ticks; }

static void post(EchoGame *g, const EchoCmd *c, int64_t now)
{
    if (g->strat == STRAT_PUSH) {
        if (!echo_ring_push(&g->push_mixer->ring, c)) g->ring_full++;
    } else {
        g->post(g->post_h, c, now);
    }
}

static void anchor_now(EchoGame *g, int64_t now)
{
    EchoCmd c = {0};
    c.type = CMD_ANCHOR;
    c.tick = g->tick;
    /* sim "now" = current tick plus the unsimulated remainder in the accumulator */
    c.simpos = (int64_t)g->tick * ECHO_SPT + g->acc * ECHO_OUT_RATE / 1000000000LL;
    post(g, &c, now);
}

static void run_tick(EchoGame *g, int64_t now, int catchup)
{
    EchoScriptEvent se[8];
    int n = echo_script_events(g->tick, se);
    for (int i = 0; i < n; i++) {
        EchoCmd c = {0};
        c.type = CMD_PLAY;
        c.sound = (uint8_t)se[i].sound;
        c.probe = (uint8_t)se[i].probe;
        c.tick = g->tick;
        c.pitch = se[i].pitch;
        c.id = g->next_id++;
        c.wall_ns = g->base + (int64_t)(g->tick + 1) * ECHO_TICK_NS;  /* tick end */
        post(g, &c, now);
        if (g->nev < ECHO_MAX_EVENTS) {
            EchoEventLog *e = &g->ev[g->nev++];
            e->id = c.id; e->tick = c.tick; e->sound = c.sound; e->segment = g->segment;
            e->pitch = c.pitch; e->probe = c.probe; e->catchup = catchup;
            e->ideal_wall_ns = g->base + (int64_t)(g->tick + 1) * ECHO_TICK_NS;
            e->post_wall_ns = now;
        }
    }
    EchoCmd t = {0};
    t.type = CMD_TICK;
    t.tick = g->tick;
    t.wall_ns = g->base + (int64_t)(g->tick + 1) * ECHO_TICK_NS;
    post(g, &t, now);
    if (g->strat == STRAT_PUSH) {   /* port-style: mix exactly one tick and queue it */
        echo_mixer_render(g->push_mixer, g->push_buf, ECHO_SPT, now);
        g->push(g->push_h, g->push_buf, ECHO_SPT, now);
    }
    g->tick++;
}

int64_t echo_game_frame(EchoGame *g, int64_t now)
{
    g->frames++;
    if (!g->started) {
        g->started = 1;
        g->t0 = g->prev = g->base = now;
        anchor_now(g, now);
        if (g->strat == STRAT_PUSH) {   /* pre-roll two ticks of silence (66.7 ms) */
            memset(g->push_buf, 0, sizeof(g->push_buf));
            g->push(g->push_h, g->push_buf, ECHO_SPT, now);
            g->push(g->push_h, g->push_buf, ECHO_SPT, now);
        }
    }
    int64_t dt = now - g->prev;
    g->prev = now;
    int64_t since = now - g->t0;

    if (g->paused) {
        if (now < g->pause_until) return 0;     /* render continues, sim frozen */
        g->paused = 0;
        g->base += now - (g->pause_until - ECHO_PAUSE_NS);  /* whole pause leaves the timeline */
        g->segment++;
        EchoCmd c = {0};
        c.type = CMD_RESUME;
        c.wall_ns = now;
        post(g, &c, now);
        anchor_now(g, now);
        dt = 0;
    }
    g->acc += dt;
    const int64_t cap = ECHO_MAX_CATCHUP * ECHO_TICK_NS;
    if (g->acc > cap) {                          /* drop time: timeline discontinuity */
        int64_t drop = g->acc - cap;
        g->acc = cap;
        g->base += drop;
        g->dropped_ns += drop;
        g->segment++;
        anchor_now(g, now);
    }
    int ticks_this_frame = 0;
    while (g->acc >= ECHO_TICK_NS && !echo_game_done(g)) {
        g->acc -= ECHO_TICK_NS;
        ticks_this_frame++;
        run_tick(g, now, dt > 3 * g->frame_ns && dt > 3 * ECHO_TICK_NS);
    }

    if (!g->pause_done && since >= ECHO_PAUSE_AT_NS) {
        /* pause after this frame's ticks ran, so acc < T: no tick that ends
         * before the pause is left over for after the resume */
        g->pause_done = 1;
        g->paused = 1;
        g->pause_until = now + ECHO_PAUSE_NS;
        EchoCmd c = {0};
        c.type = CMD_PAUSE;
        c.wall_ns = now;    /* = base + tick*T + acc: where the sim stopped */
        post(g, &c, now);
        return 0;
    }
    if (!g->stall1_done && since >= ECHO_STALL1_AT_NS) { g->stall1_done = 1; return ECHO_STALL1_NS; }
    if (!g->stall2_done && since >= ECHO_STALL2_AT_NS) { g->stall2_done = 1; return ECHO_STALL2_NS; }
    return 0;
}
