#include "action_calls.h"

extern u16 field_802ECD88;
extern int func_80035088(Actor *a, int margin);
extern void func_80047160(int kind, int index, int a2, int w, int h, int *texture, int offset);
extern u16 func_8004CF3C(Actor *a, u16 index);
extern void func_80064C18(int slot, int arg, int value);
extern void texture_release(int id);

/* Both processes latch a hit and can reverse direction once. The collision
 * test stops at 0x8000 even if field_802ECD88 delays the rebound. */
void func_800432E0(void)
{
    int texture;
    int tick, reversed, hit;

    func_80047160(g_current_controller->actor->field78, 2, 0x46, 40, 40, &texture, 0x25454);
    reversed = 0;
    hit = 0x4000;
    if (g_current_controller->args[1] == 0x10) {
        g_current_controller->actor->x -= 0x5C00;
        g_current_controller->actor->field14 = -0x80000;
    } else {
        g_current_controller->actor->x += 0x5C00;
        g_current_controller->actor->field14 = 0x80000;
    }
    g_current_controller->actor->y += g_current_controller->field698;
    animation_select_stream(1, 2);
    tick = 0;
    do {
        if (!(tick & 3))
            func_80064C18(0x204, 0, func_80064FA4());
        if (hit != 0x8000)
            hit = func_8004CF3C(g_current_controller->actor, 0x10);
        if (hit == 0x8000 && ((field_802ECD88 == 1) & (reversed == 0))) {
            g_current_controller->actor->field14 = (int)g_current_controller->actor->field14 >> 2;
            g_current_controller->actor->field14 = -g_current_controller->actor->field14;
            g_current_controller->actor->phase = -0x40000;
            reversed = 1;
            animation_select_second_phase(0x43);
        }
        if (reversed == 1)
            g_current_controller->actor->phase += 0xA000;
        tick++;
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(1);
    } while (!func_80035088(g_current_controller->actor, 180));
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void func_80049668(void)
{
    int texture;
    int tick, reversed, hit;

    func_80064C18(0x12, 0, func_80064FA4());
    func_80047160(g_current_controller->actor->field78, 3, 0x46, 40, 40, &texture, 0x372F8);
    reversed = 0;
    hit = 0x4000;
    if (g_current_controller->args[1] == 0x10) {
        g_current_controller->actor->x -= 0x4600;
        g_current_controller->actor->field14 = -0x60000;
    } else {
        g_current_controller->actor->x += 0x4600;
        g_current_controller->actor->field14 = 0x60000;
    }
    g_current_controller->actor->y -= 0x1000;
    animation_select_stream(1, 3);
    tick = 0;
    do {
        if (hit != 0x8000)
            hit = func_8004CF3C(g_current_controller->actor, 0x11);
        if (hit == 0x8000 && ((field_802ECD88 == 1) & (reversed == 0))) {
            g_current_controller->actor->field14 = (int)g_current_controller->actor->field14 >> 2;
            g_current_controller->actor->field14 = -g_current_controller->actor->field14;
            g_current_controller->actor->phase = -0x40000;
            reversed = 1;
        }
        if (reversed == 1)
            g_current_controller->actor->phase += 0xA000;
        tick++;
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(1);
        if (!(tick & 7))
            func_80064C18(2, 0, func_80064FA4());
    } while (!func_80035088(g_current_controller->actor, 200));
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(texture);
    controller_exit_current();
}
