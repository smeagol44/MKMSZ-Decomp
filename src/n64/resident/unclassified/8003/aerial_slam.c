#include "action_calls.h"
#include "restart.h"
extern short separation_pause;
extern void actor_set_velocity_from_opponent(Controller *c, Actor *a, int v);
extern void throw_victim_get_up(void);
extern void throw_victim_slammed(void);
extern void fighter_land_and_exit(void);
extern u16 strike_test_contact_by_index(Actor *a, u16 index);
extern void camera_shake_one_tick(void);
extern void sfx_play_panned(int slot, int arg, int value);

void enemy_leaping_slam(void)
{
    int hit, pass;
    Actor *actor = g_current_controller->actor;
    g_current_controller->action = 0x20F;
    action_begin(actor);
    animation_select_stream(0U, 4);
    animation_play_phase(3U);
    controller_wait(0xE);
    hit = 0x4000;
    sfx_play_panned(0x12, 0, (int) sfx_pan_from_view());
    animation_select_stream(1U, 6);
    animation_advance((byte *) actor);
    actor->velocity_y = -0x80000;
    actor->acceleration_y = -0x10000;
    g_current_controller->airborne_ticks = 1;
    g_current_controller->trait_flags |= 4;
    controller_wait(2);
    animation_advance((byte *) actor);
    controller_wait(4);
    animation_advance((byte *) actor);
    controller_wait(0x11);
    actor_clear_motion(actor);
    if (actor->x < g_player_controller->actor->x)
        actor->x = (u32)g_player_controller->actor->x - 1;
    else
        actor->x = (u32)g_player_controller->actor->x + 1;
    actor->velocity_y = 0x50000;
    actor->acceleration_y = 0xA000;
    separation_pause = 0x60;
    do {
        if (hit != 0x8000)
            hit = strike_test_contact_by_index(g_current_controller->actor, 0x13);
        if (hit == 0x8000) {
            if (actor->x < g_player_controller->actor->x)
                g_player_controller->actor->x = (u32)actor->x + 1;
            else
                g_player_controller->actor->x = (u32)actor->x - 1;
            if (g_player_controller->airborne_ticks == 1 || g_player_controller->actor->velocity_y ||
                g_player_controller->actor->y != g_player_controller->floor_y)
                g_player_controller->actor->y = actor->y;
        }
        controller_wait(1);
    } while (actor->y < g_current_controller->floor_y);
    g_current_controller->trait_flags &= 0xFFFB;
    actor_clear_motion(actor);
    actor->y = g_current_controller->floor_y;
    g_player_controller->actor->y = g_player_controller->floor_y;
    animation_select_second_phase(0x47);
    animation_play_phase(3U);
    actor_install_reaction((int) throw_victim_slammed, g_player_controller);
    camera_shake_one_tick();
    controller_wait(0xA);
    if (hit == 0x8000) {
        pass = 0;
        do {
            if (pass == 1) {
                actor_set_velocity_from_opponent(g_current_controller, actor, 0x60000);
            }
            animation_select_stream(1U, 6);
            animation_play_phase(3U);
            actor->velocity_y = -0xA0000;
            actor->acceleration_y = 0xC000;
            g_current_controller->airborne_ticks = 1;
            do {
                controller_wait(1);
            } while (actor->y < g_current_controller->floor_y);
            actor_clear_motion(actor);
            actor->y = g_current_controller->floor_y;
            if (pass == 1) {
                separation_pause = 0;
                actor_install_reaction((int) throw_victim_get_up, g_player_controller);
                RESUME(fighter_land_and_exit);
            }
            animation_select_second_phase(0x47);
            animation_play_phase(3U);
            sfx_play_panned(0x10, 0, (int) sfx_pan_from_view());
            camera_shake_one_tick();
            if (pass != 1) {
                actor_install_reaction((int)throw_victim_slammed, g_player_controller);
                controller_wait(10);
            } else {
                controller_wait(4);
            }
            pass++;
        } while (pass < 2);
        actor_clear_motion(actor);
        actor_install_reaction((int) throw_victim_get_up, g_player_controller);
    }
    separation_pause = 0;
}
