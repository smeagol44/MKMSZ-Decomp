#include "actors.h"
#include "restart.h"
extern int player_floor_test(void);
extern void func_80005A6C(void), func_80005A94(void);
void func_80005934(void)
{
    int x = g_current_controller->actor->x >> 8, px = g_player_controller->actor->x >> 8;
    int distance = x - px;
    if (distance < 0) distance = px - x;
    if (distance < 181) {
        if (player_floor_test() == 0x8000) {
            RESUME_WITH_TARGET(func_80005A6C);
        } else {
            RESUME_WITH_TARGET(func_80005A94);
        }
    }
}
