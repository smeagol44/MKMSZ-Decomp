#include "actors.h"
#include "restart.h"
extern void texture_release(int id);
extern void actor_list_remove(Actor *a, Actor **head);
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern int strike_test_contact(int, int);
extern void animation_rate_init(u16 period);
extern void animation_rate_advance(void);
extern int actor_left_view(Actor *, int);
extern byte *field_800AF340[];
extern void func_800466C0(void);

void func_80046834(void)
{
    u16 r;
    player_set_horizontal_velocity((byte *)g_current_controller->actor,
                                   (g_current_controller->actor->render & 0x10) ? -0x70000 : 0x70000);
    animation_rate_init(2);
    do {
        animation_rate_advance();
        controller_wait(1);
        r = strike_test_contact(*(int *)(field_800AF340[g_current_controller->actor->field78] + 0x68), 0);
        if (r == 0x8000) break;
    } while (!actor_left_view(g_current_controller->actor, 0x50));
    if (r == 0x8000) {
        RESUME(func_800466C0)
    }
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(g_current_controller->actor->texture102);
    controller_exit_current();
}
