#include "action_calls.h"
extern void func_80047160(u16, int, int, int, int, int *, int);
extern void texture_release(int);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
void func_8004621C(void)
{
    int texture;
    Controller *c;
    func_80047160(g_current_controller->actor->field78, 12, 108, 20, 90, &texture, 0x4EBD0);
    c = g_current_controller;
    if (c->actor->render & 0x10) {
        c->actor->x -= 0x6400;
        player_set_horizontal_velocity((byte *)c->actor, -0x38000);
    } else {
        c->actor->x += 0x6400;
        player_set_horizontal_velocity((byte *)c->actor, 0x38000);
    }
    g_current_controller->actor->y += 0x3700;
    animation_select_stream(1, 12);
    animation_play_phase(3);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
