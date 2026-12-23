#include "action_calls.h"
#include "earth_regions.h"
#include "scene_block.h"
#include "trigger_switch.h"
#include "pickup.h"

extern byte field_802F5E20[];
extern short D_800A5F50;
extern short field_802F5E38;
extern short field_802F5DA2;
extern int camera_shake_level;
extern int field_802F5E24;
extern int field_802F5E28;
extern int field_802F5E40;
extern int *stage_texture_package;
extern byte scene_block_active[];
extern byte scene_floor_active[];
extern byte earth_802F5520;
extern u16 g_stage_selector;
extern short field_802F5974[];
extern int field_802F5C70[];
extern int field_802F59CC[];
extern int field_802F5A0C[];
extern int field_802F5A4C[];
extern int field_802F5A84[];
extern int field_802F5AC4[];
extern int field_802F5AFC[];
extern int field_802F5B3C[];
extern int field_802F5B7C[];
extern Trigger *scene_trigger;
extern Pickup earth_records[];
extern void launch_texture_groups(int);
extern void rope_start_all(void);
extern void earth_scan_scene_triggers(void);
extern void run_model_contact_hazards(void);
extern void earth_run_first_lift(void);
extern void earth_run_pillar(void);
extern void earth_run_encounter_gate(void);
extern void pickup_manager(void);
typedef struct {
    short value;
    byte pad[6];
} SlotView;
extern SlotView field_801AE720[];
/* The clone inherits args[6] before the next launch overwrites it. */
#define LAUNCH(record) \
    g_current_controller->args[6] = (u32)record; \
    controller_clone_alloc(0x15, earth_run_pillar)

void earth_setup_stage_processes(void)
{
    int i, one;
    int raised;
    byte *p;

    *(short *)field_802F5E20 = 1;
    D_800A5F50 = 2;
    field_802F5E38 = 0;
    camera_shake_level = 0;
    field_802F5E24 = 0;
    field_802F5DA2 = (difficulty + 2) * 512;
    if (*stage_texture_package > 0)
        launch_texture_groups(0);
    one = 1;
    p = scene_block_active;
    for (i = 255; i >= 0; i--)
        p[i] = one;
    one = 1;
    p = scene_floor_active;
    for (i = 255; i >= 0; i--)
        p[i] = one;
    for (i = 399; i >= 0; i--)
        field_801AE720[i].value = -1;
    if ((short)g_stage_selector >= 4) {
        field_801AE720[2].value = 0;
        field_801AE720[1].value = 0;
    }
    scene_floor_active[0x29] = 0;
    rope_start_all();
    for (i = 0; i < 4; i++)
        scene_objects[field_802F5974[i]].frame = 0;
    field_802F5E40 = 1;
    /* Slot 6 restores these eight Y coordinates together. Save the
     * unshifted origin before applying the 800-unit offset. */
    field_802F5E28 = scene_objects[0xDD].y;
    raised = (signed char)earth_802F5520;
    if (!raised) {
        scene_objects[0xDE].y -= 800;
        scene_objects[0xDF].y -= 800;
        scene_objects[0xE0].y -= 800;
        scene_objects[0xDD].y -= 800;
        scene_floors[11].y -= 800;
        scene_blocks[0x2E].y -= 800;
        scene_blocks[0x21].y -= 800;
        scene_blocks[0x2F].y -= 800;
    }
    scene_trigger[12].active = 0;
    controller_clone_alloc(0x15, earth_scan_scene_triggers);
    g_current_controller->args[6] = (u32)field_802F5C70;
    g_current_controller->args[7] = 0;
    controller_clone_alloc(0x15, run_model_contact_hazards);
    controller_clone_alloc(0x15, earth_run_first_lift);
    LAUNCH(field_802F59CC);
    LAUNCH(field_802F5A0C);
    LAUNCH(field_802F5A4C);
    LAUNCH(field_802F5A84);
    LAUNCH(field_802F5AC4);
    LAUNCH(field_802F5AFC);
    LAUNCH(field_802F5B3C);
    LAUNCH(field_802F5B7C);
    if ((short)g_stage_selector == 4)
        controller_clone_alloc(0x15, earth_run_encounter_gate);
    /* The stock reset also covers all 23 slots, including the extra three. */
    if (difficulty <= 0)
        g_current_controller->arg0 = 23;
    else
        g_current_controller->arg0 = 20;
    g_current_controller->arg1 = earth_records;
    controller_clone_alloc(0x15, pickup_manager);
}
