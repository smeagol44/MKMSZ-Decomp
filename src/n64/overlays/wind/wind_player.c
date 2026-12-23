/* Wind: player poses and movement special to this stage. */
#include "action_calls.h"
#include "restart.h"
#include "actors.h"

extern byte input_map_empty[];
extern byte input_map_attached[];
extern void animation_start_primary(short);
extern void player_enter_crouch(void);
extern void pickup_action(void);
extern signed char D_800EED7A;
extern signed char D_802ECE28;
extern byte D_802C11B0;
extern int debris_floor_y;
extern int actor_top_fixed(Actor *);
extern int actor_bottom_fixed(Actor *);
extern void continue_panel_run(void);
extern void debris_run_piece_f90(void);
extern void debris_run_piece_f98(void);
extern void debris_run_piece_fbc(void);

void wind_player_hold_pole(void)
{
    Actor *a = g_current_controller->actor;
    int dir = D_802ECE28;

    actor_set_input_map(a, (int) input_map_empty);
    special_lock = 1;
    D_802C11B0 = 1;
    actor_clear_motion(a);
    if (D_802ECE28 > 0) {
        a->roll = 0x400;
        a->draw_offset_x = 0x32;
        a->render &= ~0x10;
    } else if (D_802ECE28 < 0) {
        a->roll = -0x400;
        a->draw_offset_x = -0x1E;
        a->render |= 0x10;
    }
    actor_set_input_map(a, (int) input_map_attached);
    animation_select_stream(0, 0x46);
    animation_start_primary(0x46);
    g_current_controller->action = 0x30F;
    controller_wait(4);
    animation_play_phase(4);
    animation_rate_init(4);
    while (D_800EED7A) {
        animation_rate_advance();
        controller_wait(2);
    }
    a->draw_offset_x = 0;
    a->roll = 0;
    if (dir > 0)
        a->x += 0xC400;
    else
        a->x -= 0xC400;
    player_enter_crouch();
    special_lock = 0;
    RESUME_WITH_TARGET(pickup_action);
}

void wind_player_torn_apart(void)
{
    int sum, half;
    Controller *c;
    int top, bottom;

    g_current_controller->action = 0x502;
    g_current_controller->health = 0;
    g_current_controller->field69C = 0xDEADBEEF;
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    actor_clear_motion(g_current_controller->actor);
    gameplay_sfx_wrapper(0x7B, 0, 0x40);
    player_actor->flags = (player_actor->flags & ~0x10) | 0x20;
    top = actor_top_fixed(player_actor);
    bottom = actor_bottom_fixed(player_actor);
    half = (top + bottom) >> 1;
    c = g_current_controller;
    debris_floor_y = g_player_controller->floor_y;
    c->arg0 = 0xFFFB0000;
    c->args[7] = half + ((top + bottom) >> 2);
    c->args[6] = player_actor->x - 0x1400;
    controller_clone_alloc(0x15, debris_run_piece_f90);
    g_current_controller->args[6] = player_actor->x + 0x1400;
    controller_clone_alloc(0x15, debris_run_piece_f90);
    g_current_controller->args[7] -= half;
    g_current_controller->args[6] = player_actor->x - 0x1400;
    controller_clone_alloc(0x15, debris_run_piece_f98);
    g_current_controller->args[6] = player_actor->x + 0x1400;
    controller_clone_alloc(0x15, debris_run_piece_f98);
    g_current_controller->args[6] = player_actor->x;
    g_current_controller->args[7] = actor_top_fixed(player_actor);
    controller_clone_alloc(0x15, debris_run_piece_fbc);
    gameplay_sfx_wrapper(0x1A, 0, 0x40);
    controller_wait(0x78);
    continue_panel_run();
    controller_wait(10000);
}

void wind_decay_player_push(int *v)
{
    Actor *a = g_player_controller->actor;
    if (*v) {
        a->velocity_x = *v;
        if (*v < 0) *v += 0xA000;
        else *v -= 0xA000;
    }
}
