#include "action_calls.h"
#include "damage.h"
extern Actor *encounter_actor;
extern void camera_shake_unit_amplitude(void), fighter_get_up(int);
extern void sfx_play_hit_39_or_40(void), spawn_throw_dust_wide(void), spawn_knockdown_dust(void);
extern void player_set_horizontal_velocity(byte *, u32);

/* The player is pushed away from the actor in encounter_actor and back. */
void earth_player_throw_reaction(void)
{
    u16 damage;
    if (g_player_controller->args[6]) {
        u16 render = player_actor->render;
        damage = 0x32;
        player_actor->draw_offset_y = 0;
        player_actor->roll = 0;
        if (render & 0x20) player_actor->render = render ^ 0x30;
        if (encounter_actor->render & 0x10)
            *(short *)&player_actor->draw_priority = -3;
        else
            player_actor->draw_priority = 0;
    } else {
        damage = 0x19;
        gameplay_sfx_wrapper(0x1E, 0, sfx_pan_from_view());
        sfx_play_hit_39_or_40();
        animation_select_stream(0, 0x2F);
    }
    animation_advance((byte *)g_current_controller->actor);
    player_set_horizontal_velocity((byte *)player_actor,
                                   encounter_actor->render & 0x10 ? -0x32666 : 0x32666);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(player_actor, 13, 0xB47AE, 0x7851, 2, -1);
    if ((short)damage == 0x19) {
        animation_select_stream(1, 8);
        animation_advance((byte *)g_current_controller->actor);
    }
    controller_apply_damage(g_player_controller, &damage);
    sfx_play_hit_39_or_40();
    gameplay_sfx_wrapper(0x10, 0, sfx_pan_from_view());
    g_current_controller->actor = (Actor *)1;
    g_current_controller->args[6] = 1;
    controller_clone_alloc(0x15, camera_shake_unit_amplitude);
    g_current_controller->actor = player_actor;
    controller_clone_alloc(0x15, spawn_throw_dust_wide);
    player_set_horizontal_velocity((byte *)player_actor,
                                   encounter_actor->render & 0x10 ? -0x32666 : 0x32666);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(player_actor, 13, -0xB47AE, 0x7851, 2, -1);
    gameplay_sfx_wrapper(0x10, 0, sfx_pan_from_view());
    controller_clone_alloc(0x15, spawn_knockdown_dust);
    if (!g_player_controller->health) {
        g_current_controller->action = 0x509;
        animation_select_stream(0, 0x1E);
        g_current_controller->stream += 0x1C;
        animation_advance((byte *)player_actor);
        action_exit(player_actor);
    }
    special_lock = 0;
    fighter_get_up(0x21);
}
