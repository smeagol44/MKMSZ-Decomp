#include "actors.h"
#include "restart.h"
extern void animation_select_stream(int, short);
extern int fighter_is_low(void);
extern int animation_advance(byte *);
extern void controller_wait(int);
extern void enemy_poll_reactions(void);
extern void enemy_end_action(void);
extern void enemy_act_play_three_frames(void);
void enemy_play_block_then_exit(void)
{
    g_current_controller->saved_entry = (Process)enemy_play_block_then_exit;
    g_current_controller->action = 0;
    if ((fighter_is_low() & 0xFFFF) == 0x4000) animation_select_stream(0, 12);
    else animation_select_stream(0, 6);
    g_current_controller->args[6] = (u32)g_current_controller->stream;
    g_current_controller->stream += 4;
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
    enemy_poll_reactions();
    g_current_controller->stream = (byte *)g_current_controller->args[6];
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
    if ((fighter_is_low() & 0xFFFF) == 0x8000) RESUME((Process)enemy_act_play_three_frames);
    enemy_end_action();
}
