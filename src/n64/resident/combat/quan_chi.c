/* Quan Chi: flying and thrown effects, and defeat. */
#include "action_calls.h"
#include "effect_spawn.h"
#include "actors.h"
#include "restart.h"

extern void quan_chi_flying_effect_leave(void);
extern void texture_release(int);
extern void sfx_stop_descriptor(int);
extern int stage_id;
extern int field_800C25BC;
extern short D_802F1778;
extern void quan_chi_defeat_player_process(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void model_launch_green_quads(void);
extern int effect_spawn_x;
extern int effect_spawn_y;
extern int effect_spawn_z;
extern void actor_list_remove(Actor *a, Actor **head);
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern int strike_query(int, int);
extern void animation_rate_init(u16 period);
extern void animation_rate_advance(void);
extern int actor_left_view(Actor *, int);
extern byte *strike_lists_by_kind[];
extern void quan_chi_thrown_effect_impact(void);

void quan_chi_defeat_standing(void)
{
    Actor *a = g_current_controller->actor;
    int i;
    field_800C25BC = 0;
    D_802F1778 = 1;
    a->flags |= 0x100;
    controller_clone_alloc(0x15, quan_chi_defeat_player_process);
    if (g_current_controller->action != 0x303) {
        animation_select_stream(0, 0x21);
        animation_play_phase(4);
    }
    g_current_controller->action = 0x303;
    animation_select_stream(0, 0);
    animation_rate_init(4);
    i = 0;
    for (;;) {
        animation_rate_advance();
        i++;
        controller_wait(1);
        if (i & 0x3F) continue;
        if (field_800C25BC) continue;
        controller_clone_alloc(0x15, quan_chi_defeat_player_process);
    }
}

void quan_chi_palette_effect(void)
{
    int texture;
    Controller *owner = (Controller *)g_current_controller->field680;
    if (stage_id != 4)
        spawn_effect_from_actor(g_current_controller->actor->kind, 1, 108, 84, 118, &texture, 0x4EBD0);
    else
        spawn_effect_from_actor(g_current_controller->actor->kind, 1, 108, 84, 118, &texture, 0x1CEBC);
    owner->attachment = g_current_controller->actor;
    g_current_controller->actor->owner = g_current_controller;
    g_current_controller->actor->owned_texture = texture;
    animation_select_stream(1, 1);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}

void quan_chi_flying_effect_leave(void)
{
    int i;
    Actor *a = g_current_controller->actor;
    if (a->render & 0x10)
        a->velocity_x = 0x50000;
    else
        a->velocity_x = -0x50000;
    a->velocity_y = -0x50000;
    for (i = 0; i < 20; i++) {
        animation_advance((byte *)a);
        controller_wait(2);
    }
    sfx_stop_descriptor(0x1CD);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(g_current_controller->actor->owned_texture);
    controller_exit_current();
}

void quan_chi_flying_effect_hold(void)
{
    Actor *temp_s1;
    int var_s0;

    temp_s1 = g_current_controller->actor;
    actor_clear_motion(temp_s1);
    animation_rate_init(4U);
    var_s0 = 0xFFFF4C00;
    if (temp_s1->render & 0x10)
{
        var_s0 = 0xB400;
    }
    do {
        animation_rate_advance();
        temp_s1->x = g_player_controller->actor->x + var_s0;
        controller_wait(1);
    } while (g_player_controller->action == 0x61D);
    quan_chi_flying_effect_leave();
}

void quan_chi_thrown_effect_partner(void)
{
    int texture;
    Controller *c;
    Actor *a;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->kind, 10, 108, 110, 40, &texture, 0x4EBD0);
    c = g_current_controller;
    owner->attachment = c->actor;
    c->actor->owner = c;
    c->actor->owned_texture = texture;
    a = c->actor;
    if (a->render & 0x10)
        a->x -= (int)c->field684;
    else
        a->x += (int)c->field684;
    animation_select_stream(1, 10);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}

void quan_chi_thrown_effect_impact(void)
{
    Actor *a;
    Controller *c;
    actor_clear_motion(g_current_controller->actor);
    a = g_current_controller->actor;
    if (a->render & 0x10)
        a->x = g_player_controller->actor->x + 0x1E00;
    else
        a->x = g_player_controller->actor->x - 0x1E00;
    g_current_controller->actor->y += 0x1E00;
    sfx_play_random_sound(0x1C4, 4, 0, sfx_pan_from_view());
    effect_spawn_x = g_current_controller->actor->x;
    effect_spawn_y = g_current_controller->actor->y - 0xE000;
    effect_spawn_z = g_current_controller->actor->z;
    c = controller_clone_alloc(0x100, model_launch_green_quads);
    c->arg0 = effect_spawn_x;
    c->arg1 = (struct Pickup *)effect_spawn_y;
    c->args[0] = effect_spawn_z;
    animation_select_stream(1, 13);
    animation_play_phase(2);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(g_current_controller->actor->owned_texture);
    controller_exit_current();
}

void quan_chi_thrown_effect_flight(void)
{
    u16 r;
    player_set_horizontal_velocity((byte *)g_current_controller->actor,
                                   (g_current_controller->actor->render & 0x10) ? -0x70000 : 0x70000);
    animation_rate_init(2);
    do {
        animation_rate_advance();
        controller_wait(1);
        r = strike_query(*(int *)(strike_lists_by_kind[g_current_controller->actor->kind] + 0x68), 0);
        if (r == 0x8000) break;
    } while (!actor_left_view(g_current_controller->actor, 0x50));
    if (r == 0x8000) {
        RESUME(quan_chi_thrown_effect_impact)
    }
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(g_current_controller->actor->owned_texture);
    controller_exit_current();
}
