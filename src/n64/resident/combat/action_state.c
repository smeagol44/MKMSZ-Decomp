/* Leaving an action, and the frame count since the last combat event. */
#include "actors.h"
#include "motion_status.h"
#include "restart.h"
#include "action_trigger.h"

void actor_clear_motion(Actor *a);
void actor_release_attachment(Controller *c);
void fighter_fall_and_recover(void);
void fighter_defeat_process(void);
extern void combo_finish(void);
extern void boss_scripted_defeat(void);
extern void pickup_action(void);
extern void enemy_decide(void);
extern u16 special_lock;
extern int gameplay_hold;
extern u32 game_clock;

void action_exit(Actor *actor)
{
    if ((controller_motion_status(actor) & 0xFFFF) == MOTION_STATUS_ACTIVE) {
        fighter_fall_and_recover();
    }
    actor_clear_motion(actor);
    combo_finish();
    special_lock = 0;
    if (g_current_controller == g_player_controller && gameplay_hold) {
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

/* The call at 8003CC28 also supplies a1. This leaf reads only a0. */
u16 combat_frames_since(u16 *timestamp, Actor *unused)
{
    u16 v = *timestamp;
    if (v == 0) return 0x780;
    return game_clock - v;
}
