#include "actors.h"
extern void controller_wait(int), animation_play_phase(u16);
extern byte *animation_select_stream(u16, short);
extern int animation_advance(byte *);
extern void animation_select_second_phase(int);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern int strike_test_contact_by_index(Actor *, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);

void assassin_2_retreating_strike(void)
{
    int i, result = 0x4000;
    Actor *actor = g_current_controller->actor;
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 1);
    actor_set_velocity_from_opponent(g_current_controller, actor, 0x10000);
    i = 0;
    do {
        animation_advance((byte *)actor);
        controller_wait(3);
        i++;
    } while (i < 6);
    animation_advance((byte *)actor);
    for (i = 0; i < 3; i++) {
        controller_wait(1);
        if (result == 0x8000) continue;
        result = strike_test_contact_by_index(actor, 0x12) & 0xFFFF;
    }
    animation_select_second_phase(0x42);
    animation_play_phase(4);
}
