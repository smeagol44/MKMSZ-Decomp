#include "action_calls.h"
#include "damage.h"
#include "motion_status.h"
#include "paired_animation.h"
extern void reaction_preamble(int, int, int, int), actor_set_velocity_from_opponent(Controller *, Actor *, int),
    animation_play_primary(u16, short);
extern int fighter_wall_behind(Controller *, int, int), controller_is_player(void),
    controller_test_back_input(Controller *);
extern void action_pushback_process(void), reaction_block_return(void),
    actor_align_animation_helper(Actor *, Actor *);
extern void monk_drop_weapon(Actor *), grunt_drop_weapon(Actor *), reaction_knockdown(void),
    reaction_reset_victim(void), actor_face_x(Actor *, u32);
extern int palette_acquire(byte *, short, short);
extern void palette_release(short), texture_release(int);
extern byte *pickup_resources, field_800B1358[];
extern int field_800B8CE0;
typedef struct {
    u16 count;
    byte pad2[6];
} CounterView;
extern CounterView field_801AE724[];
extern void fighter_play_landing_sound(void), fighter_check_defeat(void), fighter_get_up(int), actor_apply_normal_palette(void),
    fighter_land_knockdown(void);
extern void special_ice_impact(void);
void reaction_run_light_stagger(void)
{
    reaction_preamble(0, (int)reaction_airborne_knockdown, 0, 0);
    g_current_controller->actor->flags |= 4;
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x1cccc);
    animation_play_primary(4, 28);
    action_exit(g_current_controller->actor);
}
void reaction_push_attacker_from_corner(int threshold)
{
    int limit = 130;
    if (g_current_controller->actor->kind == 11) limit = 260;
    if ((u16)fighter_wall_behind(g_current_controller, limit, 0) == 0x8000 &&
        g_current_controller->combo_hits >= (u32)(u16)threshold)
        install_action(g_current_controller->opponent, action_pushback_process);
}
void reaction_limit_hit_streak(int first, int second)
{
    int threshold = second;
    if ((u16)controller_is_player() == 0x8000 && controller_test_back_input(g_current_controller) == 0x4000)
        threshold = first;
    if (g_current_controller->hit_streak >= (u32)(u16)threshold) {
        if ((u16)fighter_wall_behind(g_current_controller, 130, 0) == 0x4000) {
            g_current_controller->arg0 = 0x34333;
            reaction_stumble();
            return;
        }
        actor_restart_linked_action(0, action_pushback_process);
        reaction_block_return();
    }
}
void throw_copy_velocity_to_partner(void)
{
    Controller *c = g_current_controller;
    Actor *other = c->attachment;
    if (other) {
        other->velocity_x = c->actor->velocity_x;
        other->velocity_y = c->actor->velocity_y;
        actor_align_animation_helper(c->actor, other);
    }
}
void reaction_airborne_knockdown(void)
{
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    reaction_knockdown();
}
void reaction_stumble(void)
{
    monk_drop_weapon(g_current_controller->actor);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor,
                  g_current_controller->arg0);
    animation_play_primary(6, 32);
    action_exit(g_current_controller->actor);
}
void reaction_begin_facing_x(void)
{
    Actor *a = g_current_controller->actor;
    reaction_reset_victim();
    actor_face_x(a, g_current_controller->args[6]);
}
void reaction_hold_block_frame(int duration)
{
    animation_advance((byte *)g_current_controller->actor);
    g_current_controller->field6DE = 18;
    controller_wait((u16)duration);
    g_current_controller->field6DE = 0;
}
void fighter_fall_and_recover(void)
{
    grunt_drop_weapon(g_current_controller->actor);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, 0, 0x7851, 5, 30);
    if (g_current_controller->actor->kind != 29) fighter_land_hard();
}
void fighter_dissolve_after_defeat(void)
{
    Actor *a = g_current_controller->actor;
    short palette;
    controller_wait(60);
    palette = palette_acquire(field_800B1358, 256, 0);
    a->palette = palette - 128;
    a->base = pickup_resources;
    g_current_controller->stream = pickup_resources + *(int *)(pickup_resources + 40);
    gameplay_sfx_wrapper(71, 0, sfx_pan_from_view());
    animation_play_phase(6);
    field_801AE724[a->spawn_slot].count--;
    palette_release(palette);
    actor_list_remove(a, &active_actors);
    controller_exit_current();
}
void fighter_land_hard(void)
{
    fighter_play_landing_sound();
    animation_select_second_phase(30);
    animation_play_phase(4);
    controller_wait(3);
    if (g_current_controller == g_player_controller && !g_current_controller->health) {
        g_current_controller->action = 0x509;
        action_exit(player_actor);
    }
    fighter_check_defeat();
    fighter_get_up(0x21);
}
void reaction_thaw(void)
{
    g_current_controller->actor->render |= 0x1000;
    g_current_controller->freeze_count = 0;
    actor_apply_normal_palette();
    if (controller_motion_status(g_current_controller->actor) == MOTION_STATUS_CLEAR) {
        action_exit(g_current_controller->actor);
        return;
    }
    g_current_controller->action = 0x503;
    grunt_drop_weapon(g_current_controller->actor);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, 0xf0a3, 0x7851, 5, 30);
    fighter_land_knockdown();
}
void reaction_push_corner_by_streak(int threshold)
{
    u16 saved = g_current_controller->combo_hits;
    g_current_controller->combo_hits = g_current_controller->hit_streak;
    reaction_push_attacker_from_corner((u16)threshold);
    g_current_controller->combo_hits = saved;
}
void fighter_wait_for_opponent_action(void)
{
    g_current_controller->args[7] = controller_other_player_action(g_current_controller);
    do {
        g_current_controller->field6DE = 10;
        controller_wait(2);
        g_current_controller->field6DE = 0;
    } while (controller_other_player_action(g_current_controller) == g_current_controller->args[7]);
}
void special_ice_clone_shatter(void)
{
    g_current_controller->arg0 = g_current_controller->actor->x;
    g_current_controller->arg1 =
        (struct Pickup *)((u32)g_current_controller->actor->y + 0x5000);
    g_current_controller->args[0] = g_current_controller->actor->z;
    controller_clone_alloc(0x100, special_ice_impact);
    controller_wait(6);
    texture_release(field_800B8CE0);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

extern void actor_prioritize_current_draw(void);
extern void camera_shake_one_tick(void);
extern void throw_victim_launch_15(void), actor_flip_facing(byte *);
extern void pad_schedule_pulses(short, short, short, short, u16, u16, u16, u16);
void throw_hulk_monk_slams(void)
{
    u16 damage;
    Actor *a = g_current_controller->actor;
    throw_prepare_ground_pair(a);
    player_actor->flags |= 0x80;
    animation_play_throw_start(3);
    controller_wait(3);
    animation_step_pair();
    controller_wait(8);
    actor_prioritize_current_draw();
    animation_play_paired_phase(5);
    gameplay_sfx_wrapper(16, 0, sfx_pan_from_view());
    gameplay_sfx_wrapper(35, 0, sfx_pan_from_view());
    if (g_current_controller == g_player_controller) pad_schedule_pulses(25, 30, 15, 3, 0, 6, 5, 6);
    damage = 15;
    controller_apply_damage(g_player_controller, &damage);
    camera_shake_one_tick();
    animation_play_paired_phase(5);
    gameplay_sfx_wrapper(16, 0, sfx_pan_from_view());
    gameplay_sfx_wrapper(35, 0, sfx_pan_from_view());
    if (g_current_controller == g_player_controller) pad_schedule_pulses(25, 30, 15, 3, 0, 6, 5, 6);
    damage = 15;
    controller_apply_damage(g_player_controller, &damage);
    camera_shake_one_tick();
    animation_play_paired_phase(5);
    player_actor->flags &= ~0x80;
    throw_release_partner(throw_victim_launch_15);
    controller_wait(12);
    animation_advance((byte *)a);
    controller_wait(5);
    actor_flip_facing((byte *)a);
    action_exit(a);
}
void throw_hold_partner(short action)
{
    g_current_controller->action = action;
    actor_restart_linked_action(1, throw_wait_for_action_change);
    g_current_controller->opponent->args[7] = (u16)action;
}
byte *throw_resolve_target_stream(int bank, short index)
{
    Controller *saved = g_current_controller, *target;
    byte *old = throw_victim->stream, *result;
    g_current_controller = throw_victim;
    animation_select_stream(bank, index);
    target = g_current_controller;
    result = target->stream;
    g_current_controller = saved;
    target->stream = old;
    return result;
}
void controller_remove_with_actor(Controller *c)
{
    actor_list_remove(c->actor, &active_actors);
    controller_remove(c);
}

extern void emit_particles_at_owner(void), fire_god_grab_release(void), sfx_stop_descriptor(int);
extern void fighter_show_in_front(void), animation_skip_phase(void);

void fire_god_grab(void)
{
    u16 damage = 30;
    Controller *child;
    int pass, step;
    throw_victim = g_player_controller;
    pass = 0;
    throw_prepare_ground_pair(g_current_controller->actor);
    g_current_controller->args[7] = (u32)throw_resolve_target_stream(1, 10);
    controller_apply_damage(g_player_controller, &damage);
    sfx_play_kind_sound(11, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    gameplay_sfx_wrapper(0x144, 0, sfx_pan_from_view());
    animation_select_stream(1, 0);
    animation_play_phase(3);
    controller_wait(3);
    fighter_show_in_front();
    animation_play_paired_phase(7);
    g_current_controller->args[7] = (u32)throw_resolve_target_stream(0, 32) + 28;
    gameplay_sfx_wrapper(0x15E, 0, sfx_pan_from_view());
    child = controller_clone_alloc(0x100, emit_particles_at_owner);
    child->field680 = 20;
    child->field684 = g_player_controller;
    do {
        animation_select_stream(1, 0);
        step = 0;
        animation_skip_phase();
        animation_skip_phase();
        do {
            step++;
            animation_step_pair();
            controller_wait(7);
        } while (step < 5);
        pass++;
    } while (pass < 3);
    throw_release_partner(fire_god_grab_release);
    controller_wait(30);
    sfx_stop_descriptor(0x144);
    animation_play_phase(8);
    controller_wait(30);
}

extern void sfx_play_block(void), reaction_block_shake(int, int, int);

void reaction_block_projectile_burst(void)
{
    Controller *child;
    reaction_preamble(1, 0, 0, 0);
    sfx_play_block();
    child = controller_clone_alloc(0x100, emit_particles_at_owner);
    child->field680 = 5;
    child->field684 = g_player_controller;
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x64CCC);
    reaction_block_shake(12, 3, 2);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

#include "restart.h"
extern void reaction_knockdown_back(void), reaction_knockdown_off_ledge(void), reaction_sweep_fall(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern int texture_acquire(short, short);
extern void enemy_poll_reactions(void);
extern void effect_play_at_copied_position(void);

void reaction_sweep(void)
{
    if (g_current_controller->actor->kind == 8 ||
        (g_current_controller != g_player_controller && !g_current_controller->health)) {
        RESUME_WITH_TARGET(reaction_knockdown_back);
    }
    if (g_current_controller->action == 0x30F) {
        RESUME_WITH_TARGET(reaction_knockdown_off_ledge);
    }
    if (g_current_controller->opponent_actor->kind == 15)
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    else
        sfx_play_random_sound(3, 2, 0, sfx_pan_from_view());
    sfx_play_kind_sound(9, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 2, 0);
    RESUME_WITH_TARGET(reaction_sweep_fall);
}

void reaction_sweep_fall(void)
{
    if (g_current_controller->actor->kind == 11) {
        int texture = texture_acquire(64, 64);
        if (texture > 0) {
            g_current_controller->arg0 = g_current_controller->actor->x;
            g_current_controller->arg1 = (struct Pickup *)g_current_controller->actor->y;
            g_current_controller->args[0] = g_current_controller->actor->z;
            g_current_controller->args[1] = 16;
            g_current_controller->args[2] = 3;
            g_current_controller->args[3] = 1;
            g_current_controller->args[4] = texture;
            controller_clone_alloc(0x100, effect_play_at_copied_position);
            g_current_controller->args[1] = 0;
            controller_clone_alloc(0x100, effect_play_at_copied_position);
        }
    }
    animation_play_primary(5, 31);
    fighter_play_landing_sound();
    if ((u16)controller_is_player() == 0x4000) {
        g_current_controller->last_reacted_action = 0;
        if (g_current_controller->actor->kind == 11) {
            animation_play_phase(3);
            action_exit(g_current_controller->actor);
        }
        enemy_poll_reactions();
        controller_wait(1);
        enemy_poll_reactions();
        controller_wait(1);
        enemy_poll_reactions();
        controller_wait(1);
    } else {
        animation_play_phase(4);
    }
    fighter_check_defeat();
    fighter_get_up(34);
}

extern void sfx_play_random_kind_sound(int, int, int, int, int);

void reaction_knockdown_back(void)
{
    Actor *actor = g_current_controller->actor;
    monk_drop_weapon(actor);
    grunt_drop_weapon(g_current_controller->actor);
    sfx_play_random_kind_sound(19, 2, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_kind_sound(9, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, 0, 2, 0);
    g_current_controller->action = 0x50B;
    actor_set_velocity_from_opponent(g_current_controller, actor, 0x39999);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(actor, 0x32666, -0x5A3D7, 0x5A3D, 4, 30);
    fighter_land_knockdown();
}

void reaction_knockdown_off_ledge(void)
{
    Controller *c = g_current_controller;
    Actor *actor = c->actor;
    if (actor->held_floor) {
        actor->held_floor = 0;
        c->actor->y += 0x800;
        c->actor->previous_y += 0x800;
    }
    sfx_play_random_kind_sound(19, 2, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_kind_sound(9, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    {
        Controller *current = g_current_controller;
        int x = actor->x;
        current->args[6] = actor->render & 0x10 ? x - 1 : x + 1;
    }
    reaction_preamble(2, 0, 0, 0);
    actor->flags |= 0x100;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(actor, 0x59999, -0x5A3D7, 0x5A3D, 4, 30);
    fighter_land_knockdown();
}

extern byte *debris_effect_file;

/* The clone copies x, y and z through slots +6F4, +6F8 and +6FC.
 * The middle word carries a pickup pointer in other processes. */
void effect_play_at_copied_position(void)
{
    /* Materialize the offset before the base load, as required by this schedule. */
    register u32 offset __asm__("$4") = 0x8738;
    int palette = palette_acquire(debris_effect_file + offset, 256, 0);
    actor_from_selector((u32 *)debris_effect_file + g_current_controller->args[2], 0,
                        debris_effect_file, 1);
    g_current_controller->actor->texture_copy = g_current_controller->args[4];
    g_current_controller->actor->x = g_current_controller->arg0;
    g_current_controller->actor->y = (int)g_current_controller->arg1;
    g_current_controller->actor->z = g_current_controller->args[0];
    g_current_controller->floor_y = 0;
    g_current_controller->actor->path_id = 0;
    g_current_controller->actor->velocity_x = 0;
    g_current_controller->actor->velocity_y = 0;
    g_current_controller->actor->render = g_current_controller->args[1] | 0x1040;
    g_current_controller->actor->flags = 2;
    g_current_controller->actor->body_height = 0;
    g_current_controller->actor->palette = palette - 128;
    g_current_controller->actor->acceleration_y = 0x7851;
    g_current_controller->actor->flags |= 0x2000;
    actor_list_insert(g_current_controller->actor, &active_actors);
    animation_select_stream(0, (short)g_current_controller->args[2]);
    animation_play_phase(g_current_controller->args[3]);
    texture_release(g_current_controller->args[4]);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
