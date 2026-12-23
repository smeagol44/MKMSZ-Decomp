#include "action_calls.h"
extern int stage_id;
extern byte input_map_somersault[];
extern void fighter_land_vertical_jump(void);

#define IN_UPDRAFT(c) (*(short *)((byte *)(c) + 0x6D4))

void fighter_fall_to_floor(Actor *actor)
{
    g_current_controller->airborne_ticks = 1;
    do {
        controller_wait(1);
        if (g_current_controller->field68C) ((Process)g_current_controller->field68C)();
        animation_rate_advance();
        if (*(int *)g_current_controller->stream == 0 && stage_id == 1 && IN_UPDRAFT(g_current_controller)) {
            g_current_controller->action = 0x308;
            animation_select_stream(0, 0x1A);
            g_current_controller->stream += 4;
            animation_advance((byte *)g_current_controller->actor);
            g_current_controller->args[4] = 0;
            actor_set_input_map(g_current_controller->actor, (int)input_map_somersault);
            actor_run_airborne_motion(g_current_controller->actor, 13, 13, 13, 2, -1);
            fighter_land_vertical_jump();
            action_exit(g_current_controller->actor);
        }
    } while (actor->y < g_current_controller->floor_y && g_current_controller->airborne_ticks && !g_current_controller->rope_attached);
    g_current_controller->airborne_ticks = 0;
    actor->acceleration_y = 0;
    actor_clear_motion(actor);
    actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : actor->y;
}
