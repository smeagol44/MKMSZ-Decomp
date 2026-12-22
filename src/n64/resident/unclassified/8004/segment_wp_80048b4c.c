#include "action_calls.h"
extern void actor_set_velocity_toward_opponent(Controller *, Actor *, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern int shinnok_turn_to_player(int, int);
extern void shinnok_hover_step(int, int, int);

void shinnok_adjust_distance(int arg0, int arg1)
{
    Actor *actor = g_current_controller->actor;
    int d, diff;
    diff = actor->x - g_player_controller->actor->x;
    if (diff < 0)
        diff = g_player_controller->actor->x - actor->x;
    d = diff >> 8;
    if (d >= 0x155) {
        animation_select_stream(0, 1);
        actor_set_velocity_toward_opponent(g_current_controller, actor, 0x18000);
        do {
            animation_advance((byte *)actor);
            if ((shinnok_turn_to_player(arg0, arg1) & 0xFFFF) == 0x8000)
                break;
            shinnok_hover_step(arg0, arg1, 2);
            diff = actor->x - g_player_controller->actor->x;
            if (diff < 0)
                diff = g_player_controller->actor->x - actor->x;
            d = diff >> 8;
        } while (d >= 0x105);
    } else if (d < 0xFA) {
        animation_select_stream(0, 2);
        actor_set_velocity_from_opponent(g_current_controller, actor, 0x18000);
        do {
            animation_advance((byte *)actor);
            if ((shinnok_turn_to_player(arg0, arg1) & 0xFFFF) == 0x8000)
                break;
            shinnok_hover_step(arg0, arg1, 2);
            diff = actor->x - g_player_controller->actor->x;
            if (diff < 0)
                diff = g_player_controller->actor->x - actor->x;
            d = diff >> 8;
        } while (d < 0x190);
    }
    actor_clear_motion(actor);
    animation_select_stream(0, 0);
}
