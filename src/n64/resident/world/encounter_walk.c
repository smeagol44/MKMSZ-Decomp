#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"

extern int boss_min_x;
extern Controller *prison_bridge_boss;
extern Actor *encounter_actor;
extern int boss_max_x;
extern byte *prison_bridge_boss_file;
extern int actor_faces_player(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_fixed_x(int x);
extern void scene_select_pose_stream(byte *base, int index);
/* At 8006E060 there is no argument setup. 8006E15C replaces a0 at
 * 8006E160 without reading it. */
extern void call_8006E15C_no_args(void);
extern void prison_bridge_boss_run(void);

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define DISTANCE() ABS(player_actor->x - encounter_actor->x)
#define CAN_RESTART() (ABS(distance) < 0x168F8 && g_player_controller->airborne_ticks && \
    (((int)player_actor->velocity_x > 0 && (encounter_actor->render & 0x10)) || \
     ((int)player_actor->velocity_x < 0 && !(encounter_actor->render & 0x10))) && \
    random_permille((1000 - (short)prison_bridge_boss->health * 10) >> 1) == 0x8000)

void prison_bridge_boss_approach(void)
{
    byte unused[0x10]; /* Reserved between argument area and saved registers. */
    int distance, step;
    register int previous __asm__("$17");
    int frame;
    /* 8006DE5C and 8006DE78 can test s1 before the first frame step. */
    __asm__("" : "=r"(previous));
    frame = previous;

    step = prison_bridge_boss->arg0;
    distance = DISTANCE();
    if (CAN_RESTART())
        goto restart;
    if (distance > 0xF0A5) {
        g_current_controller->action = 0x305;
        prison_bridge_boss_pose->frame = 0;
        scene_select_pose_stream(prison_bridge_boss_file, 2);
        while ((distance > 0x7DE4 ||
                ((g_player_controller->action != 0x210) & (g_player_controller->action != 0x215))) &&
               (DISTANCE() > 0xF0A5 || frame != 37) &&
               (actor_faces_player() & 0xFFFF) == 0x8000) {
            if ((frame == 17) | (frame == 33)) {
                sfx_play_panned(0x208, 0, sfx_pan_at_fixed_x(encounter_actor->x));
                sfx_play_panned(0x22D, 0, sfx_pan_at_fixed_x(encounter_actor->x));
            }
            frame = encounter_pose_step_forward();
            if (frame == 37)
                prison_bridge_boss_pose->frame = 5;
            if ((u32)(frame - 6) < 11 || (u32)(frame - 22) < 11) {
                if (step < 0 && encounter_actor->x + step < boss_min_x) {
                    encounter_actor->x = boss_min_x;
                    return;
                }
                if (step > 0 && encounter_actor->x + step > boss_max_x) {
                    encounter_actor->x = boss_max_x;
                    return;
                }
                encounter_actor->x += step;
            }
            if (CAN_RESTART()) {
restart:
                call_8006E15C_no_args();
                RESUME_WITH_TARGET(prison_bridge_boss_run);
                return;
            }
            controller_wait(2);
            distance = DISTANCE();
        }
    }
}
