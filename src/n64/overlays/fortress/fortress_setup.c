#include "actors.h"

extern Controller *controller_clone_alloc(int type, Process entry);
extern void launch_texture_groups(int);
extern void inventory_remove_all(int);
extern void fortress_wait_for_guards(void);
extern void fortress_watch_quan_chi_health(void);
extern void fortress_run_mirrored_effects(void);
extern void fortress_scan_scene_triggers(void);
extern short g_stage_selector;
extern short field_8009A8A0;
extern u16 amulet_flag;
extern int backdrop_hidden;
extern Controller *boss_controller;
extern int *stage_texture_package;
extern byte D_8009A8E0;
extern byte scene_block_active[];
extern byte scene_floor_active[];

void fortress_setup_late_processes(void)
{
    int i;
    backdrop_hidden = 1;
    if (*stage_texture_package > 0)
        launch_texture_groups(0);
    for (i = 0; i < 256; i++)
        scene_block_active[i] = 1;
    for (i = 0; i < 256; i++)
        scene_floor_active[i] = 1;
    boss_controller = 0;
    amulet_flag = 0;
    D_8009A8E0 = 0;
    controller_clone_alloc(0x15, fortress_wait_for_guards);
    if (field_8009A8A0)
        controller_clone_alloc(0x15, fortress_watch_quan_chi_health);
    if (g_stage_selector == 9) {
        inventory_remove_all(0x23);
        controller_clone_alloc(0x15, fortress_run_mirrored_effects);
    }
    controller_clone_alloc(0x15, fortress_scan_scene_triggers);
}
