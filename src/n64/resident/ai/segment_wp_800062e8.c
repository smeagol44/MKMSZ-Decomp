#include "actors.h"
extern void animation_select_stream(int, int);
extern int animation_advance(Actor *a);
extern void controller_wait(int);
extern void enemy_poll_reactions(void);
void enemy_play_crouch_frames(void)
{
    g_current_controller->saved_entry = enemy_play_crouch_frames;
    g_current_controller->action = 0x301;
    animation_select_stream(0, 4);
    g_current_controller->args[6] = (u32)g_current_controller->stream;
    g_current_controller->stream += 8;
    animation_advance(g_current_controller->actor);
    controller_wait(2);
    enemy_poll_reactions();
    g_current_controller->stream = (byte *)g_current_controller->args[6] + 4;
    animation_advance(g_current_controller->actor);
    controller_wait(2);
    enemy_poll_reactions();
    g_current_controller->stream = (byte *)g_current_controller->args[6];
    animation_advance(g_current_controller->actor);
    controller_wait(2);
}
