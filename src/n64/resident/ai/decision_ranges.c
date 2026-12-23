#include "action_calls.h"
#include "restart.h"
/* Character-indexed process table read at 80008F08 and 800093D8. */
extern Process field_8009A73C[];
extern int decision_store_player_velocity_y(void);
extern void enemy_act_jump_toward(void), enemy_avoid_projectile(void), enemy_jump_over_projectile(void);
extern void enemy_block_while_player_airborne(void), enemy_act_high_kick(void), enemy_act_jump_toward_and_kick(void);

/* Horizontal distance between the current and player actors, in whole units. */
#define PLAYER_WITHIN(n)                                                                      \
    (((g_current_controller->actor->x >> 8) - (g_player_controller->actor->x >> 8)) >= 0      \
         ? ((g_current_controller->actor->x >> 8) - (g_player_controller->actor->x >> 8)) < (n) \
         : ((g_player_controller->actor->x >> 8) - (g_current_controller->actor->x >> 8)) < (n))

void enemy_follow_player_jump(void)
{
    if (decision_store_player_velocity_y() <= 0) {
        if ((*(u32 *)&g_current_controller->trait_flags & 0x08100000) == 0x08100000) {
            Process p = field_8009A73C[g_current_controller->actor->kind];
            if (!p)
                RESUME_WITH_TARGET(enemy_block_while_player_airborne)
            else
                p();
        }
        if (PLAYER_WITHIN(120)) {
            if (g_current_controller->trait_flags & 0x800) RESUME_WITH_TARGET(enemy_block_while_player_airborne);
            RESUME_WITH_TARGET(enemy_act_high_kick);
        }
        if (PLAYER_WITHIN(380)) {
            if (PLAYER_WITHIN(280)) {
                /* The int view only keeps GCC from cross-jumping this call
                 * into the identical fallback below. The original keeps both. */
                ((int (*)(int))controller_wait)(1);
                goto done;
            }
            if (g_current_controller->trait_flags & 0x10) RESUME_WITH_TARGET(enemy_block_while_player_airborne);
            RESUME_WITH_TARGET(enemy_act_jump_attack);
        }
        if (PLAYER_WITHIN(530)) {
            if (g_current_controller->trait_flags & 0x10) RESUME_WITH_TARGET(enemy_block_while_player_airborne);
            RESUME_WITH_TARGET(enemy_act_jump_toward_and_kick);
        }
        {
            Process p = field_8009A73C[g_current_controller->actor->kind];
            if (!p)
                controller_wait(1);
            else
                p();
        }
    }
done:
    g_current_controller->args[6] = g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}

/* Keep the second distance test and its distinct restart path, even
 * though a stationary pair outside the first range also fails the second. */
void enemy_judge_projectile_range(void)
{
    if (PLAYER_WITHIN(289)) {
        RESUME_WITH_TARGET(enemy_avoid_projectile);
    } else if (g_current_controller->actor->kind == 3 || (g_current_controller->trait_flags & 0x10)) {
        RESUME_WITH_TARGET(enemy_avoid_projectile);
    } else if (PLAYER_WITHIN(273)) {
        enemy_act_jump_toward();
    } else {
        RESUME_WITH_TARGET(enemy_jump_over_projectile);
    }
}
