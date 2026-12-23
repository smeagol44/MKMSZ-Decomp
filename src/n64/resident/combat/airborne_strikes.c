#include "action_calls.h"
#include "restart.h"

extern int *strike_lists_by_kind[];
extern u16 strike_was_blocked;
extern u16 strike_query(int, u16);
extern void animation_seek_before_terminator(void), fighter_land_and_exit(void);
extern int strike_target_is_airborne(void), actor_left_view(Actor *, int);
extern void actor_set_velocity_toward_opponent(Controller *, byte *, int);
extern void sfx_play_random_sound(int, u32, int, int), sfx_play_panned(int, int, int);
extern void texture_release(int), assassin_3_thrown_effect_impact(void);

#define ACTOR (g_current_controller->actor)
#define ARG(i) (g_current_controller->args[i])

void enemy_teleport_dive_contact(void)
{
    Actor *actor = ACTOR;

    if (strike_query(strike_lists_by_kind[actor->kind][0x18], 0) != 0x4000) {
        animation_seek_before_terminator();
        animation_advance((byte *)actor);
        if (strike_was_blocked) {
            if ((int)actor->velocity_x < 0)
                actor->x = g_player_controller->actor->x + 0x3C00u;
            else
                actor->x = g_player_controller->actor->x - 0x3C00u;
            actor->y = g_player_controller->actor->y;
            actor_face_opponent(actor);
            ARG(4) = 0;
            actor_run_airborne_motion(actor, 0xE666, -0x7851E, 0x5A3D, 2, 26);
            RESUME_WITH_TARGET(fighter_land_and_exit);
        }
        actor_clear_motion(actor);
        if (strike_target_is_airborne() == 0x4000) {
            ARG(6) = 6;
            ARG(7) = 0x7851;
        } else {
            ARG(6) = 4;
            ARG(7) = 0xB47A;
        }
        controller_wait((u16)ARG(6));
        ARG(4) = 0;
        actor_run_airborne_motion(actor, 0, 0xF0A3, ARG(7), 30, -1);
        action_exit(actor);
    }
}

void assassin_3_leap(void)
{
    Actor *actor = ACTOR;
    int result = 0x4000;
    int frame = 0;
    int i;

    action_begin(actor);
    sfx_play_kind_sound(8, 0, sfx_pan_from_view(), ACTOR->kind);
    animation_select_stream(1, 4);
    actor->velocity_y = -0x78000;
    actor->acceleration_y = 0x6000;
    g_current_controller->airborne_ticks = 1;
    actor_set_velocity_toward_opponent(g_current_controller, (byte *)actor, 0x18000);
    do {
        if (frame < 10)
            animation_advance((byte *)actor);
        for (i = 0; i < 2; i++) {
            controller_wait(1);
            if (frame == 7)
                sfx_play_random_sound(0x17F, 3, 0, sfx_pan_from_view());
            if ((frame == 8) & (result == 0x4000))
                result = strike_query(strike_lists_by_kind[ACTOR->kind][0x12], 0);
            if ((frame == 9) & (result == 0x4000))
                result = strike_query(strike_lists_by_kind[ACTOR->kind][0x10], 0);
        }
        frame++;
    } while (actor->y < g_current_controller->floor_y);
    actor->y = g_current_controller->floor_y;
    g_current_controller->airborne_ticks = 0;
    actor_clear_motion(actor);
    controller_wait(40);
    animation_select_second_phase(0x45);
    animation_play_phase(4);
}

void assassin_3_thrown_effect_flight(void)
{
    int result = 0x4000;
    if (ARG(1) == 0x10) {
        ACTOR->x -= 0xC800u;
        ACTOR->velocity_x = -0xA0000;
    } else {
        ACTOR->x += 0xC800u;
        ACTOR->velocity_x = 0xA0000;
    }
    ACTOR->y += 0x3700u;
    animation_select_stream(1, 1);
    animation_rate_init(3);
    do {
        animation_rate_advance();
        controller_wait(1);
        if (result == 0x4000)
            result = strike_query(strike_lists_by_kind[ACTOR->kind][0x11], 0);
    } while (result != 0x8000 && !actor_left_view(ACTOR, 160));
    actor_clear_motion(ACTOR);
    if (result == 0x8000) {
        sfx_play_panned(0x1AF, 0, sfx_pan_from_view());
        RESUME_WITH_TARGET(assassin_3_thrown_effect_impact);
    }
    texture_release(ACTOR->owned_texture);
    actor_list_remove(ACTOR, &active_actors);
    controller_exit_current();
}
