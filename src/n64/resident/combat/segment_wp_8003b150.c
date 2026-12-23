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
extern void func_8005DF48(void), func_8005E530(void), func_8005E7F4(void);
extern byte field_8009F988[];
extern int field_800C11A0;

void func_8003B150(void)
{
    int sum, half;
    g_current_controller->action = 0x502;
    g_current_controller->field654 = 0;
    g_current_controller->field69C = 0xDEADBEEF;
    actor_set_input_map(g_current_controller->actor, (int)field_8009F988);
    actor_clear_motion(g_current_controller->actor);
    gameplay_sfx_wrapper(0x1A, 0, sfx_pan_from_view());
    controller_wait(12);
    player_actor->flags = (player_actor->flags & ~0x10) | 0x20;
    sum = actor_top_fixed(player_actor) + actor_bottom_fixed(player_actor);
    half = sum >> 1;
    field_800C11A0 = g_player_controller->floor_y;
    g_current_controller->arg0 = 0;
    g_current_controller->args[7] = half + (sum >> 2);
    g_current_controller->args[6] = player_actor->x - 0x1400;
    controller_clone_alloc(0x15, func_8005DF48);
    g_current_controller->args[6] = player_actor->x + 0x1400;
    controller_clone_alloc(0x15, func_8005DF48);
    g_current_controller->args[7] -= half;
    g_current_controller->args[6] = player_actor->x - 0x1400;
    controller_clone_alloc(0x15, func_8005E7F4);
    g_current_controller->args[6] = player_actor->x + 0x1400;
    controller_clone_alloc(0x15, func_8005E7F4);
    g_current_controller->args[6] = player_actor->x;
    g_current_controller->args[7] = actor_top_fixed(player_actor);
    controller_clone_alloc(0x15, func_8005E530);
    controller_wait(60);
    continue_panel_run();
}
