#include "action_calls.h"

typedef struct {
    byte pad[0x5C];
    int field5C;
    byte pad60[8];
    int field68;
} EffView;
extern EffView *field_800AF340[];
extern int strike_test_contact(int, int), actor_left_view(Actor *, int);
extern void func_80047BC8(void), texture_release(int);
extern void actor_list_remove(Actor *, Actor **);
extern Actor *active_actors;

void func_80047D20(void)
{
    u16 r;
    Actor *a = g_current_controller->actor;
    if (a->render & 0x10) a->field14 = -0x60000; else a->field14 = 0x60000;
    animation_rate_init(3);
    while ((r = strike_test_contact(field_800AF340[a->field78]->field5C, 0)) != 0x8000) {
        animation_rate_advance();
        controller_wait(1);
        if (actor_left_view(a, 0x46)) break;
    }
    if (r == 0x8000) func_80047BC8();
    texture_release(a->texture102);
    actor_list_remove(a, &active_actors);
    controller_exit_current();
}
