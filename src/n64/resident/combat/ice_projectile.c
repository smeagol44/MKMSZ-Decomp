#include "floor_search.h"
#include "action_calls.h"
#include "restart.h"

extern short field_80111F98;
extern byte *field_80291C10;
extern void special_ice_impact_process(void);
extern int projectile_run_flight(Actor *actor, u16 arg);
extern void projectile_remove_actor_and_exit(Actor *actor);
extern void projectile_velocity_rate_setup(byte *actor, u32 velocity, u16 period);
extern void special_ice_floor_hold(void);

void special_ice_shot_flight(void)
{
    int x, target;
    short floor;
    u32 vx;

    g_current_controller->stream = field_80291C10 + *(u32 *)(field_80291C10 + 0xFD0);
    g_current_controller->field69C = 0x100;
    if (field_80111F98 == 0) {
        projectile_velocity_rate_setup((byte *)g_current_controller->actor, 0x90000, 4);
        g_current_controller->args[4] = 0;
        projectile_run_flight(g_current_controller->actor, 0x13);
    } else {
        projectile_velocity_rate_setup((byte *)g_current_controller->actor, 0x65D2C, 4);
        if (field_80111F98 == 1) {
            vx = g_current_controller->actor->velocity_x;
            if ((int)vx >= 0)
                vx = -vx;
            g_current_controller->actor->velocity_y = vx;
            g_current_controller->args[4] = 0;
            projectile_run_flight(g_current_controller->actor, 0x15);
        } else {
            x = g_current_controller->actor->x >> 8;
            if (g_current_controller->actor->render & 0x10)
                target = x - 290;
            else
                target = x + 290;
            floor = find_floor_by_span(48, target, g_current_controller->actor->y >> 8);
            if (floor != -1) {
                g_current_controller->arg0 = floor;
                controller_clone_alloc(0x15, special_ice_floor_hold);
                animation_advance((byte *)g_current_controller->actor);
                controller_wait(2);
                animation_advance((byte *)g_current_controller->actor);
                controller_wait(2);
                projectile_remove_actor_and_exit(g_current_controller->actor);
            }
            vx = g_current_controller->actor->velocity_x;
            if ((int)vx < 0)
                vx = -vx;
            g_current_controller->actor->velocity_y = vx;
            g_current_controller->args[4] = 0;
            projectile_run_flight(g_current_controller->actor, 0x16);
        }
    }
    RESUME_WITH_TARGET(special_ice_impact_process);
}
