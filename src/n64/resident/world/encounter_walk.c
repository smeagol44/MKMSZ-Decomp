#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"

extern int field_800BF358;
extern Controller *field_800C11DC;
extern Actor *field_802C1900;
extern int field_802C1928;
extern byte *field_802C1AB8;
extern int actor_faces_player(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_fixed_x(int x);
extern void scene_select_pose_stream(byte *base, int index);
/* At 8006E060 there is no argument setup. 8006E15C replaces a0 at
 * 8006E160 without reading it. */
extern void call_8006E15C_no_args(void);
extern void earth_boss_turn(void);

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define DISTANCE() ABS(player_actor->x - field_802C1900->x)
#define CAN_RESTART() (ABS(distance) < 0x168F8 && g_player_controller->airborne_ticks && \
    (((int)player_actor->velocity_x > 0 && (field_802C1900->render & 0x10)) || \
     ((int)player_actor->velocity_x < 0 && !(field_802C1900->render & 0x10))) && \
    random_permille((1000 - (short)field_800C11DC->health * 10) >> 1) == 0x8000)

void prison_bridge_boss_approach(void)
{
    byte unused[0x10]; /* Reserved between argument area and saved registers. */
    int distance, step;
    register int previous __asm__("$17");
    int frame;
    /* 8006DE5C and 8006DE78 can test s1 before the first frame step. */
    __asm__("" : "=r"(previous));
    frame = previous;

    step = field_800C11DC->arg0;
    distance = DISTANCE();
    if (CAN_RESTART())
        goto restart;
    if (distance > 0xF0A5) {
        g_current_controller->action = 0x305;
        field_802ECD70->frame = 0;
        scene_select_pose_stream(field_802C1AB8, 2);
        while ((distance > 0x7DE4 ||
                ((g_player_controller->action != 0x210) & (g_player_controller->action != 0x215))) &&
               (DISTANCE() > 0xF0A5 || frame != 37) &&
               (actor_faces_player() & 0xFFFF) == 0x8000) {
            if ((frame == 17) | (frame == 33)) {
                sfx_play_panned(0x208, 0, sfx_pan_at_fixed_x(field_802C1900->x));
                sfx_play_panned(0x22D, 0, sfx_pan_at_fixed_x(field_802C1900->x));
            }
            frame = encounter_pose_step_forward();
            if (frame == 37)
                field_802ECD70->frame = 5;
            if ((u32)(frame - 6) < 11 || (u32)(frame - 22) < 11) {
                if (step < 0 && field_802C1900->x + step < field_800BF358) {
                    field_802C1900->x = field_800BF358;
                    return;
                }
                if (step > 0 && field_802C1900->x + step > field_802C1928) {
                    field_802C1900->x = field_802C1928;
                    return;
                }
                field_802C1900->x += step;
            }
            if (CAN_RESTART()) {
restart:
                call_8006E15C_no_args();
                RESUME_WITH_TARGET(earth_boss_turn);
                return;
            }
            controller_wait(2);
            distance = DISTANCE();
        }
    }
}
