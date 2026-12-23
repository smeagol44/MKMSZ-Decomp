#include "actors.h"
#include "restart.h"
extern int player_floor_test(void);
extern void enemy_act_somersault_punch(void), enemy_act_somersault_kick(void);
void enemy_land_with_follow_up(void)
{
    int x = g_current_controller->actor->x >> 8, px = g_player_controller->actor->x >> 8;
    int distance = x - px;
    if (distance < 0) distance = px - x;
    if (distance < 181) {
        if (player_floor_test() == 0x8000) {
            RESUME_WITH_TARGET(enemy_act_somersault_punch);
        } else {
            RESUME_WITH_TARGET(enemy_act_somersault_kick);
        }
    }
}
