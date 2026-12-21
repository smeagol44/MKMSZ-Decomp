#include "fortress_lifts.h"
#include "pickup.h"
#include "fortress_encounters.h"

extern void launch_texture_groups(int);
extern int scene_reverse_from_source(int, int);
extern void fortress_update_lifts(void), run_model_contact_hazards(void), fortress_scan_scene_triggers(void);
extern void fortress_run_three_encounters(void), fortress_process_award_changes(void), pickup_manager(void);
extern int field_8009FBF0;
extern Controller *field_801AE548;
extern int *D_802C1790;
extern byte D_8009A8E0;
extern byte field_800C2458[], field_801AE580[];
extern short field_802C1140;
extern short field_802F155C[], field_802F1584[];
extern Pickup fortress_records[];

#define NODE(i) field_80111FF8[field_802F15AC[i]]

void fortress_setup_stage_processes(void)
{
    int i, dy;

    field_8009FBF0 = 1;
    if (*D_802C1790 > 0)
        launch_texture_groups(0);
    for (i = 0; i < 256; i++)
        field_800C2458[i] = 1;
    for (i = 0; i < 256; i++)
        field_801AE580[i] = 1;

    field_802C1140 = 8;
    field_801AE548 = 0;
    D_8009A8E0 = 0;
    for (i = 0; i < 12; i++) {
        dy = i < 9 ? 0x52D : 0x546;
        LIFT(i).top = LIFT_FLOOR(i).field4 - 20;
        LIFT_FLOOR(i).field4 += dy;
        LIFT(i).bottom = LIFT_FLOOR(i).field4;
        LIFT_TRIGGER(i).y += 19 + dy;
        LIFT_TRIGGER(i).height -= 8;
        LIFT_TRIGGER(i).width += 30;
        LIFT_REGION(i).y += dy;
    }
    for (i = 0; i < 6; i++) {
        NODE(i).index = 0;
        NODE(i).base_x = NODE(i).x;
        NODE(i).base_y = NODE(i).y;
        NODE(i).base_z = NODE(i).z;
    }
    for (i = 0; i < 3; i++) {
        scene_reverse_from_source(field_802F15B8[i].first, field_802F15B8[i].first_source);
        scene_reverse_from_source(field_802F15B8[i].second, field_802F15B8[i].second_source);
    }

    field_800C2458[0x33] = field_800C2458[0x34] = field_800C2458[0x35] = 0;
    controller_clone_alloc(0x15, fortress_update_lifts);
    g_current_controller->args[6] = (u32)field_802F155C;
    g_current_controller->args[7] = (u32)field_802F1584;
    controller_clone_alloc(0x15, run_model_contact_hazards);
    controller_clone_alloc(0x15, fortress_scan_scene_triggers);
    controller_clone_alloc(0x15, fortress_run_three_encounters);
    controller_clone_alloc(0x15, fortress_process_award_changes);
    g_current_controller->arg0 = 9;
    g_current_controller->records = fortress_records;
    controller_clone_alloc(0x15, pickup_manager);
    field_8009FBF0 = 1;
}
