#include "action_calls.h"
extern void enemy_approach(void);
extern void func_80006178(void);

void func_80004E9C(void)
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
    func_80005ABC();
    g_current_controller->args[4] = (u32) func_80006178;
    func_800057E8();
    enemy_end_action();
}
