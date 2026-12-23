#include "action_calls.h"
#include "restart.h"
#include "moving_record.h"

extern void enemy_start_kind_cameras(void), enemy_apply_kind_traits(void), enemy_reset_reaction_memory(void);
extern int actor_faces_player(void);
extern void enemy_turn_then_end(void), enemy_decide(void), animation_start_primary(short);

#define INDEX (g_current_controller->field69C & 0x7FFF)

/* Entry uses a tagged moving-record index. Both actors must remain live
 * across the wait. The player test is deliberately after the loads. */
void fighter_wait_by_rope(void)
{
    int distance;
    u32 dx, dy;
    enemy_start_kind_cameras();
    enemy_apply_kind_traits();
    enemy_reset_reaction_memory();
    if ((u16)actor_faces_player() == 0x4000) RESUME_WITH_TARGET(enemy_turn_then_end);
    actor_clear_motion(g_current_controller->actor);
    g_current_controller->actor->y = g_current_controller->floor_y < 30000 ?
        g_current_controller->floor_y : g_current_controller->actor->y;
    moving_records[INDEX].flags |= 0x4000;
    animation_start_primary(40);
    animation_advance((byte *)g_current_controller->actor);
    do {
        controller_wait(2);
        moving_records[INDEX].flags |= 0x4000;
        moving_records[INDEX].flags |= INDEX;
        dx = (g_player_controller->actor->x >> 8) - (g_current_controller->actor->x >> 8);
        dy = (g_player_controller->actor->y >> 8) - (g_current_controller->actor->y >> 8);
        /* Low-word products and sum, then a signed threshold. */
        distance = (int)(dx * dx + dy * dy);
        if (!g_player_controller) distance = 100000;
    } while (distance > 0x4000);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(6);
    RESUME_WITH_TARGET(enemy_decide);
}
