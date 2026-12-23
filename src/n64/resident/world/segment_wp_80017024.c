#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern int stage_id;
extern int frame_hold_count;
extern byte enemies_held;
extern short field_800EEB7C;
extern int gameplay_hold;
extern short gameplay_started;
extern short field_802C1A8C;
extern short game_mode;
extern short scheduler_mode;

/* A separate class 0x75 clone owns this transition. A loader may have
 * finished allocating the player and HUD without ever reaching mode 7. */
void stage_enable_gameplay(void)
{
    game_mode = 7;
    controller_wait(8);
    while (controller_find_masked(0x101, 0xFFFF))
        controller_wait(2);
    while (frame_hold_count > 0)
        controller_wait(2);
    if ((stage_id == 0 && field_802C1A8C) || (stage_id == 4 && field_800EEB7C))
        gameplay_hold = 1;
    else
        gameplay_hold = 0;
    gameplay_started = 1;
    enemies_held = 0;
    game_mode = 2;
    scheduler_mode = 0;
    controller_exit_current();
}
