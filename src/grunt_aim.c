#include "action_calls.h"
#include "restart.h"

extern int func_800349C0(void);
extern void func_8000C600(void), func_8000C628(void);
extern void func_8000C688(void), func_8000C6B0(void);

void grunt_select_ranged_aim(void)
{
    int player_x = g_player_controller->actor->x;
    int self_x = g_current_controller->actor->x;
    int run = (int)((u32)player_x - self_x) >> 8;
    int rise = (u32)g_player_controller->actor->y - g_current_controller->actor->y;

    /* Round the signed difference before reflecting it. One subpixel
     * to the left has run 1, one to the right has run 0. */
    if (player_x < self_x) run = -run;
    /* Zero or out of range selects the default restart. Excessive
     * slope instead leaves the restart frame alone. */
    if (run && (run < 0 ? -run : run) < 450) {
        rise /= run;
        if (rise < -511 || rise > 511) goto done;
        if (rise < -128) {
            RESUME_WITH_TARGET(func_8000C688);
        } else if (rise > 128) {
            RESUME_WITH_TARGET(func_8000C6B0);
        } else if ((u16)func_800349C0() == 0x8000) {
            RESUME_WITH_TARGET(func_8000C628);
        } else {
            RESUME_WITH_TARGET(func_8000C600);
        }
    } else {
        RESUME_WITH_TARGET(func_8000C600);
    }
done:
    enemy_end_action();
}
