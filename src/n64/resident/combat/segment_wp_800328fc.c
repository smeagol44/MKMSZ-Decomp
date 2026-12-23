#include "actors.h"
#include "motion_status.h"
#include "restart.h"
void actor_clear_motion(Actor *a);
void actor_release_attachment(Controller *c);
void fighter_fall_and_recover(void);
void fighter_defeat_process(void);
extern void combo_finish(void);
extern void boss_scripted_defeat(void);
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
    combo_finish();
    field_800BF308 = 0;
    if (g_current_controller == g_player_controller && field_800EEC1C) {
        g_current_controller->request = 0;
        RESUME(pickup_action);
    }
    if (g_current_controller->control_flags & 1) {
        actor_release_attachment(g_current_controller);
        g_current_controller->request = 1;
        RESUME(pickup_action);
    } else {
        boss_scripted_defeat();
        if (g_current_controller->health == 0) {
            fighter_defeat_process();
        } else {
            RESUME(enemy_decide);
        }
    }
}
