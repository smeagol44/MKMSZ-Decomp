#include "damage.h"
#include "action_calls.h"
#include "encounter_pose.h"
#include "stage_sound.h"

extern Actor *encounter_actor;
extern byte *earth_boss_file;
extern void pad_schedule_pulses(short priority, short b, short c, short d, u16 e, u16 f, u16 g, u16 h);
extern void camera_shake_single_tick(void);
extern void reaction_moving_object_push(void);
extern signed char sfx_pan_at_fixed_x(int x);
extern void scene_select_pose_stream(byte *base, int index);
extern void earth_boss_step_dust(void);
/* The resident call selects the Earth overlay's proximity test on the
 * documented Earth encounter route. */
extern int overlay_target_802EF288(void);
extern int view_scale;
extern int camera_shake_level;
extern short field_800ED938;

extern int actor_top_fixed(Actor *a);
extern int random_uniform(unsigned int n);
extern int random_spread(int limit);
extern void reaction_block_one_shake(void);
extern void sfx_play_hit_37_or_38(void);
extern int effect_create_package_actor(int index, byte *source, int x, int y, int layer, int flags);
extern void sfx_play_panned(int slot, int arg, int value);
extern void earth_player_fragment_reaction(void);
extern void palette_release(short id);
extern byte *pickup_resources;
extern void texture_release(int id);

void earth_falling_fragment(void)
{
    u16 damage;
    short hit = 0;
    int sound;

    controller_wait((random_uniform(15) * 4) & 0xFFFC);
    /* 8005F368 binds the new actor on success. The failure path exits
     * the current process via the non-returning scheduler handoff. */
    if (!effect_create_package_actor(11, pickup_resources + 0x1B48,
                        player_actor->x + random_spread(50) * 0xA00,
                        player_actor->y - 0x1B800, 0, 0))
        controller_exit_current();

    g_current_controller->actor->roll = random_uniform(0x1000) - 1;
    g_current_controller->actor->draw_offset_x = 0;
    g_current_controller->actor->draw_offset_y = 0;
    g_current_controller->actor->velocity_y = 100000;
    while (g_current_controller->actor->y < 0xF0000) {
        if (g_current_controller->actor->y + 0xD800 > actor_top_fixed(player_actor) &&
            g_current_controller->actor->x > actor_left_fixed(player_actor) &&
            g_current_controller->actor->x < actor_right_fixed(player_actor) &&
            g_player_controller->action != 0x502) {
            hit = 1;
            if (g_player_controller->action == 0x700 || g_player_controller->action == 0x701) {
                int amount = difficulty + 2;
                damage = amount;
            } else {
                damage = (difficulty + 2) * 2;
            }
            /* 8002E1FC may change the halfword before the comparison. */
            controller_apply_damage(g_player_controller, &damage);
            if (g_player_controller->airborne_ticks) {
                player_actor->velocity_y += 0x2D1EB;
                sfx_play_panned(0x11, 0, sfx_pan_from_view());
                sfx_play_hit_37_or_38();
            } else if ((short)damage == 4) {
                g_player_controller->saved_entry = reaction_block_one_shake;
                actor_install_reaction((int)reaction_block_one_shake, g_player_controller);
            } else {
                g_player_controller->saved_entry = earth_player_fragment_reaction;
                actor_install_reaction((int)earth_player_fragment_reaction, g_player_controller);
            }
            break;
        }
        g_current_controller->actor->velocity_y += 50000;
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(4);
    }
    g_current_controller->actor->velocity_y = 0;
    if (!hit) g_current_controller->actor->y = 0xF0000;
    sound = random_uniform(4) + 0xBB;
    sfx_play_panned(sound, 0, sfx_pan_from_view());
    g_current_controller->stream = pickup_resources + ((u32 *)pickup_resources)[12];
    animation_play_phase(4);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release((short)g_current_controller->actor->texture_copy);
    palette_release(g_current_controller->actor->palette + 0x80);
    controller_exit_current();
}

void earth_boss_ground_slam(void)
{
    int i, frame;
    u32 *stream, word;

    scene_select_pose_stream(earth_boss_file, 4);
    stream = (u32 *)g_current_controller->stream;
    field_800ED938 = 1;
    earth_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (frame == 28) {
            /* 80037CA0 uses this word as a sentinel. Restore the scene
             * actor before taking the next animation step. */
            g_current_controller->actor = (Actor *)1;
            g_current_controller->args[6] = 2;
            g_current_controller->args[7] = 2;
            controller_clone_alloc(0x15, camera_shake_single_tick);
            D_802C1188.trigger.flags = TRACK_PARAM_CONTROL15;
            D_802C1188.trigger.control15 = 1;
            sfx_play_tagged(0xBA, 0, sfx_pan_at_fixed_x(encounter_actor->x), &D_802C1188.trigger);
            if (!overlay_target_802EF288() && view_scale == 0x200) {
                for (i = 0; i < 15; i++)
                    controller_clone_alloc(0x15, earth_falling_fragment);
            }
            g_current_controller->args[6] = 6;
            controller_clone_alloc(0x15, earth_boss_step_dust);
            g_current_controller->args[6] = 11;
            controller_clone_alloc(0x15, earth_boss_step_dust);
            pad_schedule_pulses(5, 60, 6, 3, 0, 6, 5, 2);
            g_current_controller->actor = encounter_actor;
        }
        if (frame >= 28 && camera_shake_level && g_player_controller->action != 0x503 &&
            overlay_target_802EF288() && !g_player_controller->airborne_ticks) {
            g_player_controller->args[6] = player_actor->x;
            g_player_controller->saved_entry = reaction_moving_object_push;
            actor_install_reaction((int)reaction_moving_object_push, g_player_controller);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xFF00) |
                            ((word << 8) & 0xFF0000) | (word << 24)) - 1) ||
             overlay_target_802EF288());
    field_800ED938 = 0;
}
