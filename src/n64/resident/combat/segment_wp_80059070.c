#include "target_access.h"
#include "floor_search.h"
#include "action_calls.h"
extern void reaction_preamble(int, int, int, int), fighter_fall_and_recover(void);
extern FloorSearchRow *scene_floors;

void reaction_lifted_and_shaken(void)
{
    Actor *actor = g_current_controller->actor;
    int y = find_floor_by_span(0x30, actor->x >> 8, actor->y >> 8);
    int n, i, v;
    y = TARGET_AT(u32, scene_floors, (u32)y * sizeof(FloorSearchRow) + 4) << 8;
    n = 0;
    sfx_play_kind_sound(9, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, 0, 1, 0);
    g_current_controller->action = 0x61E;
    animation_select_stream(0, 0x31);
    animation_rate_init(2);
    y -= 0xD200;
    actor->velocity_y = -0x70000;
    actor->acceleration_y = 0x1800;
    g_current_controller->airborne_ticks = 1;
    do {
        n++;
        animation_rate_advance();
        controller_wait(1);
    } while (actor->y > y);
    actor_clear_motion(actor);
    v = 0x2000;
    for (i = 0; i < 0x3A - n; i++) {
        if (!(i & 7))
            v = -v;
        actor->velocity_y = v;
        animation_rate_advance();
        controller_wait(1);
    }
    g_current_controller->airborne_ticks = 0;
    g_current_controller->action = 0;
    fighter_fall_and_recover();
}
