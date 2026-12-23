#include "model_grid.h"
#include "action_calls.h"
#include "actor_slots.h"

extern int D_800C244C, D_802909E8, D_802909F0, D_802C0FF4, D_802E8224;
extern int field_80111DB8, field_8011200C, field_802C0FA4, field_802E7E08;
extern byte field_800A130C[], field_800A132A, *field_80291C10;
extern void pad_schedule_pulses(short, short, short, short, u16, u16, u16, u16);
extern void actor_shift_x_with_kind_11_wrap(void), func_80034658(void), func_80052E88(void);
extern int controller_opponent_side(Controller *), evaluate_power_tier(int);
extern void func_80053028(int, int, int, int), fighter_land_knockdown(void), func_800556A4(void);
extern void func_800572C4(Actor *), func_80057478(Actor *);
extern void func_8005FB60(void), func_80060A3C(void), model_run_xy_quads(void);
extern void func_80061FB0(void);
extern void sfx_play_random_kind_sound(int, u32, int, int, int), sfx_play_panned(int, int, int);
extern void sfx_play_random_sound(int, u32, int, int);

#define ACTOR (g_current_controller->actor)
#define ARG(i) (g_current_controller->args[i])

static inline void launch_effects(int uppercut)
{
    byte *stream;
    u32 saved;

    if (g_current_controller->action == 0x610 && !model_grid_gate &&
        g_current_controller != g_player_controller && field_800A130C[ACTOR->field78] == 1) {
        if ((evaluate_power_tier(field_8011200C) >= 6 && g_current_controller->field6B8 > 0) ||
            ACTOR->field78 == 11) {
            /* The grid inherits this exact controller address. The
             * next request replaces only the parent's argument. */
            ARG(6) = (u32)g_current_controller;
            controller_clone_alloc(0x15, model_run_fragment_grid);
            field_801AE720[ACTOR->fieldF8].count--;
            stream = g_current_controller->stream;
            g_current_controller->stream = (byte *)0xF88;
            ARG(7) = 7;
            ARG(6) = (u32)field_80291C10;
            field_80111DB8 = ACTOR->x;
            field_802E7E08 = ACTOR->y;
            if (uppercut)
                field_802C0FA4 = ACTOR->z;
            controller_clone_alloc(0x15, func_80060A3C);
            g_current_controller->stream = stream;
            controller_wait(1);

            g_current_controller->arg0 = ACTOR->x;
            g_current_controller->records = (struct Pickup *)(ACTOR->y - 0xD600u);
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
            if (ACTOR->field78 == 11) {
                func_80034658();
                actor_shift_x_with_kind_11_wrap();
                /* A single 150-tick wait can expire before the grid's
                 * 60 separate two-tick waits. See omega13-model.md. */
                controller_wait(150);
                action_exit(ACTOR);
            } else {
                field_801AE720[ACTOR->fieldF8].count--;
                controller_wait(10000);
            }
        }
    }
}

void reaction_grid_launch(void)
{
    if (g_current_controller == g_player_controller)
        pad_schedule_pulses(25, 60, 15, 3, 0, 6, 5, 6);
    func_800572C4(ACTOR);
    func_80057478(ACTOR);
    sfx_play_panned(30, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), ACTOR->field78);

    launch_effects(0);
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    ARG(6) = ACTOR->x;
    ARG(7) = ACTOR->y;
    g_current_controller->arg0 = ACTOR->z;
    func_80061FB0();
    func_80053028(0, 0, 2, (int)func_80052E88);
    ARG(4) = 0;
    actor_run_airborne_motion(ACTOR, 0x56666, -0x875C2, 0x8EE1, 5, 30);
    fighter_land_knockdown();
}

void reaction_uppercut_launch(void)
{
    if (g_current_controller == g_player_controller)
        pad_schedule_pulses(25, 60, 15, 3, 0, 6, 5, 6);
    func_800572C4(ACTOR);
    func_80057478(ACTOR);
    if (!field_800A132A) {
        if (ACTOR->field78 == 11) {
            sfx_play_kind_sound(16, 0, sfx_pan_from_view(), ACTOR->field78);
        } else if (g_current_controller->field63C->field78 == 15) {
            sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
        } else {
            sfx_play_kind_sound(16, 0, sfx_pan_from_view(), g_current_controller->field63C->field78);
        }
    }
    field_800A132A = 0;
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), ACTOR->field78);

    func_800556A4();
    launch_effects(1);
    if (ARG(6) == 0xEDB00)
        func_80053028(0, 0, 2, 0);
    else
        func_80053028(0, 0, 2, (int)func_80052E88);
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    ARG(6) = ACTOR->x;
    ARG(7) = ACTOR->y;
    g_current_controller->arg0 = ACTOR->z;
    if (ACTOR->field78 != 11)
        controller_clone_alloc(0x15, func_8005FB60);
    ARG(4) = 0;
    actor_run_airborne_motion(ACTOR, 0x1CCCC, -0xF0A3D, 0x8EE1, 4, 30);
    fighter_land_hard();
}
