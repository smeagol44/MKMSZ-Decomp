#include "actors.h"
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
void controller_wait(int ticks);
void animation_step_primary_at_word(u16 words, short index);
void throw_victim_slammed(void)
{
    gameplay_sfx_wrapper(0x23, 0, sfx_pan_from_view());
    animation_step_primary_at_word(5, 0x1E);
    controller_wait(8);
    animation_step_primary_at_word(7, 0x1E);
    for (;;) controller_wait(0x100);
}
