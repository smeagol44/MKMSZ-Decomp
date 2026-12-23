#include "action_calls.h"
#include "effect_spawn.h"
#include "action_view.h"
extern byte input_map_empty[];
extern void sfx_play_random_sound(int, int, int, signed char), sfx_play_random_kind_sound(int, int, int, int, int);
extern int fire_god_voice_is_playing(void), strike_query(int, int);
extern void fire_god_short_flame_process(void), enemy_flicker_effect_process(void), enemy_teleport_dive_tick(void), enemy_looping_projectile_process(void),
    run_player_alignment_strike(void);
extern void shinnok_held_effect_2(void), run_descending_projectile(void), run_trailing_projectile(void),
    special_ice_impact_process(void), special_ice_shower_projectile(void);
extern void shinnok_hover_step(int, int, int), actor_step_with_partner(int, int), actor_remove_attachments(void),
    fighter_show_in_front(void);
extern void actor_flip_facing(byte *), launch_staged_projectile(Process),
    action_begin_by_mode(int, int, int, Actor *);
extern void animation_play_secondary(u16, short), actor_setup_1(u16, short);
extern void texture_release(int);

void fire_god_short_flame(void)
{
    int i;
    action_begin(g_current_controller->actor);
    gameplay_sfx_wrapper(0x151, 0, sfx_pan_from_view());
    if (!fire_god_voice_is_playing()) sfx_play_random_sound(0x164, 5, 0, sfx_pan_from_view());
    controller_clone_alloc(0x800, fire_god_short_flame_process);
    for (i = 0; i < 3; i++) {
        animation_select_stream(1, 12);
        animation_play_phase(5);
    }
    controller_wait(7);
}
void actor_shake_twelve_ticks(void)
{
    int i;
    Actor *a;
    for (i = 0; i < 3; i++) {
        controller_wait(1);
        a = g_current_controller->actor;
        a->y = (u32)a->y + 256;
        controller_wait(1);
        a = g_current_controller->actor;
        a->y = (u32)a->y - 256;
        controller_wait(1);
        a = g_current_controller->actor;
        a->y = (u32)a->y - 256;
        controller_wait(1);
        a = g_current_controller->actor;
        a->y = (u32)a->y + 256;
    }
}
void enemy_teleport_dive(void)
{
    Actor *a = g_current_controller->actor;
    action_begin_special(a);
    actor_face_opponent(a);
    actor_flip_facing((byte *)a);
    gameplay_sfx_wrapper(0x13f, 0, sfx_pan_from_view());
    controller_clone_alloc(0x800, enemy_flicker_effect_process);
    g_current_controller->args[4] = (u32)enemy_teleport_dive_tick;
    actor_run_airborne_motion(a, 0x90000, -0x4b333, 0x4b33, 3, 0x41);
    action_exit(a);
}
void enemy_throw_looping_projectile(void)
{
    action_begin(g_current_controller->actor);
    sfx_play_random_sound(0x190, 2, 0, sfx_pan_from_view());
    animation_select_stream(1, 0);
    animation_play_phase(5);
    sfx_play_random_sound(0x182, 3, 0, sfx_pan_from_view());
    controller_clone_alloc(0x800, enemy_looping_projectile_process);
    animation_play_phase(5);
    controller_wait(60);
}
void assassin_3_strike(void)
{
    int state = 0x4000, i = 0;
    action_begin(g_current_controller->actor);
    sfx_play_random_sound(0x17f, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 5);
    animation_play_phase(3);
    do {
        if (state == 0x4000)
            state = (u16)strike_query(
                strike_lists_by_kind[g_current_controller->actor->kind]->strike21, 0);
        controller_wait(1);
    } while (++i < 5);
    animation_play_phase(3);
}
void quan_chi_alignment_strike(void)
{
    action_begin(g_current_controller->actor);
    animation_select_stream(1, 6);
    animation_play_phase(4);
    controller_clone_alloc(0x800, run_player_alignment_strike)->field680 = (u32)g_current_controller;
    animation_play_phase(4);
    controller_wait(80);
    animation_play_phase(4);
}
void shinnok_launch_effect_process(void)
{
    int texture;
    Actor *a;
    spawn_effect_from_actor(g_current_controller->actor->kind, 6, 0x7e, 40, 40, &texture, 0x2e66c);
    a = g_current_controller->actor;
    a->y = (u32)a->y + 0x5400;
    animation_select_stream(1, 4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
void shinnok_begin_attack(int a, int b)
{
    int i;
    controller_clone_alloc(0x800, shinnok_launch_effect_process);
    for (i = 0; i < 5; i++)
        shinnok_hover_step(a, b, 2);
}
void shinnok_descending_attack(void)
{
    Actor *a = g_current_controller->actor;
    int i;
    Controller *saved;
    actor_clear_motion(a);
    g_current_controller->action = 0x21;
    animation_select_stream(1, 1);
    animation_advance((byte *)a);
    i = 0;
    gameplay_sfx_wrapper(0x1e4, 0, sfx_pan_from_view());
    controller_clone_alloc(0x800, shinnok_held_effect_2)->field680 = (u32)g_current_controller;
    controller_wait(2);
    saved = g_current_controller;
    g_current_controller = saved->attachment->owner;
    animation_select_stream(1, 2);
    g_current_controller = saved;
    animation_select_stream(1, 1);
    do {
        actor_step_with_partner(-512, 512);
        controller_wait(2);
    } while (++i < 7);
    controller_clone_alloc(0x800, run_descending_projectile)->field680 = (u32)g_current_controller;
    actor_step_with_partner(-512, 512);
    g_current_controller->action = 0;
    controller_wait(24);
    actor_remove_attachments();
    controller_wait(3);
    animation_select_second_phase(0x42);
    animation_play_phase(4);
    animation_select_stream(0, 0);
}
void shinnok_trailing_attack(void)
{
    Actor *a = g_current_controller->actor;
    int i = 0;
    actor_clear_motion(a);
    g_current_controller->action = 0x21;
    animation_select_stream(1, 7);
    do {
        animation_advance((byte *)a);
        controller_wait(3);
    } while (++i < 4);
    animation_advance((byte *)a);
    gameplay_sfx_wrapper(0x1e3, 0, sfx_pan_from_view());
    controller_clone_alloc(0x800, run_trailing_projectile);
    controller_wait(40);
    g_current_controller->action = 0;
    controller_wait(40);
    animation_select_second_phase(0x48);
    animation_play_phase(3);
    animation_select_stream(0, 0);
}
void action_begin_special(Actor *a)
{
    actor_clear_motion(a);
    actor_face_opponent(a);
    a->flags |= 4;
    fighter_show_in_front();
    g_current_controller->control_flags |= 0x10;
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
}
void special_ice_finish(void)
{
    special_lock = 0;
    action_exit(g_current_controller->actor);
}
void special_ice_point_blank(void)
{
    Actor *updated;
    Actor *other = (Actor *)g_current_controller->args[6],
          *saved = g_current_controller->actor;
    g_current_controller->actor = other;
    animation_advance((byte *)other);
    g_current_controller->actor = saved;
    saved->tag = 0x700;
    if ((u16)strike_query(strike_lists_by_kind[g_current_controller->actor->kind]->strike24, 0) ==
        0x4000) {
        g_current_controller->actor->tag = 0;
        controller_wait(2);
        return;
    }
    g_current_controller->actor->tag = 0;
    updated = (Actor *)g_current_controller->args[6];
    g_current_controller->actor = updated;
    updated->flags |= 0x20;
    g_current_controller->actor = saved;
    launch_staged_projectile(special_ice_impact_process);
    animation_advance((byte *)g_current_controller->actor);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5);
    special_ice_finish();
}
void special_ice_shower(void)
{
    Actor *a = g_current_controller->actor;
    action_begin_by_mode(1, 6, 0, a);
    animation_play_secondary(3, 0);
    animation_play_phase(2);
    launch_staged_projectile(special_ice_shower_projectile);
    animation_play_phase(3);
    actor_setup_1(3, 0);
    action_exit(a);
}
