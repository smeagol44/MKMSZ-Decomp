#include "action_calls.h"
#include "trigger_switch.h"
#include "pickup.h"

typedef struct {
    byte pad0[0x34];
    int z;
    short flags, count;
    byte pad3C[0xC];
} Region;

typedef struct {
    byte pad0[0x6F4];
    int arg[3];
} ControllerArgs;

extern Region *scene_objects;
extern int *stage_texture_package, scene_object_count;
extern short enemy_command_signals, field_800EEB7C, g_stage_selector, undead_scorpion_flag;
extern byte scene_block_active[], scene_floor_active[];
extern Trigger *scene_trigger, *scene_blocks;
extern Pickup prison_records[];
extern u16 field_802F26D0[];
extern byte field_802F2460[], field_802F2510[], field_802F24B8[], field_802F2568[], field_802F25C0[];
extern void launch_texture_groups(int), enemy_command_interpret(void);
extern int texture_acquire(short, short);
extern void prison_play_intro(void), prison_run_passage_sequence(void);
extern void prison_scan_scene_triggers(void), prison_animate_following_objects(void), prison_schedule_crushers(void);
extern void prison_run_lift(void), pickup_manager(void), prison_wait_for_late_scene(void);

#define START_PASSAGE(id, slot, trigger) {                        \
    ((ControllerArgs *)g_current_controller)->arg[0] = (id);      \
    ((ControllerArgs *)g_current_controller)->arg[1] = (slot);    \
    ((ControllerArgs *)g_current_controller)->arg[2] = (trigger); \
    controller_clone_alloc(0x15, prison_run_passage_sequence);   \
}
#define START_RECORD(record) {                                    \
    g_current_controller->arg0 = (int)(record);                   \
    controller_clone_alloc(0x56, prison_run_lift);                \
}

void prison_setup_stage_processes(void)
{
    int i, value;
    byte *p;

    enemy_command_signals = 0;
    if (*stage_texture_package > 0)
        launch_texture_groups(0);
    value = 1;
    p = scene_block_active;
    for (i = 255; i >= 0; --i)
        p[i] = value;
    value = 1;
    p = scene_floor_active;
    for (i = 255; i >= 0; --i)
        p[i] = value;
    /* Keep the last positive-count region in argument 6. */
    for (i = 0; i < scene_object_count; i++)
        if (scene_objects[i].count > 0)
            g_current_controller->args[6] = i;

    scene_block_active[31] = 0;
    scene_block_active[30] = 0;
    if (field_800EEB7C) {
        player_actor->flags |= 0x20;
        controller_clone_alloc(0x15, prison_play_intro);
    } else {
        controller_clone_alloc(0x70, enemy_command_interpret);
    }
    if (g_stage_selector == 1) {
        START_PASSAGE(0xE, 10, 2);
        enemy_command_signals = 0;
    }
    if (g_stage_selector == 2) {
        START_PASSAGE(0xE1, 17, 4);
        scene_block_active[10] = 0;
        scene_trigger[2].active = 0;
        scene_objects[14].z += 218U;
        /* The selector is read again after the clone. */
        if (g_stage_selector == 2)
            enemy_command_signals = 2;
    }
    if (g_stage_selector == 3) {
        START_PASSAGE(0x4C, 18, 6);
        enemy_command_signals = 4;
        scene_blocks[17].x -= 101U;
        scene_trigger[5].active = 1;
    }
    if (g_stage_selector == 4) {
        scene_blocks[17].x -= 101U;
        scene_trigger[5].active = 1;
        scene_block_active[18] = 0;
        scene_trigger[6].active = 0;
        scene_objects[76].z += 218U;
        enemy_command_signals = 8;
    }
    if (g_stage_selector == 5) {
        START_PASSAGE(0x87, 20, 9);
        if (undead_scorpion_flag)
            enemy_command_signals = 0x20;
        else
            enemy_command_signals = 0;
    }
    controller_clone_alloc(0x15, prison_scan_scene_triggers);
    controller_clone_alloc(0x15, prison_animate_following_objects);
    controller_clone_alloc(0x15, prison_schedule_crushers);
    field_802F26D0[0] = texture_acquire(27, 26);
    field_802F26D0[1] = texture_acquire(27, 26);
    field_802F26D0[2] = texture_acquire(27, 26);
    field_802F26D0[3] = texture_acquire(27, 26);
    /* The second and third records are started out of address order. */
    START_RECORD(field_802F2460);
    START_RECORD(field_802F2510);
    START_RECORD(field_802F24B8);
    START_RECORD(field_802F2568);
    START_RECORD(field_802F25C0);
    g_current_controller->arg0 = 10;
    g_current_controller->arg1 = prison_records;
    controller_clone_alloc(0x15, pickup_manager);
    if (g_stage_selector >= 5 && g_stage_selector <= 9)
        controller_clone_alloc(0x15, prison_wait_for_late_scene);
}
