#include "action_calls.h"

extern void enemy_approach(void);
extern void enemy_land_with_kick_within_161(void);

void enemy_act_pursue_with_jump(void)
{
    int x;
    int x_2;
    int difference;
    int playerX;
    int playerX_2;
    int distance;

    x = (int) g_current_controller->actor->x >> 8;
    playerX = (int) g_player_controller->actor->x >> 8;
    distance = x - playerX;
    if (distance < 0) {
        distance = playerX - x;
    }
    if (distance >= 0x78) {
        x_2 = (int) g_current_controller->actor->x >> 8;
        playerX_2 = (int) g_player_controller->actor->x >> 8;
        difference = x_2 - playerX_2;
        if (difference >= 0) {
            if (difference >= 0x12D) {
                goto outside;
            }
        } else if ((playerX_2 - x_2) >= 0x12D) {
            goto outside;
        }
    } else {
outside:
        enemy_approach();
    }
    enemy_set_jump_toward();
    g_current_controller->args[4] = (u32) enemy_land_with_kick_within_161;
    enemy_jump_toward();
    enemy_end_action();
}
