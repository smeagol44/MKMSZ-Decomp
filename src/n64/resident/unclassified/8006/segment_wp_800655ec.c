#include "actors.h"

extern void controller_wait(int ticks);
extern Controller *controller_find_masked(u16 type, u16 mask);
extern void controller_exit_current(void);
extern void wess_play_tagged_event_with_params(int, int, int);
extern byte field_802C1870[];
extern Controller *field_801AE548;

void fire_boss_music_and_target(void)
{
    Controller *c;
    controller_wait(60);
    *(int *)field_802C1870 = 0x100;
    field_802C1870[11] = 1;
    wess_play_tagged_event_with_params(0x22E, 1, (int)field_802C1870);
    while (!(c = controller_find_masked(2, 0xFFFF)))
        controller_wait(2);
    field_801AE548 = c;
    controller_exit_current();
}
