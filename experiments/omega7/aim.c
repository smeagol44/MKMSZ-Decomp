#include "action_calls.h"
#include "restart.h"

extern void func_8000C600(void), func_8000C628(void), func_8000C688(void), func_8000C6B0(void);
extern int func_800349C0(void);

/* Shift the difference before correcting its sign. dy stays unshifted. */
void func_8000C6D8(void)
{
    Actor *player = g_player_controller->actor;
    Actor *actor = g_current_controller->actor;
    int dx = (int)((u32)player->x - (u32)actor->x) >> 8;
    int dy = (u32)player->y - (u32)actor->y;
    if (player->x < actor->x) dx = -dx;
    if (dx != 0 && (dx >= 0 ? dx < 450 : -dx < 450)) {
        int slope = dy / dx;
        if ((u32)slope + 511 < 1023U) {
            if (slope < -128) {
                RESUME_WITH_TARGET(func_8000C688);
            } else if (slope > 128) {
                RESUME_WITH_TARGET(func_8000C6B0);
            } else if ((u16)func_800349C0() == 0x8000) {
                RESUME_WITH_TARGET(func_8000C628);
            } else {
                RESUME_WITH_TARGET(func_8000C600);
            }
        }
    } else {
        RESUME_WITH_TARGET(func_8000C600);
    }
    func_8000B830();
}
