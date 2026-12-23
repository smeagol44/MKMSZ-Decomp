#include "actors.h"
#include "motion_status.h"
void controller_wait(int ticks);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void action_exit(Actor *);
void func_80052FD8(void);
void fighter_land_knockdown(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))
void action_pushback_process(void)
{
    Actor *a = g_current_controller->actor;
    if (controller_motion_status(a) == MOTION_STATUS_ACTIVE) {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(a, 0x32666, -0x5A3D7, 0x7851, 5, 30);
        fighter_land_knockdown();
    } else {
        actor_set_velocity_from_opponent(g_current_controller, a, 0x73333);
        g_current_controller->args[7] = 10;
        do {
            controller_wait(1);
            func_80052FD8();
        } while (--g_current_controller->args[7]);
    }
    do {
        controller_wait(1);
        func_80052FD8();
        actor_set_velocity_from_opponent(g_current_controller, a, ABS((int)a->velocity_x >> 1));
    } while (ABS((int)a->velocity_x >> 1) > 0x1000);
    func_80052FD8();
    action_exit(a);
}
