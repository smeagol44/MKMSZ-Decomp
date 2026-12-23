#include "effect_spawn.h"
#include "action_calls.h"

extern u16 strike_was_blocked;
extern int actor_left_view(Actor *a, int margin);
extern u16 strike_test_contact_by_index(Actor *a, u16 index);
extern void sfx_play_panned(int slot, int arg, int value);
extern void texture_release(int id);

/* Both processes latch a hit and can reverse direction once. The collision
 * test stops at 0x8000 even if strike_was_blocked delays the rebound. */
void enemy_projectile_with_rebound(void)
{
    int texture;
    int tick, reversed, hit;

    spawn_effect_from_actor(g_current_controller->actor->kind, 2, 0x46, 40, 40, &texture, 0x25454);
    reversed = 0;
    hit = 0x4000;
    if (g_current_controller->args[1] == 0x10) {
        g_current_controller->actor->x -= 0x5C00;
        g_current_controller->actor->velocity_x = -0x80000;
    } else {
        g_current_controller->actor->x += 0x5C00;
        g_current_controller->actor->velocity_x = 0x80000;
    }
    g_current_controller->actor->y += g_current_controller->field698;
    animation_select_stream(1, 2);
    tick = 0;
    do {
        if (!(tick & 3))
            sfx_play_panned(0x204, 0, sfx_pan_from_view());
        if (hit != 0x8000)
            hit = strike_test_contact_by_index(g_current_controller->actor, 0x10);
        if (hit == 0x8000 && ((strike_was_blocked == 1) & (reversed == 0))) {
            g_current_controller->actor->velocity_x = (int)g_current_controller->actor->velocity_x >> 2;
            g_current_controller->actor->velocity_x = -g_current_controller->actor->velocity_x;
            g_current_controller->actor->velocity_y = -0x40000;
            reversed = 1;
            animation_select_second_phase(0x43);
        }
        if (reversed == 1)
            g_current_controller->actor->velocity_y += 0xA000;
        tick++;
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(1);
    } while (!actor_left_view(g_current_controller->actor, 180));
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void assassin_2_projectile(void)
{
    int texture;
    int tick, reversed, hit;

    sfx_play_panned(0x12, 0, sfx_pan_from_view());
    spawn_effect_from_actor(g_current_controller->actor->kind, 3, 0x46, 40, 40, &texture, 0x372F8);
    reversed = 0;
    hit = 0x4000;
    if (g_current_controller->args[1] == 0x10) {
        g_current_controller->actor->x -= 0x4600;
        g_current_controller->actor->velocity_x = -0x60000;
    } else {
        g_current_controller->actor->x += 0x4600;
        g_current_controller->actor->velocity_x = 0x60000;
    }
    g_current_controller->actor->y -= 0x1000;
    animation_select_stream(1, 3);
    tick = 0;
    do {
        if (hit != 0x8000)
            hit = strike_test_contact_by_index(g_current_controller->actor, 0x11);
        if (hit == 0x8000 && ((strike_was_blocked == 1) & (reversed == 0))) {
            g_current_controller->actor->velocity_x = (int)g_current_controller->actor->velocity_x >> 2;
            g_current_controller->actor->velocity_x = -g_current_controller->actor->velocity_x;
            g_current_controller->actor->velocity_y = -0x40000;
            reversed = 1;
        }
        if (reversed == 1)
            g_current_controller->actor->velocity_y += 0xA000;
        tick++;
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(1);
        if (!(tick & 7))
            sfx_play_panned(2, 0, sfx_pan_from_view());
    } while (!actor_left_view(g_current_controller->actor, 200));
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(texture);
    controller_exit_current();
}
