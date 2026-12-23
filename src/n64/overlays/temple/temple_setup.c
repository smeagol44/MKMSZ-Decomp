#include "action_calls.h"
#include "pickup.h"
#include "trigger_switch.h"
#include "event_region.h"

#include "actor_slots.h"

extern int *field_802C1790;
extern int field_8009FC54, field_802F19E8;
extern short field_800C11B2, field_802C1A8C, field_8009FBE8, g_stage_selector;
extern byte field_800C2458[], field_801AE580[], *pickup_resources;
extern Trigger *scene_trigger, *scene_blocks;
extern struct Pickup temple_records[];
extern void launch_texture_groups(int), rope_start_all(void);
extern int palette_acquire(byte *, short, short);
extern void temple_watch_exit_triggers(void), temple_run_crushing_column(void), temple_move_map_trigger_regions(void);
extern void temple_scan_scene_triggers(void), temple_wait_for_trigger_13_action(void), temple_monitor_gates(void);
extern void temple_map(void), pickup_manager(void);

/* The cloned process reads the actor word as a delay. The stream word
 * also carries a small integer here, zero for the first column only. */
#define START_COLUMN(id, stream_word) {                     \
    g_current_controller->actor = (Actor *)60;              \
    g_current_controller->stream = (byte *)(stream_word);   \
    g_current_controller->args[6] = (id);                   \
    g_current_controller->args[7] = 324;                    \
    controller_clone_alloc(0x15, temple_run_crushing_column);            \
}

void temple_setup_stage_processes(void)
{
    int i;
    byte *p;
    int value;

    field_800C11B2 = 0;
    field_8009FC54 = 0;
    if (*field_802C1790 > 0)
        launch_texture_groups(0);
    value = 1;
    p = field_800C2458;
    for (i = 255; i >= 0; --i)
        p[i] = value;
    field_800C2458[13] = 0;
    field_800C2458[12] = 0;
    value = 1;
    p = field_801AE580;
    for (i = 255; i >= 0; --i)
        p[i] = value;
    for (i = 399; i >= 0; --i)
        field_801AE720[i].value = -1;
    if (field_802C1A8C)
        field_802F19E8 = palette_acquire(pickup_resources + 0xD1A4, 256, 0);

    if (g_stage_selector >= 2) {
        field_801AE720[1].value = 0;
        scene_trigger[19].active = 0;
    }
    if (g_stage_selector >= 3)
        for (i = 7; i >= 0; --i)
            field_801AE720[i].value = 0;
    if (g_stage_selector == 5) {
        scene_trigger[0].flags &= ~0x80;
        scene_blocks[16].y -= 870U;
        scene_objects[296].y -= 870U;
        scene_objects[330].y -= 870U;
        controller_clone_alloc(0x15, temple_watch_exit_triggers);
    }

    field_800C2458[16] = 1;
    field_800C2458[15] = 0;
    field_800C2458[14] = 0;
    field_800C2458[7] = 0;
    field_800C2458[6] = 0;
    START_COLUMN(0x137, 0);
    START_COLUMN(0x138, 60);
    START_COLUMN(0x139, 60);
    START_COLUMN(0x13A, 60);
    rope_start_all();
    controller_clone_alloc(0x15, temple_map);
    controller_clone_alloc(0x15, temple_move_map_trigger_regions);
    controller_clone_alloc(0x15, temple_scan_scene_triggers);
    if (g_stage_selector == 1)
        controller_clone_alloc(0x15, temple_wait_for_trigger_13_action);
    else
        field_8009FBE8 = 0;
    controller_clone_alloc(0x15, temple_monitor_gates);

    if (difficulty <= 0)
        g_current_controller->arg0 = 7;
    else
        g_current_controller->arg0 = 4;
    g_current_controller->records = temple_records;
    controller_clone_alloc(0x15, pickup_manager);
}
