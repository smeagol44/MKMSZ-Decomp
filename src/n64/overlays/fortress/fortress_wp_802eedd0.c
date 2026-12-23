#include "actors.h"
extern Controller *controller_clone_alloc(int type, Process entry);
extern void launch_texture_groups(int);
extern void inventory_remove_all(int);
extern void fortress_wait_for_guards(void);
extern void fortress_watch_kind_1b_health(void);
extern void fortress_run_mirrored_effects(void);
extern void fortress_scan_scene_triggers(void);
extern short g_stage_selector;
extern short field_8009A8A0;
extern u16 amulet_flag;
extern int field_8009FBF0;
extern Controller *field_801AE548;
extern int *D_802C1790;
extern byte D_8009A8E0;
extern byte field_800C2458[];
extern byte field_801AE580[];

void fortress_setup_late_processes(void)
{
    int i;
    field_8009FBF0 = 1;
    if (*D_802C1790 > 0)
        launch_texture_groups(0);
    for (i = 0; i < 256; i++)
        field_800C2458[i] = 1;
    for (i = 0; i < 256; i++)
        field_801AE580[i] = 1;
    field_801AE548 = 0;
    amulet_flag = 0;
    D_8009A8E0 = 0;
    controller_clone_alloc(0x15, fortress_wait_for_guards);
    if (field_8009A8A0)
        controller_clone_alloc(0x15, fortress_watch_kind_1b_health);
    if (g_stage_selector == 9) {
        inventory_remove_all(0x23);
        controller_clone_alloc(0x15, fortress_run_mirrored_effects);
    }
    controller_clone_alloc(0x15, fortress_scan_scene_triggers);
}
