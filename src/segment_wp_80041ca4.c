#include "action_calls.h"
extern void func_80047160(u16, int, int, int, int, int *, int);
extern void texture_release(int);
extern void actor_prioritize_current_draw(void);
extern int func_8004CF3C(Actor *, int);
extern int func_80035088(Actor *, int);
extern void func_80064D08(int, int, int, signed char);

void func_80041CA4(void)
{
    int texture;
    int i;
    int result = 0x4000;
    int dx;
    func_80047160(g_current_controller->actor->field78, 1, 70, 30, 30, &texture, 0x33EDC);
    actor_prioritize_current_draw();
    if (g_current_controller->args[1] == 0x10) {
        g_current_controller->actor->x -= 0x5C00;
        dx = 0x8000;
        g_current_controller->actor->field14 = -0xA0000;
    } else {
        g_current_controller->actor->x += 0x5C00;
        dx = -0x8000;
        g_current_controller->actor->field14 = 0xA0000;
    }
    animation_select_stream(1, 1);
    i = 0;
    do {
        if (result == 0x4000)
            result = func_8004CF3C(g_current_controller->actor, 0x11) & 0xFFFF;
        animation_advance((byte *)g_current_controller->actor);
        i++;
        controller_wait(1);
        g_current_controller->actor->field14 += dx;
        if (!(i & 7))
            func_80064D08(0x182, 3, 0, func_80064FA4());
    } while (!func_80035088(g_current_controller->actor, 0x8C));
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
