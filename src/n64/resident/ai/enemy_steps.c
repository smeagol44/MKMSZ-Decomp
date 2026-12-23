#include "actors.h"

extern int controller_opponent_side(Controller *);
extern void enemy_turn_then_end(void);
extern void enemy_begin_forward_step(void);
extern void enemy_poll_reactions(void);
extern void enemy_movement_hook_stub(void);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);
extern void actor_face_opponent(Actor *actor);
extern int actor_faces_player(void);
extern void enemy_begin_backward_step(void);

void enemy_set_jump_toward(void)
{
    int v;
    if (controller_opponent_side(g_current_controller) == 0x8000) {
        v = 0x39999;
        g_current_controller->args[4] = 0x64CCC;
        g_current_controller->arg1 = (void *)0x1A;
        g_current_controller->args[7] = v;
        g_current_controller->arg0 = 0x1B;
    } else {
        v = -0x39999;
        g_current_controller->args[4] = -0x64CCC;
        g_current_controller->arg0 = 0x1A;
        g_current_controller->args[7] = v;
        g_current_controller->arg1 = (void *)0x1B;
    }
}

void enemy_set_jump_away(void)
{
    int v;
    if (controller_opponent_side(g_current_controller) == 0x4000) {
        v = 0x39999;
        g_current_controller->args[4] = 0x64CCC;
        g_current_controller->arg1 = (void *)0x1A;
        g_current_controller->args[7] = v;
        g_current_controller->arg0 = 0x1B;
    } else {
        v = -0x39999;
        g_current_controller->args[4] = -0x64CCC;
        g_current_controller->arg0 = 0x1A;
        g_current_controller->args[7] = v;
        g_current_controller->arg1 = (void *)0x1B;
    }
}

void enemy_step_forward_until(u16 count, int (*fn)(void))
{
    g_current_controller->saved_entry = (Process)enemy_step_forward_until;
    actor_face_opponent(g_current_controller->actor);
    enemy_begin_forward_step();
    do {
        if ((u16)actor_faces_player() == 0x4000) enemy_turn_then_end();
        controller_wait(1);
        enemy_movement_hook_stub();
        animation_rate_advance();
        enemy_poll_reactions();
        if ((u16)fn() == 0x8000) break;
    } while (--count);
}

void enemy_step_back_until(u16 count, int (*fn)(void))
{
    g_current_controller->saved_entry = (Process)enemy_step_back_until;
    actor_face_opponent(g_current_controller->actor);
    enemy_begin_backward_step();
    do {
        if ((u16)actor_faces_player() == 0x4000) enemy_turn_then_end();
        controller_wait(1);
        animation_rate_advance();
        enemy_poll_reactions();
        if ((u16)fn() == 0x8000) break;
    } while (--count);
}
