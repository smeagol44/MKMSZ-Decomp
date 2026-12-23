#include "actors.h"
#include "restart.h"
extern int enemy_stop_motion(void);
extern void enemy_begin_backward_step(void);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);
extern void actor_face_opponent(Actor *actor);
extern void enemy_poll_reactions(void);
extern int actor_faces_player(void);
extern void enemy_turn_then_end(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))
int enemy_retreat_until_far(u16 count, short limit)
{
    int a, b;
    g_current_controller->saved_entry = (Process)enemy_retreat_until_far;
    actor_face_opponent(g_current_controller->actor);
    enemy_begin_backward_step();
    do {
        if ((u16)actor_faces_player() == 0x4000) RESUME(enemy_turn_then_end);
        controller_wait(1);
        animation_rate_advance();
        enemy_poll_reactions();
        a = g_current_controller->actor->x >> 8;
        b = g_player_controller->actor->x >> 8;
        if (ABS(a - b) > limit) break;
    } while (--count);
    return enemy_stop_motion() & 0xFFFF;
}
