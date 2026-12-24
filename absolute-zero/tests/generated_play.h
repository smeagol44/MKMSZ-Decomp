#ifndef GENERATED_PLAY_H
#define GENERATED_PLAY_H
#include <stdint.h>

/* Generated play for stages and situations outside the tape: mostly moving
 * towards the exit, with attacks, jumps, blocks, turns, items and pauses. */
static uint16_t generated_pad(unsigned *state, unsigned *left_steps, uint16_t *pad)
{
    if (*left_steps) {
        --*left_steps;
        return *pad;
    }
    *state = *state * 1664525u + 1013904223u;
    unsigned x = *state >> 8;
    *left_steps = 2 + (x & 15) * (1 + (x >> 4 & 3));
    *pad = x & 0x300 ? 0x2004 : x & 0x400 ? 0 : 0x8000; /* right and run, rest, left */
    if (x & 0x800) *pad |= 1u << (x >> 12 & 15);
    if (x & 0x10000) *pad |= 1u << (x >> 17 & 15);
    return *pad;
}

#endif
