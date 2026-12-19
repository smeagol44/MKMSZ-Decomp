/* Trial only. The player read precedes the null test. See README.md. */
#include "action_calls.h"
#include "restart.h"
extern void func_80003B54(void);
extern void func_80007C48(void);
extern void func_80008408(void);
extern void func_80008B00(void);
extern void func_8000B8A0(void);
extern void func_80030484(short index);
extern int func_800343E8(void);
#include "moving_record.h"

void func_80003700(void)
{
    Actor *initial, *actor, *player;
    int y, index, distance;
    u32 dx, dy;

    func_8000B8A0();
    func_80008B00();
    func_80008408();
    if ((func_800343E8() & 0xFFFF) == 0x4000) {
        RESUME_WITH_TARGET(func_80007C48);
    }
    actor_clear_motion(g_current_controller->actor);
    y = g_current_controller->floor_y;
    initial = g_current_controller->actor;
    if (y >= 30000)
        y = initial->y;
    __asm__ volatile("" ::: "memory");
    initial->y = y;
    field_80111FF0[g_current_controller->field69C & 0x7FFF].f14 |= 0x4000;
    func_80030484(0x28);
    animation_advance((byte *)g_current_controller->actor);
    do {
        controller_wait(2);
        field_80111FF0[g_current_controller->field69C & 0x7FFF].f14 |= 0x4000;
        index = g_current_controller->field69C & 0x7FFF;
        field_80111FF0[index].f14 |= index;
        player = *(Actor *volatile *)((u32)g_player_controller + 0x6E0);
        actor = g_current_controller->actor;
        dx = ((int)player->x >> 8) - ((int)actor->x >> 8);
        dy = ((int)player->y >> 8) - ((int)actor->y >> 8);
        distance = dx * dx + dy * dy;
        if (g_player_controller == 0)
            distance = 100000;
    } while (distance > 0x4000);
    animation_advance((byte *)actor);
    controller_wait(6);
    RESUME_WITH_TARGET(func_80003B54);
}
