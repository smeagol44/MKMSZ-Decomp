#include "actors.h"

extern void controller_exit_current(void);
extern Controller *controller_clone_alloc(int type, Process entry);
extern short game_mode;
extern short player_buttons;
extern int stage_id;
extern short g_stage_selector;
extern void inventory_menu_process(void);

void inventory_press_handler(void)
{
    Controller *player;

    if ((u16)game_mode != 2) controller_exit_current();
    /* Read the current Start level even though this job came from a prior edge. */
    if (!(*(volatile u16 *)&player_buttons & 0x800) &&
        stage_id != -1 && g_stage_selector > 0 &&
        (player = g_player_controller) != 0 && player->health != 0 &&
        ((u16)(player->action - 0x302) < 2 || player->action == 0x30F || player->rope_attached != 0))
        controller_clone_alloc(0x100, inventory_menu_process);
    controller_exit_current();
}
