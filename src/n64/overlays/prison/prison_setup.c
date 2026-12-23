#include "action_calls.h"
#include "trigger_switch.h"
#include "pickup.h"

typedef struct {
    byte pad0[0x34];
    int z;
    short field38, count;
    byte pad3C[0xC];
} Region;

typedef struct {
    byte pad0[0x6F4];
    int arg[3];
} ControllerArgs;

extern Region *scene_objects;
extern int *field_802C1790, field_8009A630;
extern short field_802C1140, field_800EEB7C, g_stage_selector, field_8009A8CC;
extern byte field_800C2458[], field_801AE580[];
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

    field_802C1140 = 0;
    if (*field_802C1790 > 0)
        launch_texture_groups(0);
    value = 1;
    p = field_800C2458;
    for (i = 255; i >= 0; --i)
        p[i] = value;
    value = 1;
    p = field_801AE580;
    for (i = 255; i >= 0; --i)
        p[i] = value;
    /* Keep the last positive-count region in argument 6. */
    for (i = 0; i < field_8009A630; i++)
        if (scene_objects[i].count > 0)
            g_current_controller->args[6] = i;

    field_800C2458[31] = 0;
    field_800C2458[30] = 0;
    if (field_800EEB7C) {
        player_actor->flags |= 0x20;
        controller_clone_alloc(0x15, prison_play_intro);
    } else {
        controller_clone_alloc(0x70, enemy_command_interpret);
    }
    if (g_stage_selector == 1) {
        START_PASSAGE(0xE, 10, 2);
        field_802C1140 = 0;
    }
    if (g_stage_selector == 2) {
        START_PASSAGE(0xE1, 17, 4);
        field_800C2458[10] = 0;
        scene_trigger[2].active = 0;
        scene_objects[14].z += 218U;
        /* The selector is read again after the clone. */
        if (g_stage_selector == 2)
            field_802C1140 = 2;
    }
    if (g_stage_selector == 3) {
        START_PASSAGE(0x4C, 18, 6);
        field_802C1140 = 4;
        scene_blocks[17].x -= 101U;
        scene_trigger[5].active = 1;
    }
    if (g_stage_selector == 4) {
        scene_blocks[17].x -= 101U;
        scene_trigger[5].active = 1;
        field_800C2458[18] = 0;
        scene_trigger[6].active = 0;
        scene_objects[76].z += 218U;
        field_802C1140 = 8;
    }
    if (g_stage_selector == 5) {
        START_PASSAGE(0x87, 20, 9);
        if (field_8009A8CC)
            field_802C1140 = 0x20;
        else
            field_802C1140 = 0;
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
    g_current_controller->records = prison_records;
    controller_clone_alloc(0x15, pickup_manager);
    if (g_stage_selector >= 5 && g_stage_selector <= 9)
        controller_clone_alloc(0x15, prison_wait_for_late_scene);
}
