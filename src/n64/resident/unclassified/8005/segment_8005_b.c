/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
#include "restart.h"
extern void hit_spawn_blood(void);
extern void reaction_uppercut_launch(void);
extern void monk_drop_weapon(Actor *);
extern void grunt_drop_weapon(Actor *);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void func_8007CB84(Process *, ...);
extern u32 saved_entry_count;
extern void reaction_preamble(int, int, int, int);
extern void reaction_air_low_launch(void);
extern void reaction_held_stagger(void);
extern void camera_shake_one_tick(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void reaction_heavy_launch(void);
extern void reaction_push_corner_after_one_hit(void);
extern void reaction_long_launch(void);
extern void reaction_block_long_push(void);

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

void reaction_held_stagger_a(void)
{
    Actor *temp_v1;

    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    hit_spawn_blood();
    camera_shake_one_tick();
    reaction_preamble(0, (int) reaction_air_low_launch, 2, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_held_stagger);
}

void reaction_held_stagger_b(void)
{
    Actor *temp_v1;

    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    hit_spawn_blood();
    camera_shake_one_tick();
    reaction_preamble(0, (int) reaction_air_low_launch, 2, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_held_stagger);
}

void reaction_held_stagger_by_kind(void)
{
    Actor *temp_v1;

    if (g_current_controller->opponent_actor->kind == 0x1B) {
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        gameplay_sfx_wrapper(0x14, 0, (int) sfx_pan_from_view());
    }
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    hit_spawn_blood();
    camera_shake_one_tick();
    reaction_preamble(0, (int) reaction_air_low_launch, 2, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_held_stagger);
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

void reaction_block_restart_long_push(void)
{

    RESUME(reaction_block_long_push);
}
