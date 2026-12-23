#include "action_calls.h"
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void sfx_play_random_sound(int, int, int, int);
extern void actor_set_velocity_toward_opponent(Controller *, Actor *, int);
extern int strike_test_contact_by_index(Actor *, int);

void func_800492DC(void)
{
    Actor *a = g_current_controller->actor;
    int r = 0x4000;
    int i;
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->field78);
    animation_select_stream(1, 0);
    actor_set_velocity_toward_opponent(g_current_controller, a, 0x40000);
    for (i = 0; i < 20; i++) {
        if (!(i & 7))
            sfx_play_random_sound(0x17F, 3, 0, sfx_pan_from_view());
        animation_advance((byte *)a);
        controller_wait(1);
        if (i >= 5)
            r = (u16)strike_test_contact_by_index(a, 0x10);
        if (r == 0x8000)
            break;
    }
    actor_clear_motion(a);
    if (r == 0x8000) {
        for (i = 0; i < 6; i++) {
            animation_advance((byte *)a);
            controller_wait(2);
        }
    }
    animation_select_second_phase(0x41);
    animation_play_phase(4);
    controller_wait(4);
}
