#include "action_calls.h"
#include "damage.h"
extern void pad_schedule_pulses(short priority, short b, short c, short d, u16 e, u16 f, u16 g, u16 h);
extern void fighter_land_knockdown(void);
extern void func_800556A4(void);
extern void sfx_play_random_sound(int, int, int, signed char);

void overlay_wind_func_802F4194(void)
{
    u16 damage;

    damage = 0x14;
    gameplay_sfx_wrapper(0x1E, 0, (int) sfx_pan_from_view());
    sfx_play_random_sound(0xF4, 3, 0, sfx_pan_from_view());
    controller_apply_damage(g_current_controller, &damage);
    func_800556A4();
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x73333, -0x1E147, 0x6947, 3, 0x1E);
    if (g_current_controller == g_player_controller) {
        pad_schedule_pulses(0x19, 0x3C, 0xF, 3, 0U, 6U, 5U, 6U);
    }
    sfx_play_kind_sound(0xA, 0, sfx_pan_from_view(), g_current_controller->actor->field78);
    gameplay_sfx_wrapper(0x10, 0, (int) sfx_pan_from_view());
    func_800556A4();
    damage = 0xE;
    controller_apply_damage(g_current_controller, &damage);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x39999, -0x5A3D7, 0x6947, 5, 0x49);
    func_800556A4();
    fighter_land_knockdown();
}

void overlay_wind_func_802F432C(void)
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
    sfx_play_kind_sound(0xA, 0, sfx_pan_from_view(), g_current_controller->actor->field78);
    func_800556A4();
    controller_apply_damage(g_current_controller, &damage);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x2B333, -0x875C2, 0x6947, 5, 0x49);
    func_800556A4();
    fighter_land_knockdown();
}
