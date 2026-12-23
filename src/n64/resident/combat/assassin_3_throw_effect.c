#include "action_calls.h"

extern void assassin_3_thrown_effect_partner(void);
extern void assassin_3_thrown_effect_impact(void);
extern void assassin_3_thrown_effect_flight(void);
extern int strike_query(int, int);
extern void actor_step_with_partner(int, int);
extern void sfx_play_random_kind_sound(int, int, int, signed char, u16);
extern byte *strike_lists_by_kind[];

void assassin_3_throw_effect(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c;
    Actor *partner;
    int i;
    action_begin(a);
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    gameplay_sfx_wrapper(0x1AE, 0, sfx_pan_from_view());
    animation_select_stream(1, 0);
    animation_advance((byte *)a);
    controller_wait(3);
    animation_advance((byte *)a);
    c = controller_clone_alloc(0x800, assassin_3_thrown_effect_partner);
    c->field680 = (u32)g_current_controller;
    controller_wait(3);
    actor_step_with_partner(0, 0);
    controller_wait(3);
    for (i = 0; i < 4; i++) {
        actor_step_with_partner(0, 0);
        controller_wait(1);
        if ((strike_query(*(int *)(strike_lists_by_kind[g_current_controller->actor->kind] + 0x58), 0) & 0xFFFF) == 0x8000)
            goto hit;
        controller_wait(3);
    }
    partner = g_current_controller->attachment;
    g_current_controller->attachment = 0;
    install_action(partner->owner, assassin_3_thrown_effect_flight);
    goto end;
hit:
    partner = g_current_controller->attachment;
    partner->y += 0x3700;
    g_current_controller->attachment = 0;
    install_action(partner->owner, assassin_3_thrown_effect_impact);
end:
    controller_wait(40);
    animation_select_second_phase(0x41);
    animation_play_phase(4);
}
