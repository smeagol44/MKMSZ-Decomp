#include "action_calls.h"

extern u16 strike_test_contact_by_index(Actor *a, u16 index);
extern void sfx_play_panned(int slot, int arg, int value);
extern void sfx_stop_descriptor(int slot);
extern void wind_decay_player_push(int *v);

/* Resident 8000C450 calls this no-argument Wind action for kind 8. */
void wind_boss_push_attack(void)
{
    Actor *actor = g_current_controller->actor;
    int i;
    int push;
    int result = 0x4000;

    action_begin(actor);
    animation_select_stream(1, 6);
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)actor);
        controller_wait(1);
    }
    animation_select_stream(1, 7);
    for (i = 0; i < 10; i++) {
        animation_advance((byte *)actor);
        controller_wait(1);
    }
    sfx_play_panned(0x76, 0, 0x40);
    animation_select_stream(1, 0xB);
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)actor);
        controller_wait(1);
    }
    if (actor->x < g_player_controller->actor->x)
        push = -0x110000;
    else
        push = 0x110000;
    sfx_play_panned(0x77, 0, 0x40);
    animation_select_stream(1, 0xC);
    g_current_controller->actor->flags |= 0x2000;
    g_current_controller->action = 0x117;
    /* Once a result other than 0x4000 is seen, stop testing for hits.
     * Only 0x8000 also ends the animation loop immediately. */
    for (i = 0; i < 50; i++) {
        if (result == 0x4000)
            result = strike_test_contact_by_index(g_current_controller->actor, 0xC);
        if (result == 0x8000)
            break;
        animation_advance((byte *)actor);
        controller_wait(1);
        wind_decay_player_push(&push);
    }
    sfx_stop_descriptor(0x77);
    sfx_stop_descriptor(0x76);
    g_current_controller->actor->flags &= ~0x2000;
    g_current_controller->action = 0;
    animation_select_stream(1, 7);
    for (i = 0; i < 5; i++) {
        animation_advance((byte *)actor);
        controller_wait(1);
    }
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)actor);
        controller_wait(2);
    }
}
