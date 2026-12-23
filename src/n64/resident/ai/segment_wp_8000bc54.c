#include "actors.h"
extern void enemy_poll_reactions(void);
extern void enemy_end_action(void);
extern void enemy_movement_hook_stub(void);
extern int enemy_floor_ahead(int a, int b);
extern int random_uniform(unsigned int n);
extern int random_permille(int n);
extern void controller_wait(int ticks);
extern void actor_clear_motion(Actor *a);
extern void actor_start_run(void);
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_rate_init(u16 period);
extern void animation_rate_advance(void);
extern int actor_faces_player(void);
extern int actor_outside_padded_view(Actor *a);

void fast_monk_sprint(void)
{
    short dist;
    int a, b;

    if ((u16)actor_faces_player() == 0x8000) {
        actor_clear_motion(g_current_controller->actor);
        animation_select_stream(0, 3);
        animation_rate_init(1);
        do {
            controller_wait(1);
            enemy_poll_reactions();
            animation_rate_advance();
        } while (*(int *)g_current_controller->stream);
    }
    dist = random_uniform(600) + 0xC7;
    actor_start_run();
    for (;;) {
        controller_wait(1);
        enemy_movement_hook_stub();
        animation_rate_advance();
        enemy_poll_reactions();
        if (!enemy_floor_ahead(-(int)g_current_controller->field6A0, 0x60))
            break;
        a = g_current_controller->actor->x >> 8;
        b = g_player_controller->actor->x >> 8;
        if ((a - b < 0 ? b - a : a - b) > dist)
            break;
    }
    if (actor_outside_padded_view(g_current_controller->actor)) {
        if (random_permille(500) == 0x8000) {
            if (g_player_controller->actor->x > g_current_controller->actor->x)
                g_current_controller->actor->x = g_player_controller->actor->x + 0x1C200;
            else
                g_current_controller->actor->x = g_player_controller->actor->x - 0x1C200;
        }
    }
    enemy_end_action();
}
