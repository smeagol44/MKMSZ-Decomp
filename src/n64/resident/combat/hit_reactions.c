#include "action_calls.h"
extern void fighter_fall_process(void), animation_play_primary(u16, short), reaction_preamble(int, int, int, int);
extern void monk_drop_weapon(Actor *), grunt_drop_weapon(Actor *), sfx_play_hit_7_or_8(void),
    sfx_play_hit_39_or_40(void);
extern void hit_blood_start(void), fighter_play_landing_sound(void);
extern void player_set_horizontal_velocity(byte *, u32);
extern int stage_id;
extern int actor_bottom_fixed(Actor *), actor_top_fixed(Actor *);
extern byte input_map_empty[];

void reaction_hazard_hit(void)
{
    Actor *actor = g_current_controller->actor;
    u32 flags = actor->flags;
    reaction_preamble(2, 0, 0, 0);
    g_current_controller->actor->flags |= flags & 0x100;
    g_current_controller->stream = (byte *)(actor->render & 0x10 ? 0x4000 : 0x8000);
    g_current_controller->args[6] = actor->x;
    g_current_controller->args[7] = actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    if (stage_id != 3)
        gameplay_sfx_wrapper(0x14, 0, sfx_pan_from_view());
    else
        gameplay_sfx_wrapper(0xA3, 0, sfx_pan_from_view());
    if (g_current_controller != g_player_controller)
        sfx_play_hit_7_or_8();
    else
        sfx_play_hit_39_or_40();
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    if (g_current_controller->airborne_ticks) {
        if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, 0x39999);
    else
        player_set_horizontal_velocity((byte *)actor, -0x39999);
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 13, -0xB47AE, 0x8EE1, 4, 30);
        fighter_land_hard();
        return;
    }
    if ((int)g_current_controller->actor->held_floor < 0) {
        player_set_horizontal_velocity((byte *)actor, 0);
        g_current_controller->actor->y += 0x800;
        g_current_controller->actor->previous_y += 0x800;
        g_current_controller->actor->held_floor = 0;
        actor_install_reaction((int)fighter_fall_process, g_player_controller);
        return;
    }
    if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, 0x4F333);
    else
        player_set_horizontal_velocity((byte *)actor, -0x4F333);
    animation_play_primary(6, 32);
    action_exit(actor);
}

void reaction_model_contact(void)
{
    Actor *actor = g_current_controller->actor;
    u32 flags = actor->flags;
    reaction_preamble(2, 0, 0, 0);
    g_current_controller->actor->flags |= flags & 0x100;
    g_current_controller->stream = (byte *)(actor->render & 0x10 ? 0x4000 : 0x8000);
    g_current_controller->args[6] = actor->x;
    g_current_controller->args[7] = actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    gameplay_sfx_wrapper(0xA3, 0, sfx_pan_from_view());
    if (g_current_controller != g_player_controller)
        sfx_play_hit_7_or_8();
    else
        sfx_play_hit_39_or_40();
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    if (g_current_controller->airborne_ticks) {
        if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, 0x39999);
    else
        player_set_horizontal_velocity((byte *)actor, -0x39999);
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 13, -0xB47AE, 0x8EE1, 4, 30);
        fighter_land_hard();
        return;
    }
    if ((int)g_current_controller->actor->held_floor < 0) {
        player_set_horizontal_velocity((byte *)actor, 0);
        g_current_controller->actor->y += 0x800;
        g_current_controller->actor->previous_y += 0x800;
        g_current_controller->actor->held_floor = 0;
        actor_install_reaction((int)fighter_fall_process, g_player_controller);
        return;
    }
    if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, 0x2B333);
    else
        player_set_horizontal_velocity((byte *)actor, -0x2B333);
    animation_play_primary(6, 32);
    action_exit(actor);
}

void reaction_hazard_launch_two_ways(void)
{
    Actor *actor = g_current_controller->actor;
    int quarter;
    reaction_preamble(2, 0, 0, 0);
    gameplay_sfx_wrapper(0x1E, 0, sfx_pan_from_view());
    sfx_play_hit_39_or_40();
    if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, 0x39999);
    else
        player_set_horizontal_velocity((byte *)actor, -0x39999);
    quarter = actor_bottom_fixed(player_actor) - actor_top_fixed(player_actor);
    g_current_controller->args[3] = 8;
    g_current_controller->args[2] = player_actor->z;
    g_current_controller->arg0 = actor_left_fixed(player_actor);
    g_current_controller->arg1 = (struct Pickup *)actor_right_fixed(player_actor);
    quarter >>= 2;
    g_current_controller->args[0] = actor_top_fixed(player_actor) + quarter;
    g_current_controller->args[1] = actor_bottom_fixed(player_actor) - quarter;
    controller_clone_alloc(0x15, spawn_contact_burst);
    animation_select_stream(0, 0x1E);
    g_current_controller->stream += 12;
    animation_rate_init(1);
    if (g_current_controller->airborne_ticks) {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 13, 0x875C2, 0x8EE1, 13, -1);
    } else {
        animation_play_phase(2);
    }
    player_set_horizontal_velocity((byte *)actor, 0);
    if (!g_player_controller->health) {
        fighter_play_landing_sound();
        animation_select_second_phase(30);
        animation_play_phase(1);
        g_player_controller->action = 0x502;
        actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
        special_lock = 1;
        for (;;) controller_wait(2);
    }
    fighter_land_hard();
}
