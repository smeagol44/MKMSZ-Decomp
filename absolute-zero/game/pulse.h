#ifndef AZ_PULSE_H
#define AZ_PULSE_H
/* The Rumble Pak's rhythm. The original runs it as a process of the game
 * (pad_run_pulses in src/n64/resident/platform/pad_input.c), and only with a
 * pak in the controller. Here the machine always finds none, so that a run is
 * the same with and without vibration, and the host keeps the rhythm. */
#include <stdbool.h>
#include <stdint.h>

/* The arguments of pad_schedule_pulses, in steps of the game. */
typedef struct {
    int16_t priority, duration, on, off;
    uint16_t on_step, off_step;
    int16_t on_interval, off_interval;
} Rhythm;
typedef struct {
    Rhythm rhythm;
    int wait, on_count, off_count;
    bool running, on;
} Pulse;
/* A weaker one doesn't interrupt what runs. */
void pulse_start(Pulse *p, const Rhythm *r);
void pulse_step(Pulse *p);
#endif
