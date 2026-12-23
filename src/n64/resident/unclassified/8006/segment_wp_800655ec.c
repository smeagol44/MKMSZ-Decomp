#include "actors.h"

extern void controller_wait(int ticks);
extern Controller *controller_find_masked(u16 type, u16 mask);
extern void controller_exit_current(void);
extern void wess_play_tagged_event_with_params(int, int, int);
extern byte music_track_params[];
extern Controller *boss_controller;

void fire_boss_music_and_target(void)
{
    Controller *c;
    controller_wait(60);
    *(int *)music_track_params = 0x100;
    music_track_params[11] = 1;
    wess_play_tagged_event_with_params(0x22E, 1, (int)music_track_params);
    while (!(c = controller_find_masked(2, 0xFFFF)))
        controller_wait(2);
    boss_controller = c;
    controller_exit_current();
}
