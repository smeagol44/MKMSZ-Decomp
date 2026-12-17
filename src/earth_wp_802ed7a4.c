#include "action_calls.h"
extern int actor_bottom_fixed(Actor *);
extern void func_802ED364(void);

#define SIGN(x) ((x) > 0 ? 1 : ((x) < 0 ? -1 : 0))
#define START(value) \
    g_current_controller->arg0 = value; \
    if (g_current_controller->args[4]) \
        ((Controller *)g_current_controller->args[4])->args[5] = 0; \
    g_current_controller->args[5] = (u32)g_current_controller; \
    controller_clone_alloc(0x15, func_802ED364)

void func_802ED7A4(void)
{
    int dx, dy, margin;
    if (g_current_controller->field654 != 0xA6) {
        START(0);
        g_current_controller->field654 = 0xA6;
        g_current_controller->args[4] = (u32)g_current_controller->next;
    }
    dx = player_actor->x - g_current_controller->actor->x;
    dy = (g_current_controller->args[0] << 8) - actor_bottom_fixed(player_actor);
    if (((dx < 0 ? -dx : dx) < 60000) && (u32)(dy + 70000) <= 80000) {
        if (g_player_controller->field6B2) {
            if (actor_bottom_fixed(player_actor) > g_current_controller->actor->y + 0x1400 &&
                ((dx < 0 && actor_right_fixed(player_actor) > g_current_controller->actor->x - 0x2800) ||
                 (dx > 0 && actor_left_fixed(player_actor) < g_current_controller->actor->x + 0x2800))) {
                START(1);
                g_current_controller->args[4] = (u32)g_current_controller->next;
            }
        } else if (((g_player_controller->action == 0x60B) | (g_player_controller->action == 0x107)) ||
                   g_player_controller->action == 0x10D ||
                   (g_player_controller->action == 0x210 && SIGN(dx) != SIGN((int)player_actor->field14))) {
            margin = 0xA00;
            if (g_player_controller->action == 0x210) margin = 0x2800;
            if ((dx < 0 && g_current_controller->actor->x - margin < player_actor->x) ||
                (dx > 0 && player_actor->x < g_current_controller->actor->x + margin))
                goto hit;
        } else if ((dx < 0 && actor_right_fixed(player_actor) > g_current_controller->actor->x - 0x3200) ||
                   (dx > 0 && actor_left_fixed(player_actor) < g_current_controller->actor->x + 0x3200)) {
    hit:
            START(1);
            g_current_controller->args[4] = (u32)g_current_controller->next;
        }
    }
}
