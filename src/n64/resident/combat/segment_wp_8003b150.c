#include "actors.h"
extern Controller *controller_clone_alloc(int type, Process entry);
extern void controller_wait(int ticks);
extern void actor_set_input_map(Actor *a, int value);
extern void actor_clear_motion(Actor *a);
extern int actor_top_fixed(Actor *a);
extern int actor_bottom_fixed(Actor *a);
extern void continue_panel_run(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern void debris_run_piece_f90(void), debris_run_piece_fbc(void), debris_run_piece_f98(void);
extern byte input_map_empty[];
extern int debris_floor_y;

void player_death_by_contact(void)
{
    int sum, half;
    g_current_controller->action = 0x502;
    g_current_controller->health = 0;
    g_current_controller->field69C = 0xDEADBEEF;
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    actor_clear_motion(g_current_controller->actor);
    gameplay_sfx_wrapper(0x1A, 0, sfx_pan_from_view());
    controller_wait(12);
    player_actor->flags = (player_actor->flags & ~0x10) | 0x20;
    sum = actor_top_fixed(player_actor) + actor_bottom_fixed(player_actor);
    half = sum >> 1;
    debris_floor_y = g_player_controller->floor_y;
    g_current_controller->arg0 = 0;
    g_current_controller->args[7] = half + (sum >> 2);
    g_current_controller->args[6] = player_actor->x - 0x1400;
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
    controller_wait(60);
    continue_panel_run();
}
