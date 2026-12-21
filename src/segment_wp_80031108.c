#include "actors.h"
#include "paired_animation.h"
extern void controller_wait(int ticks);

void animation_play_paired_phase(int delay)
{
    while ((animation_step_pair() & 3) != 2)
        controller_wait((u16)delay);
}
