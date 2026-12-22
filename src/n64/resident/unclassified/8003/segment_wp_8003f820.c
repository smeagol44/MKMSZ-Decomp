#include "action_calls.h"
extern void func_8003F228(void), enemy_staged_projectile_impact(void), enemy_staged_projectile_flight(void);
extern int strike_test_contact(int, int);
extern void actor_step_with_partner(int, int);
extern byte *field_800AF340[];

void enemy_launch_ground_projectile(void)
{
    Actor *a = g_current_controller->actor;
    Controller *saved;
    Actor *partner;
    int i;
    action_begin(a);
    animation_select_stream(1, 10);
    animation_advance((byte *)a);
    controller_wait(6);
    animation_advance((byte *)a);
    controller_wait(6);
    animation_advance((byte *)a);
    saved = controller_clone_alloc(0x800, func_8003F228);
    saved->field684 = 0;
    saved->field680 = (u32)g_current_controller;
    controller_wait(2);
    saved = g_current_controller;
    partner = saved->field648;
    g_current_controller = partner->field4;
    animation_select_stream(1, 5);
    g_current_controller = saved;
    for (i = 0; i < 3; i++) {
        actor_step_with_partner(0x6E00, 0);
        controller_wait(2);
    }
    actor_step_with_partner(0x6E00, 0);
    controller_wait(2);
    if ((strike_test_contact(*(int *)(field_800AF340[a->field78] + 0x38), 0) & 0xFFFF) != 0x8000) {
        actor_step_with_partner(0x6E00, 0);
        controller_wait(2);
        if ((strike_test_contact(*(int *)(field_800AF340[a->field78] + 0x38), 0) & 0xFFFF) != 0x8000) {
            g_current_controller->field648 = 0;
            install_action(partner->field4, enemy_staged_projectile_flight);
            controller_wait(60);
            goto end;
        }
    }
    g_current_controller->field648 = 0;
    install_action(partner->field4, enemy_staged_projectile_impact);
    controller_wait(30);
end:
    animation_select_second_phase(0x4B);
    animation_play_phase(6);
}
