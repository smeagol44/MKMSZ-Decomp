#include "action_calls.h"
extern byte field_8009F988[];
extern int field_800C11A0;
extern int actor_top_fixed(Actor *), actor_bottom_fixed(Actor *);
extern void continue_panel_run(void);
extern void debris_run_piece_f90(void), debris_run_piece_f98(void), debris_run_piece_fbc(void);

void wind_player_torn_apart(void)
{
    int sum, half;
    Controller *c;
    int top, bottom;

    g_current_controller->action = 0x502;
    g_current_controller->health = 0;
    g_current_controller->field69C = 0xDEADBEEF;
    actor_set_input_map(g_current_controller->actor, (int)field_8009F988);
    actor_clear_motion(g_current_controller->actor);
    gameplay_sfx_wrapper(0x7B, 0, 0x40);
    player_actor->flags = (player_actor->flags & ~0x10) | 0x20;
    top = actor_top_fixed(player_actor);
    bottom = actor_bottom_fixed(player_actor);
    half = (top + bottom) >> 1;
    c = g_current_controller;
    field_800C11A0 = g_player_controller->floor_y;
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
