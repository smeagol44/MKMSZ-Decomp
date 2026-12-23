#include "action_calls.h"
#include "encounter_pose.h"

extern Controller *field_800C11CC;
extern Actor *field_802C1900;
extern byte *field_802E829C;
extern byte field_8009F988[];
extern int field_802C0CE8;
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_fixed_x(int x);
extern void scene_select_pose_stream(byte *base, int index);
extern void earth_boss_held_player_pose(void);
extern void earth_player_throw_reaction(void);
extern EncounterRegion field_800A4C50[];
extern short field_802C1ACA;

#define SWAP32(x) (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | ((x) << 24))
#define MIRRORED() (field_802C1900->render & 0x10)
#define SCALED(word) ((u32)((int)((u32)(word) * 0xE0) >> 8) << 8)

void earth_boss_grab(void)
{
    int caught = 0, frame;
    /* Keep the original nonzero test in both loop delay slots. */
    register int reverse __asm__("$17") = 0;
    u32 *stream, word;

    field_802C1ACA = field_802C0CE8;
    scene_select_pose_stream(field_802E829C, 9);
    stream = (u32 *)g_current_controller->stream;
    field_8010BCA0->frame = 0;
    do {
        if (!reverse)
            frame = encounter_pose_step_forward();
        else
            frame = encounter_pose_step_reverse();
        if ((!caught) & (frame == 19))
            reverse = 1;
        if (((!caught) & (frame >= 15)) && frame < 19 &&
            earth_test_pose_region(field_800A4C50) == 0x8000) {
            reverse = 0;
            actor_set_input_map(player_actor, (int)field_8009F988);
            field_800BF308 = 1;
            caught = 1;
            sfx_play_panned(0xAC, 6, sfx_pan_at_fixed_x(field_802C1900->x));
            if (MIRRORED())
                player_actor->draw_offset_y = -10;
            else
                player_actor->draw_offset_y = 5;
            if (player_actor->render & 0x10) {
                player_actor->render ^= 0x30;
                if (!MIRRORED())
                    player_actor->draw_offset_y = -210;
                else
                    player_actor->draw_offset_y = -225;
            }
            player_actor->roll = 0x400;
            install_action(g_player_controller, earth_boss_held_player_pose);
            g_player_controller->airborne_ticks = 1;
            player_actor->draw_priority = 10;
        }
        if ((caught != 0) & (frame < 45)) {
            u32 offset, x;
            /* EncounterPose 14 supplies the same scaled anchor as the collision test.
             * The throw stores both copies of each position. */
            player_actor->x = player_actor->previous_x =
                (offset = SCALED(field_8010BCA0[14].x), x = field_802C1900->x,
                 !MIRRORED() ? x - offset : offset + x);
            player_actor->y = player_actor->previous_y = SCALED(field_8010BCA0[14].y) + field_802C1900->y;
            if (frame < 38)
                player_actor->roll += MIRRORED() ? 0x3A : -0x3A;
            if (frame >= 42)
                player_actor->roll += MIRRORED() ? -0x2AA : 0x2AA;
            if (frame == 44) {
                g_player_controller->args[6] = 1;
                g_player_controller->saved_entry = earth_player_throw_reaction;
                actor_install_reaction((int)earth_player_throw_reaction, g_player_controller);
            }
        }
        controller_wait(2);
    } while ((!reverse && frame < (int)(word = stream[1], SWAP32(word) - 1)) ||
             ((reverse != 0) & (frame >= 2)));
    if (caught)
        field_800C11CC->args[0] = 15;
}
