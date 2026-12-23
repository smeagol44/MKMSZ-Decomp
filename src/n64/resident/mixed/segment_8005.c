/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
#include "paired_animation.h"
#include "experience.h"
extern void reaction_push_attacker_from_corner(int threshold);
extern void fighter_land_knockdown(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void monk_drop_weapon(Actor *);
extern void grunt_drop_weapon(Actor *);
extern void reaction_preamble(int, int, int, int);
extern void hit_spawn_blood(void);
extern void animation_play_primary(u16 ticks, short index);
extern void animation_start_primary(short index);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void reaction_run_light_stagger(void);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void reaction_run_launch(void);
extern void camera_shake_one_tick(void);
extern void history_push_attack(void);
extern void sfx_play_hit_7_or_8(void);
extern void sfx_play_hit_5_or_6(void);
extern void reaction_push_corner_after_one_hit(void);
extern void reaction_block_stun(int, int);
extern void sfx_play_block(void);
extern void reaction_block_shake(int, int, int);
extern void reaction_push_corner_after_one_block(void);
extern void reaction_block_standard(int value);
extern void reaction_push_attacker_velocity(void);
extern u16 field_802E82B0;
extern void animation_seek_before_terminator(void);
extern void reaction_air_low_launch(void);

extern void reaction_push_corner_after_three_blocks(void);
extern int controller_opponent_side(Controller *);
extern void hit_blood_start(void);
extern void emit_particles_at_owner(void);
extern void fighter_get_up(int);
extern void reaction_limit_streak_5_3(void);
extern void reaction_light_hit_airborne(void);
extern void fighter_land_vertical_jump(void);
extern void fighter_show_floor_impact(void);
extern void actor_flip_facing(byte *actor);
extern void actor_prioritize_current_draw(void);

extern void throw_victim_slide_out(void);

void reaction_air_launch_get_up(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_push_attacker_from_corner(3);
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x32666, -0x5A3D7, 0x7851, 5, 0x1E);
    fighter_land_knockdown();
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

void reaction_heavy_stumble(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void reaction_delayed_push_back(void)
{
    reaction_preamble(0, 0, 0, 0);
    controller_wait(4);
    monk_drop_weapon(g_current_controller->actor);
    animation_play_primary(6U, 0x20);
    action_exit(g_current_controller->actor);
}

void reaction_lie_and_wait(void)
{
    reaction_preamble(0, 0, 1, 0);
    animation_start_primary(0x1E);
    controller_wait(4);
    animation_advance((byte *) g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *) g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *) g_current_controller->actor);
    controller_wait(0x2EE0);
    action_exit(g_current_controller->actor);
}

void reaction_airborne_launch(void)
{
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, 0, 0, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x64CCC, -0xB47AE, 0x8EE1, 4, 0x1E);
    fighter_land_hard();
}

void fighter_mark_defeated(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    reaction_preamble(2, 0, 0, 0);
    g_current_controller->action = 0x502;
    action_exit(temp_s0);
}

void reaction_metal_light_stagger(void)
{
    sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_run_light_stagger();
}

void reaction_cry_light_stagger(void)
{
    sfx_play_kind_sound(0x15, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_run_light_stagger();
}

void reaction_light_stagger_second_sound(void)
{
    Actor *temp_v1;

    sfx_play_kind_sound(0x15, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x1CCCC);
    animation_play_primary(4U, 0x1C);
    action_exit(g_current_controller->actor);
}

void reaction_shaking_launch_507(void)
{
    gameplay_sfx_wrapper(0x14, 0, (int) sfx_pan_from_view());
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    camera_shake_one_tick();
    reaction_preamble(0, (int) reaction_airborne_knockdown, 0, 0);
    g_current_controller->action = 0x507;
    reaction_run_launch();
}

void reaction_disarmed_launch(void)
{
    monk_drop_weapon(g_current_controller->actor);
    reaction_preamble(0, 0, 1, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x48000, -0x4B333, 0x7851, 5, 0x1E);
    fighter_land_knockdown();
}

void action_record_for_opponent(u16 arg0)
{
    Controller *temp_s0;
    Controller *temp_v0;

    temp_s0 = g_current_controller;
    temp_v0 = temp_s0->opponent;
    g_current_controller = temp_v0;
    temp_v0->incoming_action = arg0;
    history_push_attack();
    g_current_controller = temp_s0;
}

void reaction_air_low_launch(void)
{
    monk_drop_weapon(g_current_controller->actor);
    sfx_play_hit_5_or_6();
    if (g_current_controller != g_player_controller)
{
        sfx_play_hit_7_or_8();
    }
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x48000, -0x2D1EB, 0x7851, 5, 0x1E);
    fighter_land_knockdown();
}

void reaction_air_knockdown_corner(void)
{
    reaction_push_attacker_from_corner(1);
    monk_drop_weapon(g_current_controller->actor);
    reaction_airborne_knockdown();
}

void reaction_block_push_slot_4(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, (int) reaction_push_corner_after_one_hit);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x48000);
    reaction_block_stun(4, 2);
}

void reaction_block_shake_and_stumble(void)
{
    reaction_preamble(1, 0, 0, 0);
    sfx_play_block();
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x64CCC);
    reaction_block_shake(0xC, 3, 2);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void reaction_block_push_corner_1(void)
{
    sfx_play_block();
    reaction_block_standard((int) reaction_push_corner_after_one_block);
}

void reaction_block_pull(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, 0);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, -0x2B333);
    reaction_block_stun(3, 2);
}

void reaction_block_one_shake(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, (int) reaction_push_corner_after_one_hit);
    reaction_block_stun(1, 2);
}

void reaction_block_one_shake_silent(void)
{
    reaction_preamble(1, 0, 0, (int) reaction_push_corner_after_one_hit);
    reaction_block_stun(1, 2);
}

void reaction_block_two_shakes(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, (int) &reaction_push_attacker_velocity);
    reaction_block_stun(2, 2);
}

void fighter_park_for_other_class(void)
{
    Actor *temp_v0;

    if (((field_802E82B0 != 0) & (field_802E82B0 != 3)) && (field_802E82B0 != g_current_controller->type))
{
        temp_v0 = g_current_controller->actor;
        temp_v0->flags &= ~0x10;
loop_3:
        controller_wait(0x40);
        goto loop_3;
    }
}

void animation_play_primary_backward(int arg0, short arg1)
{
    byte *temp_v0;

    animation_select_stream(0U, arg1);
    g_current_controller->args[6] = (u32) (g_current_controller->stream - 4);
    animation_seek_before_terminator();
    g_current_controller->stream -= 4;
    do {
        animation_advance((byte *) g_current_controller->actor);
        controller_wait(arg0 & 0xFFFF);
        temp_v0 = g_current_controller->stream - 8;
        g_current_controller->stream = temp_v0;
    } while (temp_v0 != g_current_controller->args[6]);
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

void reaction_held_stagger(void)
{
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    animation_select_stream(0U, 0x1C);
    g_current_controller->args[6] = (u32) g_current_controller->stream;
    g_current_controller->stream += 0xC;
    animation_advance((byte *) g_current_controller->actor);
    controller_wait(3);
    g_current_controller->stream = (byte *) g_current_controller->args[6];
    animation_play_phase(4U);
    action_exit(g_current_controller->actor);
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

void fighter_play_hit_frame_and_exit(void)
{
    animation_select_stream(0U, 0x1C);
    g_current_controller->stream += 4;
    animation_play_phase(4U);
    controller_wait(8);
    action_exit(g_current_controller->actor);
}

void action_play_counted_sequence(void)
{
    g_current_controller->action = 0x620;
    animation_select_stream(0U, 0x25);
    animation_advance_counted(5, 0x10);
    action_exit(g_current_controller->actor);
}

void reaction_block_long_push(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, (int) reaction_push_corner_after_one_block);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x44666);
    reaction_block_stun(3, 2);
}

void reaction_block_hard_push(void)
{
    reaction_preamble(1, 0, 0, (int) reaction_push_corner_after_one_block);
    sfx_play_block();
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x52CCC);
    reaction_block_stun(3, 3);
}

void reaction_block_push_corner_a(void)
{
    reaction_preamble(1, (int) reaction_airborne_knockdown, 0, (int) reaction_push_corner_after_one_block);
    sfx_play_block();
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    reaction_block_stun(3, 2);
}

void reaction_block_push_corner_b(void)
{
    reaction_preamble(1, (int) reaction_airborne_knockdown, 0, (int) reaction_push_corner_after_one_block);
    sfx_play_block();
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    reaction_block_stun(3, 2);
}

void reaction_block_push_corner_3(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, (int) reaction_push_corner_after_three_blocks);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    reaction_block_stun(3, 2);
}

void reaction_block_stumble(void)
{
    sfx_play_block();
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void reaction_metal_launch(void)
{
    sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    reaction_preamble(0, 0, 1, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x39999, -0x5A3D7, 0x8EE1, 5, 0x1E);
    fighter_land_knockdown();
}

void reaction_metal_launch_toward(void)
{
    sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    reaction_preamble(0, 0, 1, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, -0x39999, -0x5A3D7, 0x8EE1, 5, 0x1E);
    fighter_land_knockdown();
}

void reaction_burst_slow_push(void)
{
    Actor *temp_s1;
    Controller *controller;
    int var_s0;

    temp_s1 = g_current_controller->actor;
    controller = controller_clone_alloc(0x100, emit_particles_at_owner);
    var_s0 = 0;
    controller->field680 = 0xA;
    controller->field684 = g_player_controller;
    sfx_play_random_sound(0x154, 3, 0, sfx_pan_from_view());
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    animation_select_stream(0U, 0x20);
    actor_set_velocity_from_opponent(g_current_controller, temp_s1, 0x10000);
    do {
        animation_advance((byte *) temp_s1);
        controller_wait(5);
        var_s0 += 1;
    } while (var_s0 < 0xC);
    actor_clear_motion(temp_s1);
    action_exit(temp_s1);
}

void reaction_rising_launch(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    camera_shake_one_tick();
    actor_set_velocity_from_opponent(g_current_controller, temp_s0, 0x60000);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0xD, -0xA570A, 0x8EE1, 5, 0x1E);
    camera_shake_one_tick();
    fighter_land_knockdown();
}

void reaction_bloody_stumble(void)
{
    if (g_current_controller->opponent_actor->kind == 0xE)
{
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    }
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void reaction_stumble_with_cry(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void reaction_shake_push_then_stumble(void)
{
    if (g_current_controller->opponent_actor->kind == 0xF)
{
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    }
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    camera_shake_one_tick();
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x39999);
    animation_play_primary(4U, 0x1D);
    g_current_controller->arg0 = 0x2B333;
    reaction_stumble();
}

void reaction_hard_push_then_stumble(void)
{
    if (g_current_controller->opponent_actor->kind == 0xF)
{
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    }
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y + 0x2800;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x56666);
    animation_play_primary(4U, 0x1D);
    g_current_controller->arg0 = 0x1CCCC;
    reaction_stumble();
}

void reaction_ground_pound_push(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x28000);
    animation_play_primary(4U, 0x20);
    action_exit(temp_s0);
}

void reaction_slam_and_bounce(void)
{
    reaction_preamble(0, 0, 1, 0);
    sfx_play_kind_sound(0x10, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0xACCCC, 0x4B333, 0x7851, 5, 0x1E);
    camera_shake_one_tick();
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x48000, -0x5A3D7, 0x7851, 5, 0x4A);
    fighter_get_up(0x21);
}

void reaction_shake_and_stumble(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    camera_shake_one_tick();
    g_current_controller->arg0 = 0x2B333;
    reaction_stumble();
}

void reaction_bloody_launch(void)
{
    sfx_play_kind_sound(0x10, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    camera_shake_one_tick();
    reaction_preamble(0, 0, 2, (int) reaction_push_corner_after_one_hit);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x56666, -0x875C2, 0x8EE1, 5, 0x1E);
    fighter_land_knockdown();
}

void reaction_bloody_light_hit(void)
{
    reaction_preamble(0, (int) &reaction_light_hit_airborne, 0, (int) reaction_limit_streak_5_3);
    sfx_play_random_kind_sound(0x13, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y + 0x2800;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    animation_play_primary(4U, 0x1D);
    action_exit(g_current_controller->actor);
}

void reaction_pulled_over_attacker(void)
{
    camera_shake_one_tick();
    sfx_play_random_kind_sound(0x13, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, 0, 1, 0);
    g_current_controller->action = 0x61E;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, -0x32666, -0x7851E, 0x5A3D, 4, 0x2E);
    g_current_controller->action = 0;
    fighter_land_knockdown();
}

void reaction_shaking_launch(void)
{
    gameplay_sfx_wrapper(0x1E5, 0, (int) sfx_pan_from_view());
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    camera_shake_one_tick();
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x48000, -0x4B333, 0x6947, 5, 0x1E);
    camera_shake_one_tick();
    fighter_land_hard();
}

void fighter_drop_from_air_and_exit(void)
{
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, 0x168F5, 0x7851, 0xFFF, -1);
    fighter_land_vertical_jump();
    action_exit(g_current_controller->actor);
}

void fighter_bounce_and_land(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    fighter_show_floor_impact();
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(temp_s0, 0x2B333, -0x5A3D7, 0x7851, 4, -1);
    fighter_land_knockdown();
}

void throw_player(void)
{
    Actor *temp_a0;
    Actor *temp_a0_2;
    Actor *temp_s1;
    Actor *temp_s2;
    Actor *temp_v1;
    Controller *controller;

    temp_s1 = g_current_controller->actor;
    award_scaled_experience(throw_victim, 0xC);
    controller = g_current_controller;
    temp_s2 = controller->actor;
    temp_a0 = throw_victim->actor;
    g_current_controller = throw_victim;
    throw_victim->actor = temp_a0;
    monk_drop_weapon(temp_a0);
    grunt_drop_weapon(g_current_controller->actor);
    g_current_controller = controller;
    controller->actor = temp_s2;
    throw_prepare_ground_pair(temp_s1);
    temp_v1 = throw_victim->actor;
    temp_v1->flags |= 0x8000;
    animation_play_throw_start(3U);
    controller_wait(3);
    animation_step_pair();
    controller_wait(8);
    temp_a0_2 = throw_victim->actor;
    temp_a0_2->flags &= 0xFFFF7FFF;
    actor_prioritize_current_draw();
    animation_step_pair();
    controller_wait(4);
    animation_step_pair();
    controller_wait(4);
    animation_step_pair();
    controller_wait(4);
    animation_step_pair();
    throw_release_partner(throw_victim_slide_out);
    controller_wait(2);
    animation_advance((byte *) temp_s1);
    controller_wait(4);
    animation_advance((byte *) temp_s1);
    controller_wait(0x1E);
    animation_play_phase(4U);
    actor_flip_facing((byte *) temp_s1);
    action_exit(temp_s1);
}
