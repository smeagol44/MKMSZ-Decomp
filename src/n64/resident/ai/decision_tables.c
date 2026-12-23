#include "action_calls.h"
#include "restart.h"

extern void enemy_act_roundhouse(void), enemy_react_with_guard(void);
extern u16 strike_query(int, u16);
extern int *strike_lists_by_kind[];
extern void enemy_act_uppercut(void), enemy_act_sweep(void), quan_chi_burst_attack(void);

/* Second member of the process pair at 8009A834. */
void enemy_counter_by_action(void)
{
    if (controller_other_player_action(g_current_controller) == 0x104) {
        RESUME_WITH_TARGET(enemy_block);
    }
    if ((u16)strike_query(strike_lists_by_kind[g_current_controller->actor->kind][8], 1) == 0x8000) {
        if (!(g_current_controller->trait_flags & 8)) {
            RESUME_WITH_TARGET(enemy_react_with_guard);
        } else {
            RESUME_WITH_TARGET(enemy_block);
        }
    } else if (!(g_current_controller->trait_flags & 0x40)) {
        RESUME_WITH_TARGET(enemy_act_roundhouse);
    } else {
        RESUME_WITH_TARGET(enemy_block);
    }
}

/* Keep the four independent checks and the stock loop sense. */
void enemy_act_quan_chi_burst(void)
{
    int distance;
    quan_chi_burst_attack();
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
                RESUME(enemy_act_sweep);
            }
            if ((int)g_player_controller->actor->velocity_x > 0 &&
                ((g_player_controller->actor->x < g_current_controller->actor->x) & (distance > 0x5000)) &&
                distance < 0x7800) {
                RESUME(enemy_act_sweep);
            }
            if ((int)g_player_controller->actor->velocity_x < 0 &&
                ((g_player_controller->actor->x > g_current_controller->actor->x) & (distance > 0x2800)) &&
                distance < 0x6400) {
                RESUME(enemy_act_uppercut);
            }
            if ((int)g_player_controller->actor->velocity_x > 0 &&
                ((g_player_controller->actor->x < g_current_controller->actor->x) & (distance > 0x2800)) &&
                distance < 0x6400) {
                RESUME(enemy_act_uppercut);
            }
            animation_rate_advance();
            controller_wait(1);
        } while (g_player_controller->action != 0x61E);
    }
    enemy_end_action();
}
