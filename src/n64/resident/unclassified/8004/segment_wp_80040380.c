#include "action_calls.h"
extern void actor_wall_distances(Actor *a, int *left, int *right);
extern int fire_god_voice_is_playing(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void fire_god_launch_six_effects(void);
void enemy_teleport_beside_player(void)
{
    int left, right;
    Actor *a;
    int i;
    a = g_current_controller->actor;
    action_begin(a);
    g_current_controller->actor->velocity_x = 0;
    g_current_controller->actor->velocity_y = 0xFFF80000;
    g_current_controller->actor->acceleration_y = 0xFFFF0000;
    g_current_controller->field694 = a->y;
    gameplay_sfx_wrapper(0x152, 0, sfx_pan_from_view());
    if (!fire_god_voice_is_playing())
        sfx_play_random_sound(0x164, 5, 0, sfx_pan_from_view());
    controller_clone_alloc(0x100, fire_god_launch_six_effects);
    for (i = 0; i < 4; i++) {
        animation_select_stream(1, 11);
        animation_play_phase(6);
    }
    controller_wait(0x28);
    actor_clear_motion(a);
    a->y = g_current_controller->field694;
    actor_wall_distances(g_player_controller->actor, &left, &right);
    { Actor *pa = g_player_controller->actor;
    if (a->x < pa->x) {
        if (right < 0x1F5) a->x = pa->x - 0xAA00; else a->x = pa->x + 0xAA00;
    } else {
        if (left >= 0x1F5) a->x = pa->x - 0xAA00; else a->x = pa->x + 0xAA00;
    }
    }
    actor_face_opponent(a);
    animation_select_stream(0, 0x21);
    animation_play_phase(1);
}
