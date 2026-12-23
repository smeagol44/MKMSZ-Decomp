#include "actors.h"
extern void enemy_poll_reactions(void);
extern void enemy_end_action(void);
extern int random_uniform(int);
extern void controller_wait(int ticks);
extern byte *animation_select_stream(u16 bank, short index);
extern int animation_advance(byte *);
extern void actor_face_opponent(Actor *actor);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);

void enemy_reappear_near_player(void)
{
    int dist = random_uniform(300) + 100;
    int i;
    actor_face_opponent(g_current_controller->actor);
    dist <<= 8;
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->actor->x = g_player_controller->actor->x + dist;
    else
        g_current_controller->actor->x = g_player_controller->actor->x - dist;
    if (g_current_controller->actor->x < 0x5D00)
        g_current_controller->actor->x += 0x32000;
    if (g_current_controller->actor->x > 0x333CB)
        g_current_controller->actor->x -= 0x32000;
    animation_select_stream(1, 13);
    gameplay_sfx_wrapper(0xF7, 0, sfx_pan_from_view());
    for (i = 0; i < 16; i++) {
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(1);
        if (i >= 6)
            enemy_poll_reactions();
    }
    enemy_end_action();
}
