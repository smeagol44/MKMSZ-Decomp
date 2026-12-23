#include "action_calls.h"
#include "damage.h"
#include "paired_animation.h"

extern void actor_prioritize_current_draw(void);
extern void actor_flip_facing(byte *), camera_shake_one_tick(void), fighter_land_knockdown(void);
extern void emit_particles_at_owner(void);
extern void sfx_play_random_sound(int, int, int, signed char), animation_seek_before_terminator(void);
extern void player_set_horizontal_velocity(byte *, u32);
extern short separation_pause;
void throw_victim_slide_out(void), throw_victim_launch_15(void), throw_victim_launch_40_short(void);
void throw_victim_launch_30(void), throw_victim_launch_40(void);

void throw_pause_after_first_pose(void)
{
    Actor *actor = g_current_controller->actor;
    throw_prepare_ground_pair(actor);
    player_actor->flags |= 0x80;
    animation_play_throw_start(3);
    controller_wait(3);
    animation_step_pair();
    controller_wait(8);
    actor_prioritize_current_draw();
    animation_play_paired_phase(6);
    player_actor->flags &= ~0x80;
    throw_release_partner(throw_victim_launch_30);
    controller_wait(0xC);
    animation_advance((byte *)actor);
    controller_wait(5);
    actor_flip_facing((byte *)actor);
    action_exit(actor);
}

void throw_grunt_1(void)
{
    Actor *actor = g_current_controller->actor;
    throw_prepare_ground_pair(actor);
    animation_play_throw_start(3);
    actor_prioritize_current_draw();
    controller_wait(3);
    animation_play_paired_phase(6);
    throw_release_partner(throw_victim_launch_30);
    controller_wait(0x1E);
    animation_play_phase(3);
    actor_flip_facing((byte *)actor);
    action_exit(actor);
}

void throw_fire_god(void)
{
    Actor *actor = g_current_controller->actor;
    Controller *child;
    throw_prepare_ground_pair(actor);
    sfx_play_random_sound(0x14B, 2, 0, sfx_pan_from_view());
    animation_play_throw_start(3U);
    controller_wait(3);
    child = controller_clone_alloc(0x100, emit_particles_at_owner);
    child->field680 = 8;
    child->field684 = g_player_controller;
    animation_step_pair();
    controller_wait(8);
    actor_prioritize_current_draw();
    animation_play_paired_phase(4);
    throw_release_partner(throw_victim_launch_40_short);
    controller_wait(0x1E);
    animation_play_phase(3U);
    actor_flip_facing((byte *)actor);
    action_exit(actor);
}

void throw_assassin_1(void)
{
    Actor *actor = g_current_controller->actor;
    throw_prepare_ground_pair(actor);
    player_actor->flags |= 0x80;
    animation_play_throw_start(3);
    controller_wait(3);
    animation_step_pair();
    controller_wait(8);
    actor_prioritize_current_draw();
    animation_play_paired_phase(7);
    player_actor->flags &= ~0x80;
    throw_release_partner(throw_victim_launch_30);
    animation_advance((byte *)actor);
    controller_wait(5);
    action_exit(actor);
}

void throw_undead_scorpion(void)
{
    Actor *actor = g_current_controller->actor;
    throw_prepare_ground_pair(actor);
    player_actor->flags |= 0x80;
    animation_play_throw_start(3);
    controller_wait(4);
    animation_step_pair();
    actor_prioritize_current_draw();
    animation_play_paired_phase(4);
    player_actor->flags &= ~0x80;
    throw_release_partner(throw_victim_slide_out);
    animation_play_phase(4);
    actor_flip_facing((byte *)actor);
    action_exit(actor);
}

void throw_quan_chi(void)
{
    Actor *actor = g_current_controller->actor;
    throw_prepare_ground_pair(actor);
    animation_play_throw_start(3);
    actor_prioritize_current_draw();
    controller_wait(3);
    animation_play_paired_phase(4);
    controller_wait(0x14);
    animation_play_paired_phase(4);
    throw_release_partner(throw_victim_launch_40);
    controller_wait(0x1E);
    animation_play_phase(3);
    actor_flip_facing((byte *)actor);
    action_exit(actor);
}

void throw_assassin_2(void)
{
    Actor *actor = g_current_controller->actor;
    throw_prepare_ground_pair(actor);
    player_actor->flags |= 0x80;
    animation_play_throw_start(2);
    actor_prioritize_current_draw();
    animation_play_paired_phase(6);
    player_actor->flags &= ~0x80;
    throw_release_partner(throw_victim_launch_30);
    controller_wait(0x1E);
    animation_play_phase(3);
    actor_flip_facing((byte *)actor);
    action_exit(actor);
}

void throw_victim_slide_out(void)
{
    u16 damage = 30;
    Actor *actor = g_current_controller->actor;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(actor, 0x9E666, -0xE199, 0x9666, 0xFFF, -1);
    controller_apply_damage(g_current_controller, &damage);
    actor_flip_facing((byte *)actor);
    separation_pause = 0;
    g_current_controller->action = 0x304;
    fighter_land_knockdown();
}

void throw_victim_launch_15(void)
{
    u16 damage = 15;
    Actor *actor = g_current_controller->actor;
    gameplay_sfx_wrapper(16, 0, sfx_pan_from_view());
    gameplay_sfx_wrapper(35, 0, sfx_pan_from_view());
    camera_shake_one_tick();
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(actor, 0x56666, -0x5A3D7, 0x7851, 0xFFF, -1);
    controller_apply_damage(g_current_controller, &damage);
    actor_flip_facing((byte *)actor);
    separation_pause = 0;
    fighter_land_knockdown();
}

void throw_victim_launch_40_short(void)
{
    u16 damage = 40;
    Actor *actor = g_current_controller->actor;
    gameplay_sfx_wrapper(16, 0, sfx_pan_from_view());
    gameplay_sfx_wrapper(35, 0, sfx_pan_from_view());
    camera_shake_one_tick();
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(actor, 0x48000, -0x5A3D7, 0x7851, 0xFFF, -1);
    controller_apply_damage(g_current_controller, &damage);
    actor_flip_facing((byte *)actor);
    separation_pause = 0;
    fighter_land_knockdown();
}

void throw_victim_launch_30(void)
{
    u16 damage = 30;
    Actor *actor = g_current_controller->actor;
    gameplay_sfx_wrapper(16, 0, sfx_pan_from_view());
    gameplay_sfx_wrapper(35, 0, sfx_pan_from_view());
    camera_shake_one_tick();
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(actor, 0x48000, -0x3C28F, 0x7851, 0xFFF, -1);
    controller_apply_damage(g_current_controller, &damage);
    actor_flip_facing((byte *)actor);
    separation_pause = 0;
    fighter_land_knockdown();
}

void throw_victim_launch_40(void)
{
    u16 damage = 40;
    Actor *actor = g_current_controller->actor;
    gameplay_sfx_wrapper(16, 0, sfx_pan_from_view());
    gameplay_sfx_wrapper(35, 0, sfx_pan_from_view());
    camera_shake_one_tick();
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(actor, 0x56666, -0x5A3D7, 0x7851, 0xFFF, -1);
    controller_apply_damage(g_current_controller, &damage);
    actor_flip_facing((byte *)actor);
    separation_pause = 0;
    fighter_land_knockdown();
}

void fighter_show_last_get_up_frame(void)
{
    animation_select_stream(0, 30);
    animation_seek_before_terminator();
    animation_advance((byte *)g_current_controller->actor);
}

void throw_copy_velocity_to_staged_actor(Actor *source)
{
    Controller *c = g_current_controller;
    ((Actor *)c->args[6])->velocity_x = source->velocity_x;
    ((Actor *)c->args[6])->velocity_y = source->velocity_y;
    player_set_horizontal_velocity((byte *)c->args[6], source->velocity_x);
}
