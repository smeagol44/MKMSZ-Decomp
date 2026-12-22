/* Aurora shell core: a dependency-free fixed-step loop for prototypes.
 *
 * The core owns simulation time, the input queue and the two most recent
 * states. Platform adapters (headless, SDL, an ImGui overlay) only feed it
 * timestamped input and ask it what to draw. It follows the Delta VI and
 * Prism II contracts: 30 ticks per second in integer time, input latched by
 * the tick whose interval contains its timestamp, presentation that blends
 * positions only and never feeds back. Synthetic: no game code or data.
 */
#ifndef AURORA_SHELL_CORE_H
#define AURORA_SHELL_CORE_H

#include <stdint.h>

#define SHELL_TICK_UNITS 1000000000LL   /* ns x 30 per tick */
#define SHELL_MAX_TICKS_PER_FRAME 8
#define SHELL_QUEUE 64

typedef struct { int64_t t_ns; uint8_t button; uint8_t down; } ShellInput;
typedef struct { int32_t x, vx; uint8_t pose; uint8_t held; uint32_t cut; uint32_t tick; } ShellState;
typedef struct { int64_t x_e9; uint8_t pose; uint32_t cut; } ShellDrawn;

typedef struct {
    ShellState prev, cur;
    int64_t ticks;          /* completed ticks */
    int64_t dropped_units;  /* time beyond the per-frame clamp */
    ShellInput queue[SHELL_QUEUE];
    int head, tail;
    uint32_t digest;        /* FNV-1a over every completed state */
    int overflow;
} ShellCore;

void shell_init(ShellCore *c);
/* Inputs must arrive in timestamp order. Returns 0 when the queue is full. */
int shell_push(ShellCore *c, ShellInput in);
/* Run every tick complete by now_ns (at most SHELL_MAX_TICKS_PER_FRAME). */
int shell_advance(ShellCore *c, int64_t now_ns);
/* Blend or not. Reads state only; never changes the core. */
ShellDrawn shell_present(const ShellCore *c, int64_t now_ns, int interpolate);

#endif
