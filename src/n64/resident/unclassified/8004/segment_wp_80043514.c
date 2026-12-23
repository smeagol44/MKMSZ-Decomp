#include "actors.h"

extern void controller_wait(int), animation_play_phase(u16);
extern byte *animation_select_stream(u16, short);
extern int animation_advance(byte *);
extern void animation_select_second_phase(int);
extern signed char sfx_pan_from_view(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern int strike_test_contact_by_index(Actor *, int);
extern void actor_clear_motion(Actor *);
extern void action_begin(Actor *);
extern void actor_set_velocity_toward_opponent(Controller *, Actor *, int);

void func_80043514(void)
{
    Actor *actor = g_current_controller->actor;
    int pass, i, result = 0x4000;
    action_begin(actor);
    pass = 0;
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 0);
    actor->velocity_y = 0xFFFA0000;
    actor->acceleration_y = 0x6000;
    g_current_controller->airborne_ticks = 1;
    actor_set_velocity_toward_opponent(g_current_controller, actor, 0x26000);
    do {
        if (pass < 7) animation_advance((byte *)actor);
        i = 0;
        do {
            controller_wait(1);
            if (pass == 5 && result == 0x4000) {
                gameplay_sfx_wrapper(0x30, 0, sfx_pan_from_view());
                result = strike_test_contact_by_index(g_current_controller->actor, 0xE) & 0xFFFF;
            }
            if (pass == 6 && result == 0x4000)
                result = strike_test_contact_by_index(g_current_controller->actor, 0xF) & 0xFFFF;
            i++;
        } while (i < 2);
        pass++;
    } while (actor->y < g_current_controller->floor_y);
    actor->y = g_current_controller->floor_y;
    g_current_controller->airborne_ticks = 0;
    actor_clear_motion(actor);
    controller_wait(40);
    animation_select_second_phase(0x41);
    animation_play_phase(4);
}
