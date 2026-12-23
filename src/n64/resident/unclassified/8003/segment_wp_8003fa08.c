#include "action_calls.h"
extern void enemy_ground_projectile_partner(void), enemy_staged_projectile_impact(void), enemy_staged_projectile_flight(void);
extern int strike_query(int, int);
extern void actor_step_with_partner(int, int);
extern byte *strike_lists_by_kind[];

void enemy_launch_raised_projectile(void)
{
    Actor *a = g_current_controller->actor;
    Controller *saved;
    Actor *partner;
    int i;
    action_begin(a);
    animation_select_stream(1, 9);
    animation_advance((byte *)a);
    controller_wait(2);
    animation_advance((byte *)a);
    controller_wait(2);
    animation_advance((byte *)a);
    controller_wait(2);
    animation_advance((byte *)a);
    saved = controller_clone_alloc(0x800, enemy_ground_projectile_partner);
    saved->field684 = (Controller *)1;
    saved->field680 = (u32)g_current_controller;
    controller_wait(2);
    saved = g_current_controller;
    partner = saved->attachment;
    g_current_controller = partner->owner;
    animation_select_stream(1, 5);
    g_current_controller = saved;
    for (i = 0; i < 3; i++) {
        actor_step_with_partner(0x2300, 0x2800);
        controller_wait(1);
    }
    actor_step_with_partner(0x2300, 0x2800);
    controller_wait(1);
    if ((strike_query(*(int *)(strike_lists_by_kind[a->kind] + 0x34), 0) & 0xFFFF) != 0x8000) {
        actor_step_with_partner(0x2300, 0x2800);
        controller_wait(1);
        if ((strike_query(*(int *)(strike_lists_by_kind[a->kind] + 0x34), 0) & 0xFFFF) != 0x8000) {
            g_current_controller->attachment = 0;
            install_action(partner->owner, enemy_staged_projectile_flight);
            controller_wait(50);
            goto end;
        }
    }
    g_current_controller->attachment = 0;
    install_action(partner->owner, enemy_staged_projectile_impact);
    controller_wait(20);
end:
    animation_select_second_phase(0x4A);
    animation_play_phase(6);
}
