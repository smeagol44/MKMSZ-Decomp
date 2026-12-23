#include "model_grid.h"
#include "action_calls.h"
#include "actor_slots.h"

extern int D_800C244C, D_802909E8, D_802909F0, D_802C0FF4, D_802E8224;
extern int effect_spawn_x, player_experience, effect_spawn_z, effect_spawn_y;
extern byte field_800A130C[], field_800A132A, *player_package;
extern void pad_schedule_pulses(short, short, short, short, u16, u16, u16, u16);
extern void actor_shift_left_with_water_god_wrap(void), actor_apply_normal_palette(void), reaction_push_corner_after_one_hit(void);
extern int controller_opponent_side(Controller *), evaluate_power_tier(int);
extern void reaction_preamble(int, int, int, int), fighter_land_knockdown(void), camera_shake_one_tick(void);
extern void monk_drop_weapon(Actor *), grunt_drop_weapon(Actor *);
extern void effect_fall_mirrored_pair(void), effect_create_mirrored_pair(void), model_run_xy_quads(void);
extern void blood_start_for_victim(void);
extern void sfx_play_random_kind_sound(int, u32, int, int, int), sfx_play_panned(int, int, int);
extern void sfx_play_random_sound(int, u32, int, int);

#define ACTOR (g_current_controller->actor)
#define ARG(i) (g_current_controller->args[i])

static inline void launch_effects(int uppercut)
{
    byte *stream;
    u32 saved;

    if (g_current_controller->action == 0x610 && !model_grid_gate &&
        g_current_controller != g_player_controller && field_800A130C[ACTOR->kind] == 1) {
        if ((evaluate_power_tier(player_experience) >= 6 && g_current_controller->freeze_count > 0) ||
            ACTOR->kind == 11) {
            /* The grid inherits this exact controller address. The
             * next request replaces only the parent's argument. */
            ARG(6) = (u32)g_current_controller;
            controller_clone_alloc(0x15, model_run_fragment_grid);
            field_801AE720[ACTOR->spawn_slot].count--;
            stream = g_current_controller->stream;
            g_current_controller->stream = (byte *)0xF88;
            ARG(7) = 7;
            ARG(6) = (u32)player_package;
            effect_spawn_x = ACTOR->x;
            effect_spawn_y = ACTOR->y;
            if (uppercut)
                effect_spawn_z = ACTOR->z;
            controller_clone_alloc(0x15, effect_create_mirrored_pair);
            g_current_controller->stream = stream;
            controller_wait(1);

            g_current_controller->arg0 = ACTOR->x;
            g_current_controller->arg1 = (struct Pickup *)(ACTOR->y - 0xD600u);
            ARG(0) = ACTOR->z;
            D_802C0FF4 = 2;
            D_800C244C = -1;
            D_802909E8 = 0x80;
            D_802E8224 = 13;
            if (uppercut) {
                saved = ARG(4);
                ARG(3) = 32;
                ARG(2) = 0;
            } else {
                D_802909F0 = 64;
                ARG(2) = 0;
                ARG(3) = 32;
            }
            ARG(4) = 64;
            controller_clone_alloc(0x15, model_run_xy_quads);
            if (uppercut)
                ARG(4) = saved;
            if (ACTOR->kind == 11) {
                actor_apply_normal_palette();
                actor_shift_left_with_water_god_wrap();
                /* A single 150-tick wait can expire before the grid's
                 * 60 separate two-tick waits. See omega13-model.md. */
                controller_wait(150);
                action_exit(ACTOR);
            } else {
                field_801AE720[ACTOR->spawn_slot].count--;
                controller_wait(10000);
            }
        }
    }
}

void reaction_grid_launch(void)
{
    if (g_current_controller == g_player_controller)
        pad_schedule_pulses(25, 60, 15, 3, 0, 6, 5, 6);
    monk_drop_weapon(ACTOR);
    grunt_drop_weapon(ACTOR);
    sfx_play_panned(30, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), ACTOR->kind);

    launch_effects(0);
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    ARG(6) = ACTOR->x;
    ARG(7) = ACTOR->y;
    g_current_controller->arg0 = ACTOR->z;
    blood_start_for_victim();
    reaction_preamble(0, 0, 2, (int)reaction_push_corner_after_one_hit);
    ARG(4) = 0;
    actor_run_airborne_motion(ACTOR, 0x56666, -0x875C2, 0x8EE1, 5, 30);
    fighter_land_knockdown();
}

void reaction_uppercut_launch(void)
{
    if (g_current_controller == g_player_controller)
        pad_schedule_pulses(25, 60, 15, 3, 0, 6, 5, 6);
    monk_drop_weapon(ACTOR);
    grunt_drop_weapon(ACTOR);
    if (!field_800A132A) {
        if (ACTOR->kind == 11) {
            sfx_play_kind_sound(16, 0, sfx_pan_from_view(), ACTOR->kind);
        } else if (g_current_controller->opponent_actor->kind == 15) {
            sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
        } else {
            sfx_play_kind_sound(16, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
        }
    }
    field_800A132A = 0;
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), ACTOR->kind);

    camera_shake_one_tick();
    launch_effects(1);
    if (ARG(6) == 0xEDB00)
        reaction_preamble(0, 0, 2, 0);
    else
        reaction_preamble(0, 0, 2, (int)reaction_push_corner_after_one_hit);
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    ARG(6) = ACTOR->x;
    ARG(7) = ACTOR->y;
    g_current_controller->arg0 = ACTOR->z;
    if (ACTOR->kind != 11)
        controller_clone_alloc(0x15, effect_fall_mirrored_pair);
    ARG(4) = 0;
    actor_run_airborne_motion(ACTOR, 0x1CCCC, -0xF0A3D, 0x8EE1, 4, 30);
    fighter_land_hard();
}
