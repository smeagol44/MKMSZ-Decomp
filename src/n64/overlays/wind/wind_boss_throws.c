/* Wind: throws by the boss and their reactions. */
#include "action_calls.h"
#include "damage.h"
#include "actors.h"
#include "restart.h"

extern void pad_schedule_pulses(short priority, short b, short c, short d, u16 e, u16 f, u16 g, u16 h);
extern void fighter_land_knockdown(void);
extern void camera_shake_one_tick(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void controller_wait(int);
extern void reaction_preamble(int, int, int, int);
extern void fighter_fall_and_recover(void);

void wind_boss_place_held_player(int dx, int dy) {
    Actor *a = g_current_controller->actor;
    if (a->render & 0x10)
        g_player_controller->actor->x = a->x - (dx << 8);
    else
        g_player_controller->actor->x = a->x + (dx << 8);
    g_player_controller->actor->y = a->y + (dy << 8);
}

void wind_boss_first_throw_reaction(void)
{
    u16 damage;

    damage = 0x14;
    gameplay_sfx_wrapper(0x1E, 0, (int) sfx_pan_from_view());
    sfx_play_random_sound(0xF4, 3, 0, sfx_pan_from_view());
    controller_apply_damage(g_current_controller, &damage);
    camera_shake_one_tick();
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x73333, -0x1E147, 0x6947, 3, 0x1E);
    if (g_current_controller == g_player_controller) {
        pad_schedule_pulses(0x19, 0x3C, 0xF, 3, 0U, 6U, 5U, 6U);
    }
    sfx_play_kind_sound(0xA, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    gameplay_sfx_wrapper(0x10, 0, (int) sfx_pan_from_view());
    camera_shake_one_tick();
    damage = 0xE;
    controller_apply_damage(g_current_controller, &damage);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x39999, -0x5A3D7, 0x6947, 5, 0x49);
    camera_shake_one_tick();
    fighter_land_knockdown();
}

void wind_boss_second_throw_reaction(void)
{
    u16 damage;

    damage = 0x1E;
    sfx_play_random_sound(0xF4, 3, 0, sfx_pan_from_view());
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x2B333, 0xF0A3D, 0x6947, 3, 0x49);
    if (g_current_controller == g_player_controller) {
        pad_schedule_pulses(0x19, 0x3C, 0xF, 3, 0U, 6U, 5U, 6U);
    }
    gameplay_sfx_wrapper(0x10, 0, (int) sfx_pan_from_view());
    sfx_play_kind_sound(0xA, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    camera_shake_one_tick();
    controller_apply_damage(g_current_controller, &damage);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x2B333, -0x875C2, 0x6947, 5, 0x49);
    camera_shake_one_tick();
    fighter_land_knockdown();
}

void wind_player_held_by_boss(void)
{
    Controller *partner = g_current_controller->opponent;
    reaction_preamble(0, 0, 1, 0);
    for (;;) {
        if (partner->action == 0x610) RESUME(fighter_fall_and_recover);
        controller_wait(1);
    }
}
