#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"

extern void bridge_boss_apply_damage(int amount);
extern int bridge_802F2214;
extern Controller *bridge_802F2228;
extern int field_800BF358;
extern int field_802C1928;
extern Actor *field_802C19C8;
extern int actor_faces_player(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_fixed_x(int x);
extern void scene_select_pose_stream(byte *base, int index);
extern void bridge_boss_mirror(void);
extern void bridge_boss_turn(void);

void bridge_boss_heavy_hit(void)
{
    int frame, sound, step, can_move, x;
    Actor *actor;
    u32 word, *stream;

    step = 0x83A;
    bridge_802F2228->action = 0x503;
    if ((u16)actor_faces_player() == 0x4000)
        bridge_boss_mirror();
    bridge_boss_apply_damage(5);
    if (bridge_802F2228->arg0 > 0)
        step = -0x83A;

    sound = random_permille(500) == 0x8000 ? 3 : 4;
    sfx_play_panned(sound, 0, sfx_pan_at_fixed_x(field_802C19C8->x));
    sfx_play_panned(0x220, 0, sfx_pan_at_fixed_x(field_802C19C8->x));
    scene_select_pose_stream((byte *)bridge_802F2214, 7);
    field_801AE460->frame = 0;
    stream = (u32 *)g_current_controller->stream;
    do {
        frame = encounter_pose_step_forward();
        /* Test the current X, not the next one. One step can cross a limit. */
        if (step < 0) {
            actor = field_802C19C8;
            x = actor->x;
            can_move = x > field_800BF358;
        } else {
            actor = field_802C19C8;
            x = actor->x;
            can_move = x < field_802C1928;
        }
        if (can_move)
            actor->x = (u32)x + step;
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
    RESUME_WITH_TARGET(bridge_boss_turn);
}
