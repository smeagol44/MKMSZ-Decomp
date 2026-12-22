#include "target_access.h"
#include "floor_search.h"
#include "action_calls.h"
extern void func_80053028(int, int, int, int);
extern void func_80064B98(int, int, int, int, int);
extern void func_800556A4(void), animation_seek_before_terminator(void), hit_blood_start(void);
extern int controller_opponent_side(Controller *);
extern FloorSearchRow *field_800C2568;
void func_800594A8(void)
{
    Actor *actor = g_current_controller->actor;
    Controller *other = g_current_controller->field640;
    int y = find_floor_by_span(0x30, actor->x >> 8, actor->y >> 8);
    y = TARGET_AT(u32, field_800C2568, (u32)y * sizeof(FloorSearchRow) + 4) << 8;
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    func_800556A4();
    func_80064B98(13, 3, 0, func_80064FA4(), g_current_controller->field63C->field78);
    func_80064B98(6, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_80053028(0, 0, 0, 0);
    actor->y = y;
    animation_select_stream(0, 0x20);
    animation_seek_before_terminator();
    animation_advance((byte *)actor);
    controller_wait(1);
    do {
        g_current_controller->actor->x = other->actor->x;
        controller_wait(1);
    } while (g_current_controller->field640->action == 0x11A);
    action_exit(actor);
}
