#include "action_calls.h"
#include "effect_spawn.h"
#include "restart.h"

extern void model_request_floor_and_xy_quads(int, int, int, int, int), func_80048604(void);
extern void texture_release(int);

/* The process argument at +680 is a controller here. Capture it before
 * 80047160 replaces the current actor. */
void func_8003F228(void)
{
    int texture, dx, dy;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->field78, 5, 75, 160, 40, &texture, 0x35E44);
    if (!g_current_controller->field684) {
        g_current_controller->actor->field50 = 0;
        g_current_controller->actor->field54 = 0;
        dx = 0x6E00;
        dy = 0;
        g_current_controller->actor->field4C = 0;
    } else {
        g_current_controller->actor->field50 = -0x6C;
        dx = 0x2300;
        g_current_controller->actor->field54 = 0;
        dy = 0x2800;
        g_current_controller->actor->field4C = -0x200;
    }
    if (g_current_controller->args[1] == 0x10) {
        g_current_controller->actor->x -= dx;
        g_current_controller->actor->field50 = -g_current_controller->actor->field50;
        g_current_controller->actor->field4C = -g_current_controller->actor->field4C;
    } else {
        g_current_controller->actor->x += dx;
    }
    g_current_controller->actor->y += dy;
    animation_select_stream(1, 5);
    animation_advance((byte *)g_current_controller->actor);
    owner->field648 = g_current_controller->actor;
    g_current_controller->actor->field4 = g_current_controller;
    g_current_controller->actor->texture102 = texture;
    controller_wait(5000);
}

void run_kind12_offset_effect(void)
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

void func_80041B70(void)
{
    int texture;
    Actor *actor = g_current_controller->actor;
    spawn_effect_from_actor(actor->field78, 1, actor->fieldD8, 100, 100, &texture, 0x3F988);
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

void func_80042BCC(void)
{
    int texture;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->field78, 2, 108, 130, 60, &texture, 0x3AE84);
    owner->field648 = g_current_controller->actor;
    g_current_controller->actor->field4 = g_current_controller;
    g_current_controller->actor->texture102 = texture;
    animation_select_stream(1, 2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}

void func_80044F8C(void)
{
    int texture;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->field78, 3, 108, 80, 80, &texture, 0x4EBD0);
    g_current_controller->actor->y -= 0x1C00;
    owner->field648 = g_current_controller->actor;
    g_current_controller->actor->field4 = g_current_controller;
    g_current_controller->actor->texture102 = texture;
    animation_select_stream(1, 3);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}

void prepare_detachable_projectile(void)
{
    int texture;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->field78, 5, 108, 60, 60, &texture, 0x4EBD0);
    owner->field648 = g_current_controller->actor;
    g_current_controller->actor->field4 = g_current_controller;
    g_current_controller->actor->texture102 = texture;
    animation_select_stream(1, 5);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}

void spawn_projectile_trail(void)
{
    int texture;
    spawn_effect_from_actor(g_current_controller->actor->field78, 6, 126, 40, 40, &texture, 0x2E66C);
    actor_clear_motion(g_current_controller->actor);
    animation_select_stream(1, 6);
    animation_play_phase(1);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void func_8004889C(void)
{
    int texture;
    Actor *original = g_current_controller->actor;
    spawn_effect_from_actor(original->field78, 5, 126, 40, 100, &texture, 0x2E66C);
    g_current_controller->field654 = 0xA6;
    g_current_controller->field6B2 = 1;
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
    RESUME_WITH_TARGET(func_80048604);
}
