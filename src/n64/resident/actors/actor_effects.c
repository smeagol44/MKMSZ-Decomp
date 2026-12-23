#include "action_calls.h"
#include "effect_spawn.h"
#include "restart.h"

extern void model_request_floor_and_xy_quads(int, int, int, int, int), shinnok_proximity_effect_run(void);
extern void texture_release(int);

/* The process argument at +680 is a controller here. Capture it before
 * 80047160 replaces the current actor. */
void enemy_ground_projectile_partner(void)
{
    int texture, dx, dy;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->kind, 5, 75, 160, 40, &texture, 0x35E44);
    if (!g_current_controller->field684) {
        g_current_controller->actor->draw_offset_x = 0;
        g_current_controller->actor->draw_offset_y = 0;
        dx = 0x6E00;
        dy = 0;
        g_current_controller->actor->roll = 0;
    } else {
        g_current_controller->actor->draw_offset_x = -0x6C;
        dx = 0x2300;
        g_current_controller->actor->draw_offset_y = 0;
        dy = 0x2800;
        g_current_controller->actor->roll = -0x200;
    }
    if (g_current_controller->args[1] == 0x10) {
        g_current_controller->actor->x -= dx;
        g_current_controller->actor->draw_offset_x = -g_current_controller->actor->draw_offset_x;
        g_current_controller->actor->roll = -g_current_controller->actor->roll;
    } else {
        g_current_controller->actor->x += dx;
    }
    g_current_controller->actor->y += dy;
    animation_select_stream(1, 5);
    animation_advance((byte *)g_current_controller->actor);
    owner->attachment = g_current_controller->actor;
    g_current_controller->actor->owner = g_current_controller;
    g_current_controller->actor->owned_texture = texture;
    controller_wait(5000);
}

void fire_god_run_defeat_effect(void)
{
    int texture;
    spawn_effect_from_actor(12, 15, 0, 140, 110, &texture, 0x57A30);
    g_current_controller->actor->y += g_current_controller->field680;
    animation_select_stream(1, 15);
    animation_play_phase(11);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void enemy_flicker_effect_process(void)
{
    int texture;
    Actor *actor = g_current_controller->actor;
    spawn_effect_from_actor(actor->kind, 1, actor->body_height, 100, 100, &texture, 0x3F988);
    animation_select_stream(1, 1);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(20);
    g_current_controller->actor->flags |= 0x20;
    controller_wait(4);
    g_current_controller->actor->flags &= ~0x20;
    controller_wait(4);
    g_current_controller->actor->flags |= 0x20;
    controller_wait(4);
    g_current_controller->actor->flags &= ~0x20;
    controller_wait(4);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void model_launch_dark_blue_quads(void)
{
    model_request_floor_and_xy_quads(0, 32, 64, 80, 13);
    controller_exit_current();
}

void model_launch_green_quads(void)
{
    model_request_floor_and_xy_quads(32, 64, 0, 80, 13);
    controller_exit_current();
}

void model_launch_purple_quads(void)
{
    model_request_floor_and_xy_quads(64, 0, 48, 90, 13);
    controller_exit_current();
}

void model_launch_short_ice_quads(void)
{
    model_request_floor_and_xy_quads(128, 128, 192, 128, 6);
    controller_exit_current();
}

void model_launch_long_ice_quads(void)
{
    model_request_floor_and_xy_quads(128, 128, 192, 128, 13);
    controller_exit_current();
}

void assassin_3_thrown_effect_partner(void)
{
    int texture;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->kind, 2, 108, 130, 60, &texture, 0x3AE84);
    owner->attachment = g_current_controller->actor;
    g_current_controller->actor->owner = g_current_controller;
    g_current_controller->actor->owned_texture = texture;
    animation_select_stream(1, 2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}

void quan_chi_flying_effect_partner(void)
{
    int texture;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->kind, 3, 108, 80, 80, &texture, 0x4EBD0);
    g_current_controller->actor->y -= 0x1C00;
    owner->attachment = g_current_controller->actor;
    g_current_controller->actor->owner = g_current_controller;
    g_current_controller->actor->owned_texture = texture;
    animation_select_stream(1, 3);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}

void prepare_detachable_projectile(void)
{
    int texture;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->kind, 5, 108, 60, 60, &texture, 0x4EBD0);
    owner->attachment = g_current_controller->actor;
    g_current_controller->actor->owner = g_current_controller;
    g_current_controller->actor->owned_texture = texture;
    animation_select_stream(1, 5);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}

void spawn_projectile_trail(void)
{
    int texture;
    spawn_effect_from_actor(g_current_controller->actor->kind, 6, 126, 40, 40, &texture, 0x2E66C);
    actor_clear_motion(g_current_controller->actor);
    animation_select_stream(1, 6);
    animation_play_phase(1);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void shinnok_proximity_effect_begin(void)
{
    int texture;
    Actor *original = g_current_controller->actor;
    spawn_effect_from_actor(original->kind, 5, 126, 40, 100, &texture, 0x2E66C);
    g_current_controller->health = 0xA6;
    g_current_controller->airborne_ticks = 1;
    g_current_controller->actor->tag = 0x40;
    g_current_controller->field698 = (int)original;
    g_current_controller->actor->render &= ~0x1000;
    /* Preserve the interleaved stores through the current actor. */
#define RESET_CHANNEL(i)                                  \
    g_current_controller->actor->channels[2][i] = -128;   \
    g_current_controller->actor->channels[0][i] = -128;   \
    g_current_controller->actor->channels[1][i] = -128
    RESET_CHANNEL(0);
    RESET_CHANNEL(1);
    RESET_CHANNEL(2);
    RESET_CHANNEL(3);
#undef RESET_CHANNEL
    RESUME_WITH_TARGET(shinnok_proximity_effect_run);
}
