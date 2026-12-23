/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern void reaction_preamble(int, int, int, int);
extern void fighter_land_knockdown(void);
extern void fighter_drop_from_air_action(void);
extern void assassin_1_returning_projectile();
extern void quan_chi_flying_effect_leave(void);
extern byte input_map_empty[];
extern void player_uppercut(void);
extern void special_transfer(int);
extern short ice_direction;
extern void special_ice_shower(void);
extern int actor_left_pixels(Actor *a);
extern int actor_right_pixels(Actor *a);
extern void projectile_remove_actor_and_exit(Actor *);
extern u32 scene_actors;
extern void projectile_stage_actor(int);
extern void action_run_recovery(u16 action, u16 ticks);
extern int controller_test_back_input(Controller *);
extern int controller_test_toward_input(Controller *);
extern void animation_play_primary(u16 ticks, short index);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void sfx_play_random_sound(int, int, int, signed char);
extern int fighter_is_low();
extern void monk_drop_weapon(Actor *);

void fire_god_grab_release(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    sfx_play_kind_sound(0xC, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, 0, 0, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(temp_s0, 0x56666, -0x3C28F, 0x7851, 0xFFF, -1);
    fighter_land_knockdown();
}

void assassin_1_returning_attack(void)
{
    action_begin_special(g_current_controller->actor);
    animation_select_stream(1U, 4);
    animation_play_phase(2U);
    controller_clone_alloc(0x800, assassin_1_returning_projectile);
    controller_wait(0x28);
    fighter_drop_from_air_action();
}

void quan_chi_flying_effect_hold(void)
{
    Actor *temp_s1;
    int var_s0;

    temp_s1 = g_current_controller->actor;
    actor_clear_motion(temp_s1);
    animation_rate_init(4U);
    var_s0 = 0xFFFF4C00;
    if (temp_s1->render & 0x10)
{
        var_s0 = 0xB400;
    }
    do {
        animation_rate_advance();
        temp_s1->x = g_player_controller->actor->x + var_s0;
        controller_wait(1);
    } while (g_player_controller->action == 0x61D);
    quan_chi_flying_effect_leave();
}

void special_uppercut_entry(void)
{
    actor_set_input_map(g_current_controller->actor, (int) input_map_empty);
    player_uppercut();
    action_exit(player_actor);
}

void special_ice_blast_entry(void)
{
    if (g_player_controller->actor->y < g_player_controller->floor_y)
{
        special_transfer(2);
    }
    ice_direction = 0;
    special_transfer(0);
}

void special_ice_up_entry(void)
{
    ice_direction = 1;
    special_transfer(0);
}

void special_ice_down_entry(void)
{
    ice_direction = 2;
    special_transfer(0);
}

void special_ice_shower_on_opponent(void)
{
    g_current_controller->args[7] = 0;
    special_ice_shower();
}

void player_wait_projectile_recovery(int arg0)
{
    g_current_controller->action = 0x604;
    controller_wait(arg0 & 0xFFFF);
}

int actor_leading_edge(Actor *arg0)
{
    int var_v0;

    if (!(arg0->render & 0x10)) {
        var_v0 = actor_right_pixels(arg0) << 0x10;
    } else {
        var_v0 = actor_left_pixels(arg0) << 0x10;
    }
    return var_v0 >> 0x10;
}

void projectile_remove_and_exit(void)
{
    projectile_remove_actor_and_exit(g_current_controller->actor);
}

void player_stage_second_actor(int arg0)
{
    byte *temp_s1;

    temp_s1 = g_current_controller->stream;
    animation_select_stream(0U, 0x27);
    g_current_controller->args[7] = (u32) g_current_controller->stream;
    projectile_stage_actor(arg0);
    actor_list_insert((Actor *) g_current_controller->args[6], (Actor **) &scene_actors);
    g_current_controller->stream = temp_s1;
}

void player_wait_and_recover(int arg0)
{
    controller_wait(0x10);
    action_run_recovery(0U, arg0 & 0xFFFF);
}

int combo_test_back(void)
{
    return controller_test_back_input(g_current_controller) & 0xFFFF;
}

int combo_test_toward(void)
{
    return controller_test_toward_input(g_current_controller) & 0xFFFF;
}

void reaction_stumble_at_39999(void)
{
    reaction_preamble(0, 0, 0, 0);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void reaction_stumble_at_64ccc(void)
{
    reaction_preamble(0, 0, 0, 0);
    g_current_controller->arg0 = 0x64CCC;
    reaction_stumble();
}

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
