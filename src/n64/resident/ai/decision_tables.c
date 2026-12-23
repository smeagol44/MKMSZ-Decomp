#include "action_calls.h"
#include "restart.h"

extern void func_80006A84(void), func_80007F0C(void);
extern u16 func_8002BA04(int, u16);
extern int *field_800AF340[];
extern void func_80006B54(void), func_80006D9C(void), func_80045A0C(void);

/* Second member of the process pair at 8009A834. */
void func_8000B34C(void)
{
    if (controller_other_player_action(g_current_controller) == 0x104) {
        RESUME_WITH_TARGET(enemy_block);
    }
    if ((u16)func_8002BA04(field_800AF340[g_current_controller->actor->kind][8], 1) == 0x8000) {
        if (!(g_current_controller->trait_flags & 8)) {
            RESUME_WITH_TARGET(func_80007F0C);
        } else {
            RESUME_WITH_TARGET(enemy_block);
        }
    } else if (!(g_current_controller->trait_flags & 0x40)) {
        RESUME_WITH_TARGET(func_80006A84);
    } else {
        RESUME_WITH_TARGET(enemy_block);
    }
}

/* Keep the four independent checks and the stock loop sense. */
void func_8000C994(void)
{
    int distance;
    func_80045A0C();
    if (g_player_controller->action == 0x61E && difficulty >= 7) {
        animation_select_stream(0, 0);
        animation_rate_init(6);
        do {
            int player = g_player_controller->actor->x;
            int self = g_current_controller->actor->x;
            distance = (u32)player - (u32)self;
            if (distance < 0) distance = (u32)self - (u32)player;
            if ((int)g_player_controller->actor->velocity_x < 0 &&
                ((g_player_controller->actor->x > g_current_controller->actor->x) & (distance > 0x5000)) &&
                distance < 0x7800) {
                RESUME(func_80006D9C);
            }
            if ((int)g_player_controller->actor->velocity_x > 0 &&
                ((g_player_controller->actor->x < g_current_controller->actor->x) & (distance > 0x5000)) &&
                distance < 0x7800) {
                RESUME(func_80006D9C);
            }
            if ((int)g_player_controller->actor->velocity_x < 0 &&
                ((g_player_controller->actor->x > g_current_controller->actor->x) & (distance > 0x2800)) &&
                distance < 0x6400) {
                RESUME(func_80006B54);
            }
            if ((int)g_player_controller->actor->velocity_x > 0 &&
                ((g_player_controller->actor->x < g_current_controller->actor->x) & (distance > 0x2800)) &&
                distance < 0x6400) {
                RESUME(func_80006B54);
            }
            animation_rate_advance();
            controller_wait(1);
        } while (g_player_controller->action != 0x61E);
    }
    enemy_end_action();
}
