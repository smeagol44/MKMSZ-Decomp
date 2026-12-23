#include "actors.h"

extern void controller_exit_current(void);
extern Controller *controller_clone_alloc(int type, Process entry);
extern short field_802ECE18;
extern short field_800BF2EE;
extern int stage_id;
extern short g_stage_selector;
extern void inventory_menu_process(void);

void inventory_press_handler(void)
{
    Controller *player;

    if ((u16)field_802ECE18 != 2) controller_exit_current();
    /* Read the current Start level even though this job came from a prior edge. */
    if (!(*(volatile u16 *)&field_800BF2EE & 0x800) &&
        stage_id != -1 && g_stage_selector > 0 &&
        (player = g_player_controller) != 0 && player->health != 0 &&
        ((u16)(player->action - 0x302) < 2 || player->action == 0x30F || player->rope_attached != 0))
        controller_clone_alloc(0x100, inventory_menu_process);
    controller_exit_current();
}
