#include "actors.h"
extern int controller_is_player(void);
extern void func_8002B640(void);
extern void actor_set_input_map(Actor *, int);
extern byte field_8009F988[];
void player_directional_jump_tick(void)
{
    if (controller_is_player() == 0x4000) {
        Process f = (Process)g_current_controller->field680;
        if (f) f();
    } else {
        func_8002B640();
        if ((int)g_current_controller->actor->velocity_y > 0) {
            int yy = *(short *)&g_current_controller->actor->y;
            int fy = g_current_controller->floor_y;
            if (((fy - yy) < 0 ? (yy - fy) : (fy - yy)) < 20) {
                actor_set_input_map(g_current_controller->actor, (int)field_8009F988);
                g_current_controller->field68C = 0;
            }
        }
    }
}
