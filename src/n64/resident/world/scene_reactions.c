#include "damage.h"
#include "action_calls.h"
#include "encounter_pose.h"

extern int boss_min_x, boss_max_x, prison_bridge_boss_file;
extern Actor *encounter_actor;

extern int random_uniform(unsigned int n);
extern int actor_faces_player(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_fixed_x(int x);
extern void scene_play_poses_backward(void);
extern void scene_select_pose_stream(byte *, int);
extern void prison_bridge_boss_low_strike(void), prison_bridge_boss_quick_strike(void), prison_bridge_boss_side_strike(void), prison_bridge_boss_long_strike(void);
extern void prison_bridge_boss_grab(void), prison_bridge_boss_reach_strike(void), bridge_boss_kind_20_ranged(void), bridge_boss_kind_21_ranged(void);

extern EncounterRegion field_800A4D98[];
extern void D_8004F468(void), reaction_animated_trap(void);

/* Phase 2 selects the alternate frame step. The repeated frame check is in stock. */
void prison_bridge_boss_grab(void)
{
    u16 damage;
    int triggered = 0, frame;
    short phase = 0;
    u32 *stream, word;

    scene_select_pose_stream((byte *)prison_bridge_boss_file, 11);
    stream = (u32 *)g_current_controller->stream;
    prison_bridge_boss_pose->frame = 0;
    do {
        if (phase == 2) {
            frame = encounter_pose_step_reverse();
            if (frame == 13) phase = 0;
        } else {
            frame = encounter_pose_step_forward();
            if ((phase == 1) & (frame == 18)) phase = 2;
        }
        if (((!triggered) & (frame >= 13)) && frame < 19) {
            EncounterRegion *region = field_800A4D98;
            if (!(encounter_actor->render & 0x10)) region++;
            if (encounter_test_pose_region(region, 1) == 0x8000) {
                g_player_controller->args[6] = encounter_actor->x;
                if (g_player_controller->airborne_ticks) {
                    damage = 16;
                    controller_apply_damage(g_player_controller, &damage);
                    triggered = 1;
                    g_player_controller->args[7] = 1;
                    g_player_controller->saved_entry = D_8004F468;
                    actor_install_reaction((int)D_8004F468, g_player_controller);
                } else {
                    if (frame >= 13) {
                        triggered = 1;
                        phase = 1;
                        damage = 25;
                        controller_apply_damage(g_player_controller, &damage);
                    }
                    g_player_controller->args[7] = frame;
                    g_player_controller->saved_entry = reaction_animated_trap;
                    actor_install_reaction((int)reaction_animated_trap, g_player_controller);
                }
            }
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xFF00) |
                            ((word << 8) & 0xFF0000) | (word << 24)) - 1));
}

/* Keep the original distance across the stream change, but re-read the actor's
 * position when testing whether the reaction is inside the two bounds. */
void prison_bridge_boss_decide(void)
{
    int x, cue, distance, react;
    short roll;
    u16 action;

    if (g_player_controller->action == 0x502) return;

    cue = random_uniform(3) + 0x209;
    sfx_play_panned(cue, 0, sfx_pan_at_fixed_x(encounter_actor->x));
    x = encounter_actor->x;
    distance = (int)((u32)x - player_actor->x);
    if (distance < 0) distance = (int)((u32)player_actor->x - x);
    if (distance < 0x7DE4) {
        action = g_player_controller->action;
        if (((action == 0x210) | (action == 0x215)) &&
            boss_min_x < x && x < boss_max_x) {
            g_current_controller->action = 0x100;
            prison_bridge_boss_low_strike();
            return;
        }
    }

    if (g_current_controller->action == 0x305 && (u16)actor_faces_player() == 0x8000) {
        scene_select_pose_stream((byte *)prison_bridge_boss_file, 2);
        prison_bridge_boss_pose->frame = 6;
        scene_play_poses_backward();
    }
    g_current_controller->action = 0x100;

    react = 0;
    if (((g_player_controller->action == 0x302) | (g_player_controller->action == 0x106)) ||
        ((g_player_controller->action == 0x107) || (g_player_controller->action == 0x108)) ||
        ((g_player_controller->action == 0x210) | (g_player_controller->action == 0x215)))
        react = 1;
    if (distance < 0x7DE4 ||
        ((g_player_controller->action == 0x210) | (g_player_controller->action == 0x215))) {
        int current_x;
        if (react && (current_x = encounter_actor->x) > boss_min_x && current_x < boss_max_x)
            prison_bridge_boss_low_strike();
        else if (random_permille(500) == 0x8000)
            prison_bridge_boss_quick_strike();
        else if (random_permille(250) == 0x8000)
            prison_bridge_boss_side_strike();
        else if (encounter_actor->kind != 0x1F)
            prison_bridge_boss_side_strike();
        else
            prison_bridge_boss_grab();
    } else if (distance > 0xD622) {
        if (encounter_actor->kind == 0x20)
            bridge_boss_kind_20_ranged();
        else if (encounter_actor->kind == 0x21)
            bridge_boss_kind_21_ranged();
        else
            prison_bridge_boss_grab();
    } else {
        roll = random_uniform(100);
        if (roll < 33)
            prison_bridge_boss_long_strike();
        else if (roll < 66)
            prison_bridge_boss_side_strike();
        else if (encounter_actor->kind == 0x20)
            bridge_boss_kind_20_ranged();
        else if (encounter_actor->kind == 0x21)
            bridge_boss_kind_21_ranged();
        else
            prison_bridge_boss_reach_strike();
    }
}
