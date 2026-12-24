#ifndef AURORA_SIMULATION_H
#define AURORA_SIMULATION_H

#include <stdbool.h>
#include <stdint.h>

#define SECOND_NS UINT64_C(1000000000)
enum { TICK_HZ = 30, QUEUE_SIZE = 256, STEP = 5 };
enum { LEFTWARD = 1, RIGHTWARD = 2, UPWARD = 4, DOWNWARD = 8, PULSE = 16, WARP = 32 };
enum { RUN_BUTTON = 64, TURN_BUTTON = 128, BLOCK_BUTTON = 256,
       HIGH_PUNCH = 512, LOW_PUNCH = 1024, HIGH_KICK = 2048, LOW_KICK = 4096,
       USE_BUTTON = 8192, RESTART_BUTTON = 16384, INVENTORY_BUTTON = 32768 };
typedef enum { KEYS, PAD, STICK, SOURCES } Source;

typedef struct {
    uint64_t ns;                 /* relative to this session's origin */
    Source source;
    unsigned action;             /* zero clears this source */
    bool down;
} Input;

typedef struct {
    int x, y;
    unsigned held, flashes;
    bool cut;
} State;

typedef struct {
    uint64_t now, tick, late, consumed;
    uint32_t digest;
    State previous, current;
    unsigned held[SOURCES], count;
    Input queue[QUEUE_SIZE];
} Simulation;

typedef struct {
    uint64_t tick;
    double alpha, x, y, time;
    unsigned held, flashes;
    bool cut;
} View;

void sim_init(Simulation *s);
bool sim_input(Simulation *s, Input event);
uint64_t complete_ticks(uint64_t ns);
unsigned latch_inputs(Simulation *s, unsigned *pressed);
bool sim_advance(Simulation *s, uint64_t now);
View sim_view(const Simulation *s, bool interpolate);
#endif
