#include "action_calls.h"
#include "restart.h"

extern int player_is_low(void);
extern void enemy_act_armed_shot_record_4(void), enemy_act_armed_shot_record_1(void);
extern void enemy_act_armed_shot_record_5(void), enemy_act_armed_shot_record_3(void);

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
            RESUME_WITH_TARGET(enemy_act_armed_shot_record_5);
        } else if (rise > 128) {
            RESUME_WITH_TARGET(enemy_act_armed_shot_record_3);
        } else if ((u16)player_is_low() == 0x8000) {
            RESUME_WITH_TARGET(enemy_act_armed_shot_record_1);
        } else {
            RESUME_WITH_TARGET(enemy_act_armed_shot_record_4);
        }
    } else {
        RESUME_WITH_TARGET(enemy_act_armed_shot_record_4);
    }
done:
    enemy_end_action();
}
