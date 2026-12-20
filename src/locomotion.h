#ifndef MKMSZ_LOCOMOTION_H
#define MKMSZ_LOCOMOTION_H
#include "animation_frames.h"

/* Both tables are indexed by fighter kind. The player dispatch passes
 * the first halfword to the animation timer after consuming the selector. */
typedef struct {
    short period;
    short speed;
} Locomotion;

extern int actor_prepare_forward_step(void);
extern int actor_prepare_backward_step(void);
#endif
