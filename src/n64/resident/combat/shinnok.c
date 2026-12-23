/* Shinnok: decisions, movement and effects. */
#include "stage_sound.h"
#include "actors.h"
#include "effect_spawn.h"
#include "action_calls.h"
#include "restart.h"

extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern byte *animation_select_stream(u16, short);
extern void animation_skip_phase(void);
extern int animation_advance(byte *);
extern void texture_release(int);
extern Controller *controller_clone_alloc(int, Process);
extern void controller_exit_current(void);
extern void actor_clear_motion(Actor *);
extern void animation_play_phase(u16);
extern void gameplay_sfx_wrapper(int, int, int);
extern void model_launch_purple_quads(void);
extern u16 strike_was_blocked;
extern int effect_spawn_x;
extern int effect_spawn_y;
extern int effect_spawn_z;
extern void reaction_preamble(int, int, int, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void animation_play_primary(u16, short);
extern void reaction_limit_streak_6_4(void);
extern void blood_start_for_victim(void);
extern int controller_opponent_side(Controller *);
extern void action_exit(Actor *);
#define ABS(x) ((x) < 0 ? -(x) : (x))
typedef struct {
    byte pad[0x5C];
    int strike23;
    byte pad60[8];
    int strike26;
} EffView;
extern EffView *strike_lists_by_kind[];
extern int strike_query(int, int);
extern int actor_left_view(Actor *, int);
extern void shinnok_thrown_effect_impact(void);
extern void actor_list_remove(Actor *, Actor **);
extern Actor *active_actors;

void shinnok_hover_step(int *speed, int target, int count)
{
    Actor *a = g_current_controller->actor;
    int i, y;
    y = a->y;
    if (y < target - 0x600 || target + 0x600 < y) {
        for (i = 0; i < count; i++) {
            y = a->y;
            a->velocity_y = (target - y) << 3;
            controller_wait(1);
        }
    } else {
        for (i = 0; i < count; i++) {
            a->velocity_y = *speed;
            y = a->y;
            if (*speed < 0 && y < target - 0x400) *speed = -*speed;
            if (*speed > 0 && target + 0x400 < y) *speed = -*speed;
            controller_wait(1);
        }
    }
}

void shinnok_gesture(u32 a, u32 b)
{
    Actor *actor = g_current_controller->actor;
    int i;
    sfx_play_random_sound(0x1DA, 2, 0, sfx_pan_from_view());
    animation_select_stream(1, 0);
    for (i = 0; i < 5; i++) {
        animation_advance((byte *)actor);
        shinnok_hover_step(a, b, 4);
    }
    animation_select_second_phase(65);
    for (i = 0; i < 4; i++) {
        animation_advance((byte *)actor);
        shinnok_hover_step(a, b, 4);
    }
    animation_select_second_phase(65);
    animation_skip_phase();
    for (i = 0; i < 4; i++) {
        animation_advance((byte *)actor);
        shinnok_hover_step(a, b, 4);
    }
    animation_select_second_phase(65);
    animation_skip_phase();
    animation_skip_phase();
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)actor);
        shinnok_hover_step(a, b, 4);
    }
    animation_select_stream(0, 0);
}

void shinnok_held_effect_2(void)
{
    int texture;
    Controller *c;
    Actor *a;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->kind, 2, 126, 40, 40, &texture, 0x2E66C);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->actor->x += 0x200;
    else
        g_current_controller->actor->x -= 0x200;
    c = g_current_controller;
    c->actor->y += 0x200;
    a = c->actor;
    owner->attachment = a;
    a->owned_texture = texture;
    c->actor->owner = c;
    animation_select_stream(1, 2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}

void shinnok_held_effect_4(void)
{
    int texture;
    Controller *c;
    Actor *a;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->kind, 4, 126, 100, 40, &texture, 0x2E66C);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->actor->x -= (int)g_current_controller->field684;
    else
        g_current_controller->actor->x += (int)g_current_controller->field684;
    c = g_current_controller;
    c->actor->y += *(int *)((byte *)c + 0x688);
    a = c->actor;
    owner->attachment = a;
    a->owned_texture = texture;
    c->actor->owner = c;
    animation_select_stream(1, 4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}

void shinnok_thrown_effect_impact(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c;
    if (strike_was_blocked == 1)
        gameplay_sfx_wrapper(0x1ca, 0, sfx_pan_from_view());
    else
        gameplay_sfx_wrapper(0x1cb, 0, sfx_pan_from_view());
    actor_clear_motion(a);
    animation_select_stream(1, 6);
    if (a->render & 0x10)
        a->x = g_player_controller->actor->x + 0x1e00;
    else
        a->x = g_player_controller->actor->x - 0x1e00;
    effect_spawn_x = a->x;
    effect_spawn_y = a->y - 0x10000;
    effect_spawn_z = a->z;
    c = controller_clone_alloc(0x100, model_launch_purple_quads);
    c->arg0 = effect_spawn_x;
    c->arg1 = (struct Pickup *)effect_spawn_y;
    c->args[0] = effect_spawn_z;
    animation_play_phase(2);
    texture_release(a->owned_texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void shinnok_thrown_effect_flight(void)
{
    u16 r;
    Actor *a = g_current_controller->actor;
    if (a->render & 0x10) a->velocity_x = -0x60000; else a->velocity_x = 0x60000;
    animation_rate_init(3);
    while ((r = strike_query(strike_lists_by_kind[a->kind]->strike23, 0)) != 0x8000) {
        animation_rate_advance();
        controller_wait(1);
        if (actor_left_view(a, 0x46)) break;
    }
    if (r == 0x8000) shinnok_thrown_effect_impact();
    texture_release(a->owned_texture);
    actor_list_remove(a, &active_actors);
    controller_exit_current();
}

int shinnok_turn_to_player(int arg0, int arg1)
{
    Actor *actor = g_current_controller->actor;
    u16 side = 0x10;
    u16 r = controller_opponent_side(g_current_controller);
    if (r == 0x8000)
        side = 0;
    else if (r == 0)
        goto out;
    if (side == (actor->render & 0x10))
        return 0x4000;
    animation_select_stream(0, 3);
    animation_advance((byte *)actor);
    shinnok_hover_step(arg0, arg1, 2);
    animation_advance((byte *)actor);
    shinnok_hover_step(arg0, arg1, 2);
    animation_advance((byte *)actor);
    shinnok_hover_step(arg0, arg1, 2);
    animation_select_stream(0, 0);
    return 0x8000;
out:;
}

void shinnok_taunt(u32 a, u32 b)
{
    Actor *actor = g_current_controller->actor;
    int i;
    sfx_play_random_sound(0x1D7, 3, 0, sfx_pan_from_view());
    for (i = 0; i < 30; i++) {
        shinnok_turn_to_player(a, b);
        animation_advance((byte *)actor);
        shinnok_hover_step(a, b, 3);
    }
}

void shinnok_light_hit(void)
{
    Actor *actor = g_current_controller->actor;
    reaction_preamble(0, 0, 0, (int)reaction_limit_streak_6_4);
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    blood_start_for_victim();
    actor_set_velocity_from_opponent(g_current_controller, actor, 0x1CCCC);
    animation_play_primary(4, 0x1C);
    action_exit(actor);
}

void shinnok_decaying_push(void)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = actor->x;
    g_current_controller->args[7] = actor->y;
    g_current_controller->arg0 = actor->z;
    blood_start_for_victim();
    reaction_preamble(0, 0, 0, 0);
    actor_set_velocity_from_opponent(g_current_controller, actor, 0x4F333);
    animation_select_stream(0, 0x1C);
    animation_advance((byte *)actor);
    controller_wait(2);
    animation_advance((byte *)actor);
    controller_wait(6);
    g_current_controller->args[6] = 10;
    do {
        controller_wait(1);
        {
            int speed = actor->velocity_x;
            actor_set_velocity_from_opponent(g_current_controller, actor, ABS(speed) - (ABS(speed) >> 6));
        }
    } while (--g_current_controller->args[6]);
    action_exit(actor);
}
