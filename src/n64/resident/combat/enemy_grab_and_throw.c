#include "action_calls.h"
#include "action_view.h"

extern short separation_pause;
extern u16 strike_was_blocked;
extern u16 strike_query(int a, u16 b);
extern void animation_seek_before_terminator(void);
extern void actor_apply_local_displacement(byte *, int, int);
extern void actor_align_animation_helper(Actor *src, Actor *dst);
extern void sfx_play_random_kind_sound(int base, unsigned int n, int b, int c, int d);

void enemy_grab_and_throw(void)
{
    Actor *actor;
    Controller *controller;

    actor = g_current_controller->actor;
    g_current_controller->action = 0x504;
    action_begin(actor);
    sfx_play_kind_sound(0xB, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1U, 0);
    animation_play_phase(4U);
    if ((strike_query(strike_lists_by_kind[g_current_controller->actor->kind]->strike17, 0U) & 0xFFFF) == 0x8000) {
        actor_clear_motion(g_player_controller->actor);
        if (strike_was_blocked == 0) {
            actor->flags |= 0x100;
            actor_clear_motion(actor);
            controller = g_current_controller;
            separation_pause = 0xBB8;
            player_actor->flags |= 0x80;
            g_current_controller = g_player_controller;
            g_player_controller->action = 0x503;
            animation_select_stream(0U, 0x20);
            animation_seek_before_terminator();
            animation_advance((byte *)g_player_controller->actor);
            g_current_controller = controller;
            actor_align_animation_helper(actor, g_player_controller->actor);
            g_player_controller->airborne_ticks = 1;
            actor_apply_local_displacement((byte *)g_player_controller->actor, 0x78, -0x10);
            g_current_controller = g_player_controller;
            actor_face_opponent(g_player_controller->actor);
            g_current_controller = controller;
            controller_wait(0x14);
            actor_apply_local_displacement((byte *)g_player_controller->actor, 0x19, -0x28);
            animation_advance((byte *)actor);
            controller_wait(4);
            actor_apply_local_displacement((byte *)g_player_controller->actor, 0x29, -0x18);
            animation_advance((byte *)actor);
            controller_wait(0x32);
            actor_apply_local_displacement((byte *)g_player_controller->actor, 0x1E, 0);
            animation_advance((byte *)actor);
            controller_wait(4);
            actor_apply_local_displacement((byte *)g_player_controller->actor, -0x34, 0x11);
            animation_advance((byte *)actor);
            controller_wait(4);
            actor_apply_local_displacement((byte *)g_player_controller->actor, -0xE, 0x20);
            animation_advance((byte *)actor);
            controller_wait(4);
            sfx_play_random_kind_sound(0, 2U, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
            animation_play_phase(4U);
            player_actor->flags &= ~0x80;
            actor->flags &= ~0x100;
            separation_pause = 0;
            strike_query(strike_lists_by_kind[g_current_controller->actor->kind]->strike18, 0U);
            animation_play_phase(4U);
            controller_wait(0x1E);
            animation_play_phase(4U);
            return;
        }
        controller_wait(25);
    } else {
        controller_wait(45);
    }
}
