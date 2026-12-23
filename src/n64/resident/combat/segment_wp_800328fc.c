#include "actors.h"
#include "motion_status.h"
#include "restart.h"
void actor_clear_motion(Actor *a);
void func_80032AF8(Controller *c);
void fighter_fall_and_recover(void);
void fighter_defeat_process(void);
extern void func_80032D28(void);
extern void func_80056A8C(void);
extern void pickup_action(void);
extern void enemy_decide(void);
extern u16 field_800BF308;
extern int field_800EEC1C;

void action_exit(Actor *actor)
{
    if ((controller_motion_status(actor) & 0xFFFF) == MOTION_STATUS_ACTIVE) {
        fighter_fall_and_recover();
    }
    actor_clear_motion(actor);
    func_80032D28();
    field_800BF308 = 0;
    if (g_current_controller == g_player_controller && field_800EEC1C) {
        g_current_controller->request = 0;
        RESUME(pickup_action);
    }
    if (g_current_controller->control_flags & 1) {
        func_80032AF8(g_current_controller);
        g_current_controller->request = 1;
        RESUME(pickup_action);
    } else {
        func_80056A8C();
        if (g_current_controller->health == 0) {
            fighter_defeat_process();
        } else {
            RESUME(enemy_decide);
        }
    }
}
