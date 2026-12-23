#include "action_calls.h"
#include "restart.h"

extern int random_uniform(u32), actor_left_view(Actor *, int);
extern void effect_play_at_copied_position(void), effect_drop_debris(void), sfx_play_panned(int, int, int);
extern u16 strike_test_contact_by_index(Actor *, u16);
extern int texture_acquire(short, short);
extern void texture_release(int);
#define ACTOR (g_current_controller->actor)
#define ARG(i) (g_current_controller->args[i])

void enemy_staged_projectile_impact(void)
{
    u32 saved = ARG(4);
    int texture = texture_acquire(68, 64);
    int i;

    if (texture > 0) {
        if (ACTOR->render & 0x10)
            g_current_controller->arg0 = g_player_controller->actor->x + 0xF00u;
        else
            g_current_controller->arg0 = g_player_controller->actor->x - 0xF00u;
        if (!g_current_controller->field684)
            g_current_controller->arg1 = (struct Pickup *)(ACTOR->y - 0x9600u);
        else
            g_current_controller->arg1 = (struct Pickup *)(ACTOR->y - 0xDC00u);
        ARG(0) = ACTOR->z;
        ARG(1) = 16;
        ARG(2) = 5;
        ARG(3) = 1;
        ARG(4) = texture;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
        ARG(4) = saved;
    }
    for (i = 0; i < 20; i++) {
        if (ACTOR->render & 0x10)
            g_current_controller->arg0 = g_player_controller->actor->x + 0xF00u;
        else
            g_current_controller->arg0 = g_player_controller->actor->x - 0xF00u;
        g_current_controller->arg1 = (struct Pickup *)(ACTOR->y - 0x9600u);
        ARG(0) = ACTOR->z;
        ARG(1) = (random_uniform(0x2000) - 0x1000u) << 8;
        ARG(2) = (random_uniform(0x1000) - 0x800u) << 8;
        controller_clone_alloc(0x100, effect_drop_debris);
    }
    sfx_play_panned(0xFD, 0, sfx_pan_from_view());
    animation_select_second_phase(70);
    animation_play_phase(3);
    texture_release(ACTOR->owned_texture);
    actor_list_remove(ACTOR, &active_actors);
    controller_exit_current();
}

void enemy_staged_projectile_flight(void)
{
    int i;
    int result = 0x4000;
    int speed, strike;
    u32 phase;

    if (!g_current_controller->field684) {
        speed = 0x80000;
        phase = 0;
        strike = 20;
    } else {
        speed = 0x60000;
        phase = -0x60000;
        strike = 21;
    }
    sfx_play_panned(0xF0, 0, sfx_pan_from_view());
    for (i = 0; i < 5; i++) {
        animation_advance((byte *)ACTOR);
        controller_wait(2);
    }
    if (ARG(1) == 0x10)
        ACTOR->velocity_x = -speed;
    else
        ACTOR->velocity_x = speed;
    ACTOR->velocity_y = phase;
    do {
        if (result == 0x4000)
            result = strike_test_contact_by_index(ACTOR, strike);
        if (result == 0x8000) {
            actor_clear_motion(ACTOR);
            break;
        }
        animation_advance((byte *)ACTOR);
        controller_wait(1);
    } while (!actor_left_view(ACTOR, 300));
    if (result == 0x8000) {
        RESUME_WITH_TARGET(enemy_staged_projectile_impact);
    }
    texture_release(ACTOR->owned_texture);
    actor_list_remove(ACTOR, &active_actors);
    controller_exit_current();
}
