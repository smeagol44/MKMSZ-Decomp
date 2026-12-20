#include "action_calls.h"
#include "scene_trigger.h"
#include "pickup.h"

extern byte field_802F5E20[];
extern short D_800A5F50, field_802F5E38, field_802F5DA2;
extern int field_8009FC54, field_802F5E24, field_802F5E28, field_802F5E40;
extern int *field_802C1790;
extern byte field_800C2458[], field_801AE580[];
extern byte earth_802F5520;
extern u16 g_stage_selector;
extern short field_802F5974[];
extern int field_802F5C70[], field_802F59CC[], field_802F5A0C[], field_802F5A4C[];
extern int field_802F5A84[], field_802F5AC4[], field_802F5AFC[], field_802F5B3C[], field_802F5B7C[];
extern Trigger *scene_trigger;
extern Pickup earth_records[];
extern void launch_texture_groups(int), func_800366B4(void);
extern void earth_scan_scene_triggers(void), func_8003B340(void), earth_run_first_lift(void);
extern void func_802F2038(void), earth_run_encounter_gate(void), pickup_manager(void);

typedef struct {
    short value;
    byte pad[6];
} SlotView;
typedef struct {
    byte pad0[0x30];
    int field30;
    byte pad34[0x10];
    int index;
} Record48;
typedef struct {
    int field0, field4;
    byte pad8[0xB0];
} RecordB8;
typedef struct {
    int field0, field4;
    byte pad8[0x34];
} Record3C;
extern SlotView field_801AE720[];
extern Record48 *field_80111FF8;
extern RecordB8 *field_800C2568;
extern Record3C *field_802E729C;

/* The clone inherits args[6] before the next launch overwrites it. */
#define LAUNCH(record) \
    g_current_controller->args[6] = (u32)record; \
    controller_clone_alloc(0x15, func_802F2038)

void earth_setup_stage_processes(void)
{
    int i, one;
    int raised;
    byte *p;

    *(short *)field_802F5E20 = 1;
    D_800A5F50 = 2;
    field_802F5E38 = 0;
    field_8009FC54 = 0;
    field_802F5E24 = 0;
    field_802F5DA2 = (difficulty + 2) * 512;
    if (*field_802C1790 > 0)
        launch_texture_groups(0);
    one = 1;
    p = field_800C2458;
    for (i = 255; i >= 0; i--)
        p[i] = one;
    one = 1;
    p = field_801AE580;
    for (i = 255; i >= 0; i--)
        p[i] = one;
    for (i = 399; i >= 0; i--)
        field_801AE720[i].value = -1;
    if ((short)g_stage_selector >= 4) {
        field_801AE720[2].value = 0;
        field_801AE720[1].value = 0;
    }
    field_801AE580[0x29] = 0;
    func_800366B4();
    for (i = 0; i < 4; i++)
        field_80111FF8[field_802F5974[i]].index = 0;
    field_802F5E40 = 1;
    field_802F5E28 = field_80111FF8[0xDD].field30;
    raised = (signed char)earth_802F5520;
    if (!raised) {
        field_80111FF8[0xDE].field30 -= 800;
        field_80111FF8[0xDF].field30 -= 800;
        field_80111FF8[0xE0].field30 -= 800;
        field_80111FF8[0xDD].field30 -= 800;
        field_800C2568[11].field4 -= 800;
        field_802E729C[0x2E].field4 -= 800;
        field_802E729C[0x21].field4 -= 800;
        field_802E729C[0x2F].field4 -= 800;
    }
    scene_trigger[12].active = 0;
    controller_clone_alloc(0x15, earth_scan_scene_triggers);
    g_current_controller->args[6] = (u32)field_802F5C70;
    g_current_controller->args[7] = 0;
    controller_clone_alloc(0x15, func_8003B340);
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
    g_current_controller->records = earth_records;
    controller_clone_alloc(0x15, pickup_manager);
}
