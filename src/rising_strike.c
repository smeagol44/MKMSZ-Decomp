#include "action_calls.h"
extern int *field_800AF340[];
extern u16 func_8002BA04(int a, u16 b);
extern void func_800303D8(void);
extern void func_8003DE58(void);
extern void func_8003DEF4(void);
extern void func_80046F74(int kind, int index, int fieldD8, int width, int height, int *texture, int pal_offset);
extern void func_80064C18(int slot, int arg, int value);
extern void texture_release(int id);

void func_8003DB74(void)
{
    int texture;
    Controller *parent = (Controller *)g_current_controller->arg0;
    int i;
    int hit = 0;

    /* The parent passes its controller through arg0 before the clone. */
    g_current_controller->arg0 = g_player_controller->actor->x;
    g_current_controller->records = (struct Pickup *)g_current_controller->actor->y;
    g_current_controller->args[0] = g_player_controller->actor->z - 0x100u;
    func_80046F74(g_current_controller->actor->field78, 0xC, 0x6E, 0x5A, 0x7E, &texture, 0x35EC0);
    g_current_controller->actor->step = 0x7851;
    func_8003DE58();
    func_80064C18(0xEF, 0, func_80064FA4());
    func_8002FE54(1U, 0xC);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    for (i = 0; i < 6; i++) {
        if (((!hit) & (i >= 3)) &&
            func_8002BA04(field_800AF340[g_current_controller->actor->field78][0x12], 0) == 0x8000) {
            hit = 1;
            func_8003DEF4();
            parent->records = (struct Pickup *)1;
            texture_release(texture);
            actor_list_remove(g_current_controller->actor, &active_actors);
            func_80028564();
        }
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(4);
    }
    i = 0;
    if (hit == 0) {
        func_8002FE54(1U, 0xC);
        func_800303D8();
        g_current_controller->actor->y -= 0x1E00u;
        do {
            g_current_controller->actor->step = 0x7851;
            g_current_controller->actor->phase = 0xFFF4B852;
            if (!hit &&
                func_8002BA04(field_800AF340[g_current_controller->actor->field78][0x12], 0) == 0x8000) {
                hit = 1;
                func_8003DEF4();
                parent->records = (struct Pickup *)1;
                texture_release(texture);
                actor_list_remove(g_current_controller->actor, &active_actors);
                func_80028564();
            }
            i++;
            controller_wait(1);
        } while (i < 60);
    }
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    func_80028564();
}
