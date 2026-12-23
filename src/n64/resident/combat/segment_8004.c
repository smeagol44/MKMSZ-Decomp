/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern void func_80053028(int, int, int, int);
extern void fighter_land_knockdown(void);
extern void func_8005AAE4(void);
extern void func_80041CA4();
extern void func_80045048(void);
extern byte field_8009F988[];
extern void player_uppercut(void);
extern void special_transfer(int);
extern short field_80111F98;
extern void func_8004C9F0(void);
extern int actor_left_pixels(Actor *a);
extern int actor_right_pixels(Actor *a);
extern void projectile_remove_actor_and_exit(Actor *);
extern u32 field_802C0DA0;
extern void projectile_stage_actor(int);
extern void action_run_recovery(u16 action, u16 ticks);
extern int controller_test_back_input(Controller *);
extern int controller_test_toward_input(Controller *);
extern void animation_play_primary(u16 ticks, short index);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void sfx_play_random_sound(int, int, int, signed char);
extern int fighter_is_low();
extern void func_800572C4(Actor *);

void func_80040520(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    sfx_play_kind_sound(0xC, 0, sfx_pan_from_view(), g_current_controller->actor->field78);
    func_80053028(0, 0, 0, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(temp_s0, 0x56666, -0x3C28F, 0x7851, 0xFFF, -1);
    fighter_land_knockdown();
}

void func_80042630(void)
{
    action_begin_special(g_current_controller->actor);
    animation_select_stream(1U, 4);
    animation_play_phase(2U);
    controller_clone_alloc(0x800, func_80041CA4);
    controller_wait(0x28);
    func_8005AAE4();
}

void func_80045104(void)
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
    func_80045048();
}

void special_uppercut_entry(void)
{
    actor_set_input_map(g_current_controller->actor, (int) field_8009F988);
    player_uppercut();
    action_exit(player_actor);
}

void func_80049C34(void)
{
    if (g_player_controller->actor->y < g_player_controller->floor_y)
{
        special_transfer(2);
    }
    field_80111F98 = 0;
    special_transfer(0);
}

void special_ice_up_entry(void)
{
    field_80111F98 = 1;
    special_transfer(0);
}

void special_ice_down_entry(void)
{
    field_80111F98 = 2;
    special_transfer(0);
}

void func_8004C9C8(void)
{
    g_current_controller->args[7] = 0;
    func_8004C9F0();
}

void func_8004CB94(int arg0)
{
    g_current_controller->action = 0x604;
    controller_wait(arg0 & 0xFFFF);
}

int func_8004CDB4(Actor *arg0)
{
    int var_v0;

    if (!(arg0->render & 0x10)) {
        var_v0 = actor_right_pixels(arg0) << 0x10;
    } else {
        var_v0 = actor_left_pixels(arg0) << 0x10;
    }
    return var_v0 >> 0x10;
}

void func_8004CE40(void)
{
    projectile_remove_actor_and_exit(g_current_controller->actor);
}

void func_8004CEA4(int arg0)
{
    byte *temp_s1;

    temp_s1 = g_current_controller->stream;
    animation_select_stream(0U, 0x27);
    g_current_controller->args[7] = (u32) g_current_controller->stream;
    projectile_stage_actor(arg0);
    actor_list_insert((Actor *) g_current_controller->args[6], (Actor **) &field_802C0DA0);
    g_current_controller->stream = temp_s1;
}

void func_8004D370(int arg0)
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

void func_8004E0E8(void)
{
    func_80053028(0, 0, 0, 0);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void func_8004E290(void)
{
    func_80053028(0, 0, 0, 0);
    g_current_controller->arg0 = 0x64CCC;
    reaction_stumble();
}

void reaction_high_hit(void)
{
    sfx_play_random_sound(3, 2, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_800572C4(g_current_controller->actor);
    func_80053028(0, (int) reaction_airborne_knockdown, 1, 0);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x48000);
    if ((fighter_is_low() & 0xFFFF) == 0x8000)
{
        animation_play_primary(4U, 7);
    }
    animation_play_primary(4U, 0x1D);
    action_exit(g_current_controller->actor);
}
