/* Special attacks of the three assassin kinds. */
#include "action_calls.h"
#include "actors.h"
#include "effect_spawn.h"

extern void fighter_drop_from_air_action(void);
extern void assassin_1_returning_projectile();
extern void controller_wait(int);
extern void animation_play_phase(u16);
extern byte *animation_select_stream(u16, short);
extern int animation_advance(byte *);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern int strike_test_contact_by_index(Actor *, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void action_begin(Actor *);
extern void sfx_play_random_sound(int, int, int, signed char);
extern int strike_query(int, int);
typedef struct {
    byte pad[0x4C];
    int strike19;
    int strike20;
} View;
extern View *strike_lists_by_kind[];
extern void texture_release(int);
extern void actor_prioritize_current_draw(void);
extern int actor_left_view(Actor *, int);
extern void model_launch_dark_blue_quads(void);
extern int effect_spawn_x;
extern int effect_spawn_y;
extern int effect_spawn_z;
extern void actor_set_velocity_toward_opponent(Controller *, Actor *, int);

void assassin_1_returning_projectile(void)
{
    int texture;
    int i;
    int result = 0x4000;
    int dx;
    spawn_effect_from_actor(g_current_controller->actor->kind, 1, 70, 30, 30, &texture, 0x33EDC);
    actor_prioritize_current_draw();
    if (g_current_controller->args[1] == 0x10) {
        g_current_controller->actor->x -= 0x5C00;
        dx = 0x8000;
        g_current_controller->actor->velocity_x = -0xA0000;
    } else {
        g_current_controller->actor->x += 0x5C00;
        dx = -0x8000;
        g_current_controller->actor->velocity_x = 0xA0000;
    }
    animation_select_stream(1, 1);
    i = 0;
    do {
        if (result == 0x4000)
            result = strike_test_contact_by_index(g_current_controller->actor, 0x11) & 0xFFFF;
        animation_advance((byte *)g_current_controller->actor);
        i++;
        controller_wait(1);
        g_current_controller->actor->velocity_x += dx;
        if (!(i & 7))
            sfx_play_random_sound(0x182, 3, 0, sfx_pan_from_view());
    } while (!actor_left_view(g_current_controller->actor, 0x8C));
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void assassin_1_returning_attack(void)
{
    action_begin_special(g_current_controller->actor);
    animation_select_stream(1U, 4);
    animation_play_phase(2U);
    controller_clone_alloc(0x800, assassin_1_returning_projectile);
    controller_wait(0x28);
    fighter_drop_from_air_action();
}

void assassin_3_double_strike(void)
{
    int state = 0x4000, i;
    action_begin(g_current_controller->actor);
    sfx_play_random_sound(0x17f, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 6);
    animation_play_phase(4);
    for (i = 0; i < 5; i++) {
        if (state == 0x4000)
            state = (u16)strike_query(
                strike_lists_by_kind[g_current_controller->actor->kind]->strike19, 0);
        controller_wait(1);
    }
    sfx_play_random_sound(0x17f, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase(4);
    state = 0x4000;
    for (i = 0; i < 5; i++) {
        if (state == 0x4000)
            state = (u16)strike_query(
                strike_lists_by_kind[g_current_controller->actor->kind]->strike20, 0);
        controller_wait(1);
    }
    controller_wait(30);
    animation_play_phase(4);
}

void assassin_3_thrown_effect_impact(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c;
    if (a->render & 0x10)
        a->x = g_player_controller->actor->x + 0x1E00;
    else
        a->x = g_player_controller->actor->x - 0x1E00;
    effect_spawn_x = g_current_controller->actor->x;
    effect_spawn_y = g_current_controller->actor->y - 0xD000;
    effect_spawn_z = g_current_controller->actor->z;
    c = controller_clone_alloc(0x100, model_launch_dark_blue_quads);
    c->arg0 = effect_spawn_x;
    c->arg1 = (struct Pickup *)effect_spawn_y;
    c->args[0] = effect_spawn_z;
    gameplay_sfx_wrapper(0x1AF, 0, sfx_pan_from_view());
    animation_select_second_phase(0x42);
    animation_play_phase(2);
    texture_release(g_current_controller->actor->owned_texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void assassin_2_dash(void)
{
    Actor *a = g_current_controller->actor;
    int r = 0x4000;
    int i;
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 0);
    actor_set_velocity_toward_opponent(g_current_controller, a, 0x40000);
    for (i = 0; i < 20; i++) {
        if (!(i & 7))
            sfx_play_random_sound(0x17F, 3, 0, sfx_pan_from_view());
        animation_advance((byte *)a);
        controller_wait(1);
        if (i >= 5)
            r = (u16)strike_test_contact_by_index(a, 0x10);
        if (r == 0x8000)
            break;
    }
    actor_clear_motion(a);
    if (r == 0x8000) {
        for (i = 0; i < 6; i++) {
            animation_advance((byte *)a);
            controller_wait(2);
        }
    }
    animation_select_second_phase(0x41);
    animation_play_phase(4);
    controller_wait(4);
}

void assassin_2_retreating_strike(void)
{
    int i, result = 0x4000;
    Actor *actor = g_current_controller->actor;
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 1);
    actor_set_velocity_from_opponent(g_current_controller, actor, 0x10000);
    i = 0;
    do {
        animation_advance((byte *)actor);
        controller_wait(3);
        i++;
    } while (i < 6);
    animation_advance((byte *)actor);
    for (i = 0; i < 3; i++) {
        controller_wait(1);
        if (result == 0x8000) continue;
        result = strike_test_contact_by_index(actor, 0x12) & 0xFFFF;
    }
    animation_select_second_phase(0x42);
    animation_play_phase(4);
}
