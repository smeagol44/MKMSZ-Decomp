/* Button handlers that open the pause menu and the inventory. */
#include "action_calls.h"
#include "actors.h"

extern short loading_text_active;
extern short game_mode;
extern void dispatch_stage_loader(void);
extern int stage_id;
extern void pause_menu_process(void);
extern int field_8009A91C;
extern int field_800C11E0;
extern void wess_queue_global_resume(int);
extern short field_800C11AA;
extern short scheduler_mode;
extern void controller_exit_current(void);
extern Controller *controller_clone_alloc(int type, Process entry);
extern short player_buttons;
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

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void pause_stage_event_dispatch(void)
{
    int type;
    Process entry;

    if (loading_text_active != 0) {
        controller_exit_current();
    }
    if ((u16) game_mode == 2) {
        entry = pause_menu_process;
        type = 0x400;
        goto launch;
    }
    type = 0x15;
    if ((u16) game_mode == 0x18) {
        entry = dispatch_stage_loader;
        field_8009A91C = 1;
        stage_id = field_800C11E0;
launch:
        controller_clone_alloc(type, entry);
    }
    controller_exit_current();
}

/* A delayed release checks only scheduler mode. Even an intervening
 * inventory isolation cannot protect its input mode from this write. */
void pause_start_release(void)
{
    if (scheduler_mode == 1) {
        game_mode = 2;
        wess_queue_global_resume(1);
        scheduler_mode = 0;
        field_800C11AA = 0;
    }
    controller_exit_current();
}
