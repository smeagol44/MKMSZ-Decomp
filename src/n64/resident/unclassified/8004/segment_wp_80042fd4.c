#include "action_calls.h"
extern void func_80042BCC(void), func_80042C78(void), func_80042DB8(void);
extern int func_8002BA04(int, int);
extern void actor_step_with_partner(int, int);
extern void sfx_play_random_kind_sound(int, int, int, signed char, u16);
extern byte *field_800AF340[];

void func_80042FD4(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c;
    Actor *partner;
    int i;
    action_begin(a);
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->field78);
    gameplay_sfx_wrapper(0x1AE, 0, sfx_pan_from_view());
    animation_select_stream(1, 0);
    animation_advance((byte *)a);
    controller_wait(3);
    animation_advance((byte *)a);
    c = controller_clone_alloc(0x800, func_80042BCC);
    c->field680 = (u32)g_current_controller;
    controller_wait(3);
    actor_step_with_partner(0, 0);
    controller_wait(3);
    for (i = 0; i < 4; i++) {
        actor_step_with_partner(0, 0);
        controller_wait(1);
        if ((func_8002BA04(*(int *)(field_800AF340[g_current_controller->actor->field78] + 0x58), 0) & 0xFFFF) == 0x8000)
            goto hit;
        controller_wait(3);
    }
    partner = g_current_controller->field648;
    g_current_controller->field648 = 0;
    install_action(partner->field4, func_80042DB8);
    goto end;
hit:
    partner = g_current_controller->field648;
    partner->y += 0x3700;
    g_current_controller->field648 = 0;
    install_action(partner->field4, func_80042C78);
end:
    controller_wait(40);
    animation_select_second_phase(0x41);
    animation_play_phase(4);
}
