/* Reactions to heavy, long and high hits. */
#include "action_calls.h"
#include "paired_animation.h"
#include "experience.h"
#include "restart.h"
#include "actors.h"

extern void reaction_preamble(int, int, int, int);
extern void animation_play_primary(u16 ticks, short index);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void sfx_play_random_sound(int, int, int, signed char);
extern int fighter_is_low();
extern void monk_drop_weapon(Actor *);
extern void grunt_drop_weapon(Actor *);
extern void hit_spawn_blood(void);
extern void camera_shake_one_tick(void);
extern void reaction_air_low_launch(void);
extern void fighter_land_knockdown(void);
extern void reaction_push_corner_after_one_hit(void);
extern void reaction_uppercut_launch(void);
extern void reaction_heavy_launch(void);
extern void reaction_long_launch(void);
extern signed char sfx_pan_from_view(void);
extern void reaction_air_knockdown_corner(void);
extern int controller_is_player(void);
extern void actor_clear_motion(Actor *);
extern void action_exit(Actor *);
extern void reaction_air_launch_get_up(void);

void reaction_high_hit(void)
{
    sfx_play_random_sound(3, 2, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    monk_drop_weapon(g_current_controller->actor);
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x48000);
    if ((fighter_is_low() & 0xFFFF) == 0x8000)
{
        animation_play_primary(4U, 7);
    }
    animation_play_primary(4U, 0x1D);
    action_exit(g_current_controller->actor);
}

void reaction_high_hit_air_launch(void)
{
    sfx_play_random_kind_sound(0x13, 2, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(4, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    monk_drop_weapon(g_current_controller->actor);
    reaction_preamble(0, (int)reaction_air_launch_get_up, 1, (int)reaction_push_corner_after_one_hit);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x48000);
    if ((fighter_is_low() & 0xFFFF) == 0x8000) {
        animation_play_primary(3, 7);
    } else {
        animation_play_primary(3, 0x1D);
    }
    actor_clear_motion(g_current_controller->actor);
    action_exit(g_current_controller->actor);
    if ((controller_is_player() & 0xFFFF) == 0x8000) {
        action_exit(g_current_controller->actor);
    }
}

void reaction_high_hit_slow(void)
{
    sfx_play_random_sound(3, 2, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(4, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    monk_drop_weapon(g_current_controller->actor);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 1, (int)reaction_push_corner_after_one_hit);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x4F333);
    if ((u16)fighter_is_low() == 0x8000)
        animation_play_primary(3, 7);
    else
        animation_play_primary(3, 0x1D);
    actor_clear_motion(g_current_controller->actor);
    action_exit(g_current_controller->actor);
}

void reaction_long_high_hit_airborne(void)
{
    sfx_play_random_sound(3, 2, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(4, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    monk_drop_weapon(g_current_controller->actor);
    reaction_preamble(0, (int)reaction_air_knockdown_corner, 1, (int)reaction_push_corner_after_one_hit);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x39999);
    if ((u16)fighter_is_low() == 0x4000)
        animation_play_primary(3, 0x1D);
    else
        animation_play_primary(3, 7);
    actor_clear_motion(g_current_controller->actor);
    action_exit(g_current_controller->actor);
    if ((u16)controller_is_player() == 0x8000)
        action_exit(g_current_controller->actor);
}

void reaction_heavy_low_launch(void)
{
    Actor *temp_v1;

    sfx_play_kind_sound(0x10, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    hit_spawn_blood();
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 0x800;
    reaction_preamble(0, 0, 4, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0xE666, -0xB47AE, 0x5A3D, 5, 0x1E);
    fighter_land_hard();
}

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void reaction_heavy_uppercut_launch(void)
{
    Actor *temp_v1;

    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    hit_spawn_blood();
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 0x800;
    RESUME_WITH_TARGET(reaction_uppercut_launch);
}

void reaction_heavy_stumble(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void reaction_heavy_hit_in_place(void)
{
    Actor *temp_v1;

    hit_spawn_blood();
    camera_shake_one_tick();
    sfx_play_random_kind_sound(0x11, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, (int) &reaction_air_low_launch, 0, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    animation_select_stream(0U, 0x1C);
    g_current_controller->args[6] = (u32) g_current_controller->stream;
    g_current_controller->stream += 0xC;
    animation_advance((byte *) g_current_controller->actor);
    controller_wait(3);
    g_current_controller->stream = (byte *) g_current_controller->args[6];
    animation_play_phase(4U);
    action_exit(g_current_controller->actor);
}

void reaction_heavy_launch_plain(void)
{
    Actor *temp_v1;

    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    hit_spawn_blood();
    camera_shake_one_tick();
    reaction_preamble(0, (int) reaction_air_low_launch, 2, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_heavy_launch);
}

void reaction_heavy_launch_by_kind(void)
{
    Actor *temp_v1;

    if (g_current_controller->opponent_actor->kind == 0x1B) {
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        gameplay_sfx_wrapper(0x14, 0, (int) sfx_pan_from_view());
    }
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    hit_spawn_blood();
    camera_shake_one_tick();
    reaction_preamble(0, (int) reaction_air_low_launch, 2, (int) reaction_push_corner_after_one_hit);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_heavy_launch);
}

void reaction_heavy_launch(void)
{
    Actor *temp_a0;

    temp_a0 = g_current_controller->actor;
    temp_a0->flags |= 0x800;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x39999, -0x7851E, 0x7851, 5, 0x1E);
    fighter_land_knockdown();
}

void reaction_heavy_high_launch(void)
{
    Actor *temp_v1;
    Actor *temp_v1_2;

    hit_spawn_blood();
    camera_shake_one_tick();
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, (int) &reaction_air_low_launch, 2, (int) reaction_push_corner_after_one_hit);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    temp_v1_2 = g_current_controller->actor;
    temp_v1_2->flags |= 0x800;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x1CCCC, -0x90000, 0x7851, 5, 0x1E);
    fighter_land_knockdown();
}

void reaction_restart_long_launch(void)
{

    RESUME(reaction_long_launch);
}

void reaction_long_launch_disarmed(void)
{
    Actor *temp_v1;

    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 0x800;
    RESUME_WITH_TARGET(reaction_long_launch);
}

void reaction_long_launch(void)
{
    Actor *temp_a0;

    hit_spawn_blood();
    camera_shake_one_tick();
    sfx_play_random_kind_sound(0x11, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, 0, 2, 0);
    temp_a0 = g_current_controller->actor;
    temp_a0->flags |= 4;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x90000, -0x7851E, 0x7851, 5, 0x1E);
    fighter_land_knockdown();
}
