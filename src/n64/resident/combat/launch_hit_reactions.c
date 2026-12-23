/* Reactions that launch, shake or knock back a fighter. */
#include "action_calls.h"
#include "paired_animation.h"
#include "experience.h"
#include "motion_status.h"
#include "actors.h"

extern void reaction_push_attacker_from_corner(int threshold);
extern void fighter_land_knockdown(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void monk_drop_weapon(Actor *);
extern void grunt_drop_weapon(Actor *);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void reaction_run_light_stagger(void);
extern void reaction_preamble(int, int, int, int);
extern void reaction_run_launch(void);
extern void camera_shake_one_tick(void);
extern void sfx_play_hit_7_or_8(void);
extern void sfx_play_hit_5_or_6(void);
extern void reaction_air_low_launch(void);
extern int controller_opponent_side(Controller *);
extern void hit_blood_start(void);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void emit_particles_at_owner(void);
extern void animation_play_primary(u16 ticks, short index);
extern void fighter_get_up(int);
extern void reaction_push_corner_after_one_hit(void);
extern void reaction_limit_streak_5_3(void);
extern void reaction_light_hit_airborne(void);
extern void fighter_show_floor_impact(void);
extern void blood_start_for_victim(void);
extern void reaction_airborne_knockdown(void);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern signed char sfx_pan_from_view(void);
extern void fighter_land_hard(void);
extern Controller *g_player_controller;
void pad_schedule_pulses(short priority, short b, short c, short d, u16 e, u16 f, u16 g, u16 h);
extern void sfx_play_hit_39_or_40(void);
extern void spawn_knockdown_dust(void);
extern int earth_boss_active;
extern int stage_id;
extern int actor_bottom_fixed(Actor *);
extern int actor_top_fixed(Actor *);
extern void effect_blood_unlimited(void);
extern byte input_map_empty[];
extern void controller_wait(int ticks);
extern byte *animation_select_stream(u16 bank, short index);
extern int animation_advance(byte *);
extern void action_exit(Actor *actor);
#define ABS(x) ((x) < 0 ? -(x) : (x))
extern void actor_prioritize_current_draw(void);
extern void actor_apply_frozen_palette(void);
extern void reaction_reset_victim(void);
extern void sfx_stop_descriptor(int slot);
extern void reaction_thaw(void);
extern void shinnok_amulet(void);

void reaction_moving_object_push(void)
{
    Actor *a = g_current_controller->actor;
    reaction_preamble(2, 0, 0, 0);
    if (a->render & 0x10)
        player_set_horizontal_velocity((byte *)a, 0x4F333);
    else
        player_set_horizontal_velocity((byte *)a, -0x4F333);
    animation_play_primary(6, 32);
    action_exit(a);
}

void reaction_ice_floor_hold(void)
{
    Actor *a = g_current_controller->actor;
    short start = g_current_controller->args[6];
    short i;
    int target = g_current_controller->args[7];
    short flag;
    int d;
    monk_drop_weapon(a);
    grunt_drop_weapon(g_current_controller->actor);
    g_current_controller->args[6] = a->x + ((a->render & 0x10) ? -1 : 1);
    reaction_preamble(2, 0, 0, 0);
    g_current_controller->action = 0x624;
    g_current_controller->combo_hits--;
    if (target < a->x) {
        player_set_horizontal_velocity((byte *)a, 0x7333);
        flag = 0;
    } else {
        player_set_horizontal_velocity((byte *)a, -0x7333);
        flag = 0;
    }
    animation_select_stream(0, 0x20);
    for (i = start; i < 0xBC; i++) {
        d = a->x - target;
        if (ABS(d) > 0x4800) {
            if (d < 0) {
                player_set_horizontal_velocity((byte *)a, 0x7333);
            } else {
                player_set_horizontal_velocity((byte *)a, -0x7333);
            }
        }
        flag ^= 1;
        if (flag && (animation_advance((byte *)a) & 3) == 2) {
            animation_select_stream(0, 0x20);
            animation_advance((byte *)a);
        }
        controller_wait(2);
    }
    action_exit(a);
}

void reaction_moving_model_hit(void)
{
    Actor *actor = g_current_controller->actor;
    reaction_preamble(2, 0, 0, 0);
    gameplay_sfx_wrapper(0x14, 0, sfx_pan_from_view());
    sfx_play_hit_39_or_40();
    if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, 0x39999);
    else
        player_set_horizontal_velocity((byte *)actor, -0x39999);
    g_current_controller->stream = (byte *)g_current_controller->actor->velocity_x;
    g_current_controller->args[6] = actor->x;
    g_current_controller->args[7] = actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    if (g_current_controller->airborne_ticks) {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 13, -0xB47AE, 0x8EE1, 4, 30);
        if (earth_boss_active)
            controller_clone_alloc(0x15, spawn_knockdown_dust);
        fighter_land_hard();
        return;
    }
    animation_play_primary(6, 32);
    action_exit(actor);
}

void reaction_hazard_launch(void)
{
    Actor *actor = g_current_controller->actor;
    reaction_preamble(2, 0, 0, 0);
    gameplay_sfx_wrapper(0x1E, 0, sfx_pan_from_view());
    sfx_play_hit_39_or_40();
    if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, 0x39999);
    else
        player_set_horizontal_velocity((byte *)actor, -0x39999);
    g_current_controller->stream = (byte *)g_current_controller->actor->velocity_x;
    g_current_controller->args[6] = actor->x;
    g_current_controller->args[7] = actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 13, -0xB47AE, 0x8EE1, 4, 30);
    if (earth_boss_active)
        controller_clone_alloc(0x15, spawn_knockdown_dust);
    fighter_land_hard();
}

void reaction_hazard_high_launch(void)
{
    Actor *actor = g_current_controller->actor;
    reaction_preamble(2, 0, 0, 0);
    if (stage_id != 8) {
        gameplay_sfx_wrapper(0xB9, 0, sfx_pan_from_view());
        gameplay_sfx_wrapper(0xA8, 0, sfx_pan_from_view());
    }
    sfx_play_hit_39_or_40();
    if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, 0x56666);
    else
        player_set_horizontal_velocity((byte *)actor, -0x56666);
    if (stage_id == 8) {
        g_current_controller->args[2] = actor->z;
        g_current_controller->args[3] = 15;
        g_current_controller->arg0 = actor_left_fixed(actor);
        g_current_controller->arg1 = (struct Pickup *)actor_right_fixed(actor);
        g_current_controller->args[0] = actor_top_fixed(actor);
        g_current_controller->args[1] = actor_bottom_fixed(actor);
        controller_clone_alloc(0x15, spawn_contact_burst);
    } else {
        g_current_controller->stream = (byte *)g_current_controller->actor->velocity_x;
        g_current_controller->args[6] = actor->x;
        g_current_controller->args[7] = actor->y;
        g_current_controller->arg0 = g_current_controller->actor->z;
        controller_clone_alloc(0x15, hit_blood_start);
    }
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 13, -0xB47AE, 0x8EE1, 4, 30);
    if (earth_boss_active)
        controller_clone_alloc(0x15, spawn_knockdown_dust);
    fighter_land_hard();
}

void reaction_hazard_push_signed(void)
{
    Actor *actor = g_current_controller->actor;
    if (!g_current_controller->health)
        action_exit(actor);
    reaction_preamble(2, 0, 0, 0);
    sfx_play_hit_39_or_40();
    if (controller_motion_status(g_current_controller->actor) == MOTION_STATUS_ACTIVE) {
        if ((int)g_current_controller->args[6] > 0) {
            actor->render |= 0x10;
            player_set_horizontal_velocity((byte *)actor, 0x32666);
        } else {
            actor->render &= ~0x10;
            player_set_horizontal_velocity((byte *)actor, -0x32666);
        }
        g_current_controller->stream = (byte *)g_current_controller->args[6];
        g_current_controller->args[6] = actor->x + (actor->render & 0x10 ? -0x1E00 : 0x1E00);
        g_current_controller->arg0 = actor->z;
        g_current_controller->arg1 = 0;
        g_current_controller->args[0] = 0;
        controller_clone_alloc(0x15, effect_blood_unlimited);
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 13, -0x5A3D7, 0x7851, 5, 30);
        fighter_land_knockdown();
    } else {
        if ((int)g_current_controller->args[6] > 0) {
            actor->render |= 0x10;
            player_set_horizontal_velocity((byte *)actor, 0x1CCCC);
        } else {
            actor->render &= ~0x10;
            player_set_horizontal_velocity((byte *)actor, -0x1CCCC);
        }
        g_current_controller->stream = (byte *)g_current_controller->args[6];
        g_current_controller->args[6] = actor->x + (actor->render & 0x10 ? -0x1E00 : 0x1E00);
        g_current_controller->arg0 = actor->z;
        g_current_controller->arg1 = 0;
        g_current_controller->args[0] = 0;
        controller_clone_alloc(0x15, effect_blood_unlimited);
        animation_play_primary(4, 32);
    }
    action_exit(actor);
}

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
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

void reaction_shaking_rise(void)
{
    Actor *temp_v1;

    sfx_play_random_sound(0xF4, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    camera_shake_one_tick();
    reaction_preamble(0, 0, 4, 0);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 0x800;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x24000, -0xF0A3D, 0x8EE1, 4, 0x1E);
    fighter_land_hard();
}

void reaction_shaking_high_rise(void)
{
    Actor *temp_v1;

    sfx_play_random_sound(0xF4, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    camera_shake_one_tick();
    reaction_preamble(0, 0, 4, 0);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 0x800;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x1CCCC, -0x10EB85, 0x8EE1, 4, 0x1E);
    fighter_land_hard();
}

void reaction_straight_up_launch(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    camera_shake_one_tick();
    if (g_current_controller == g_player_controller) {
        pad_schedule_pulses(0x19, 0x3C, 0xF, 3, 0, 6, 5, 6);
    }
    reaction_preamble(0, 0, 4, 0);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, -0xF0A3D, 0x8EE1, 3, 0x31);
    camera_shake_one_tick();
    fighter_land_hard();
}

void reaction_water_hazard(void)
{
    Actor *actor = g_current_controller->actor;
    monk_drop_weapon(actor);
    grunt_drop_weapon(g_current_controller->actor);
    actor_clear_motion(actor);
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    special_lock = 1;
    actor->acceleration_y = 0;
    if (g_current_controller == g_player_controller)
        pad_schedule_pulses(0x19, 0x3C, 0xF, 3, 0, 6, 5, 6);
    reaction_preamble(0, 0, 0, 0);
    controller_wait(30);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->arg0 = 0x39999;
    else
        g_current_controller->arg0 = -0x39999;
    player_set_horizontal_velocity((byte *)g_current_controller->actor, g_current_controller->arg0);
    animation_play_primary(6, 0x20);
    action_exit(g_current_controller->actor);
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

void reaction_launch_disarmed(void)
{
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    blood_start_for_victim();
    gameplay_sfx_wrapper(20, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(2, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 2, 0);
    g_current_controller->actor->flags |= 0x800;
    g_current_controller->action = 0x507;
    reaction_run_launch();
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

void reaction_freeze(void)
{
    Actor *actor;
    Controller *controller;
    short i, j;
    int previous;

    actor = g_current_controller->actor;
    if (actor->kind == 0x1B) {
        sfx_stop_descriptor(0x1C9);
    }
    g_current_controller->incoming_action = 0x1A;
    reaction_reset_victim();
    g_current_controller->combo_hits -= 1;
    actor_apply_frozen_palette();
    controller = g_current_controller;
    if ((controller->action == 0x610) && (controller->actor->kind != 0x1D)) {
        previous = controller->freeze_count;
        controller->freeze_count = previous + 1;
        if (previous >= 9) {
            controller->freeze_count = 8;
        }
        g_current_controller->actor->channels[2][0] += 16;
        g_current_controller->actor->channels[0][0] += 16;
        g_current_controller->actor->channels[1][0] += 16;
        g_current_controller->actor->channels[2][1] += 16;
        g_current_controller->actor->channels[0][1] += 16;
        g_current_controller->actor->channels[1][1] += 16;
        g_current_controller->actor->channels[2][2] += 16;
        g_current_controller->actor->channels[0][2] += 16;
        g_current_controller->actor->channels[1][2] += 16;
        g_current_controller->actor->channels[2][3] += 16;
        g_current_controller->actor->channels[0][3] += 16;
        g_current_controller->actor->channels[1][3] += 16;
        for (i = 0; i < g_current_controller->freeze_count * 16; i++) {
            controller_wait(48);
            for (j = 0; j < 4; j++) {
                g_current_controller->actor->channels[2][j]--;
                g_current_controller->actor->channels[0][j]--;
                g_current_controller->actor->channels[1][j]--;
            }
        }
        reaction_thaw();
    }
    actor_clear_motion(actor);
    actor->flags |= 4;
    actor_prioritize_current_draw();
    g_current_controller->action = 0x610;
    g_current_controller->freeze_count = 0;
    actor->flags &= ~8;
    if (actor->kind == 0x1D) {
        shinnok_amulet();
    } else {
        controller_wait(0x100);
    }
    reaction_thaw();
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

void reaction_launch_attacker_way(void)
{
    Actor *actor = g_current_controller->actor;
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    camera_shake_one_tick();
    reaction_preamble(0, (int)reaction_airborne_knockdown, 1, 0);
    if (g_current_controller->opponent_actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, -0x48000);
    else
        player_set_horizontal_velocity((byte *)actor, 0x48000);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 13, -0x4B333, 0x6947, 5, 30);
    camera_shake_one_tick();
    fighter_land_hard();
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

void fighter_bounce_and_land(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    fighter_show_floor_impact();
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(temp_s0, 0x2B333, -0x5A3D7, 0x7851, 4, -1);
    fighter_land_knockdown();
}
