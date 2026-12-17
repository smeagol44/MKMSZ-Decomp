#include "action_calls.h"
#include "action_view.h"
extern void func_80047160(u16, int, int, int, int, int *, int), texture_release(int);
extern u16 func_8002BA04(int, u16);
void func_80040224(void)
{
    int texture;
    int i;
    int state;
    func_80047160(g_current_controller->actor->field78, 13, 0x72, 0x8C, 0x78, &texture, 0x57A30);
    state = 0x4000;
    if (g_current_controller->args[1] == 0x10)
        g_current_controller->actor->x -= 0x5000;
    else
        g_current_controller->actor->x += 0x5000;
    func_8002FE54(1, 13);
    func_80031070(4);
    animation_rate_init(3);
    for (i = 0; i < 13; i++) {
        animation_rate_advance();
        controller_wait(1);
        if (state == 0x4000)
            state = func_8002BA04(*(int *)((byte *)field_800AF340[g_current_controller->actor->field78] + 0x3C), 0);
    }
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    func_80028564();
}
