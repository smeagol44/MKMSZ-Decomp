#include "action_calls.h"
extern int actor_bottom_fixed(Actor *);
extern void func_802ED364(void);

enum { MONK_FLIGHT_HEALTH = 0xA6 };

#define SIGN(x) ((x) > 0 ? 1 : ((x) < 0 ? -1 : 0))
/* Clear the link in the previous child before passing the current controller
 * to its successor. Callers read next even when the clone result is ignored. */
#define START_REACTION(value) \
    g_current_controller->arg0 = value; \
    if (g_current_controller->args[4]) \
        ((Controller *)g_current_controller->args[4])->args[5] = 0; \
    g_current_controller->args[5] = (u32)g_current_controller; \
    controller_clone_alloc(0x15, func_802ED364)

void earth_check_flying_monk_contact(void)
{
    int player_dx, bottom_gap, x_margin;
    if (g_current_controller->field654 != MONK_FLIGHT_HEALTH) {
        START_REACTION(0);
        g_current_controller->field654 = MONK_FLIGHT_HEALTH;
        g_current_controller->args[4] = (u32)g_current_controller->next;
    }
    player_dx = player_actor->x - g_current_controller->actor->x;
    bottom_gap = (g_current_controller->args[0] << 8) - actor_bottom_fixed(player_actor);
    if (((player_dx < 0 ? -player_dx : player_dx) < 60000) && (u32)(bottom_gap + 70000) <= 80000) {
        if (g_player_controller->field6B2) {
            if (actor_bottom_fixed(player_actor) > g_current_controller->actor->y + 0x1400 &&
                ((player_dx < 0 && actor_right_fixed(player_actor) > g_current_controller->actor->x - 0x2800) ||
                 (player_dx > 0 && actor_left_fixed(player_actor) < g_current_controller->actor->x + 0x2800))) {
                START_REACTION(1);
                g_current_controller->args[4] = (u32)g_current_controller->next;
            }
        } else if (((g_player_controller->action == 0x60B) | (g_player_controller->action == 0x107)) ||
                   g_player_controller->action == 0x10D ||
                   (g_player_controller->action == 0x210 && SIGN(player_dx) != SIGN((int)player_actor->field14))) {
            x_margin = 0xA00;
            if (g_player_controller->action == 0x210) x_margin = 0x2800;
            if ((player_dx < 0 && g_current_controller->actor->x - x_margin < player_actor->x) ||
                (player_dx > 0 && player_actor->x < g_current_controller->actor->x + x_margin))
                goto hit;
        } else if ((player_dx < 0 && actor_right_fixed(player_actor) > g_current_controller->actor->x - 0x3200) ||
                   (player_dx > 0 && actor_left_fixed(player_actor) < g_current_controller->actor->x + 0x3200)) {
    hit:
            START_REACTION(1);
            g_current_controller->args[4] = (u32)g_current_controller->next;
        }
    }
}
