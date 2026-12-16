#include "action_calls.h"
extern int func_80015F80(int);
extern int palette_acquire(byte *, short, short);
extern int texture_acquire(short, short);
extern void texture_release(int);
extern byte *field_8010BCF0;
extern void func_800625BC(void);

void func_800625DC(void)
{
    register u32 offset __asm__("$4") = 0x8738;
    int palette = palette_acquire(field_8010BCF0 + offset, 0x100, 0);
    int texture = texture_acquire(0x14, 0x14);
    byte *base;
    if (texture < 0) func_80028564();
    base = field_8010BCF0;
    actor_from_selector((u32 *)(base + 0x20), 0, base, 1);
    g_current_controller->actor->texture_copy = texture;
    g_current_controller->actor->x = g_current_controller->arg0;
    g_current_controller->actor->y = (int)g_current_controller->records;
    g_current_controller->actor->z = g_current_controller->args[0];
    g_current_controller->floor_y = g_player_controller->floor_y + ((func_80015F80(20) << 8) - 0xA00);
    g_current_controller->actor->fieldDC = 0;
    g_current_controller->actor->render = 0x1040;
    g_current_controller->actor->flags = 2;
    g_current_controller->actor->fieldD8 = 0;
    g_current_controller->actor->palette = palette - 0x80;
    g_current_controller->actor->step = 0x7851;
    g_current_controller->actor->flags |= 0x2000;
    g_current_controller->actor->base = base;
    actor_list_insert(g_current_controller->actor, &active_actors);
    func_8002FE54(0, 8);
    g_current_controller->args[4] = (u32)func_800625BC;
    func_800321D0(g_current_controller->actor, g_current_controller->args[2], g_current_controller->args[1], 0x7851, 4, -1);
    func_8002FE54(0, 10);
    func_80031070(4);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    func_80028564();
}
