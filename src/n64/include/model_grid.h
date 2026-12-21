#ifndef MKMSZ_MODEL_GRID_H
#define MKMSZ_MODEL_GRID_H

#include "actors.h"

/* A 32-bit target word. Zero permits a launch. Temple and Wind can
 * inhibit it with one. A running grid writes the owner's slot address.
 * Enemy sweeps compare that address directly, without checking reuse. */
enum { MODEL_GRID_INHIBIT = 1 };
extern u32 model_grid_gate;
void model_run_fragment_grid(void);

#endif
