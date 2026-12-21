#include "action_calls.h"
#include "scene_trigger.h"
#include "event_region.h"

/* Same 0xB8 record stride as wind_c.c. */
typedef struct { int field0, field4, field8; byte padC[0xAC]; } RecordB8;
extern RecordB8 *field_800C2568;
extern void wind_activate_trigger_37_with_sound(void);
extern void func_802F08EC(void);
extern short g_stage_selector;
extern Trigger *scene_trigger;
extern u32 stage_awards;
/* Seven tables of five pairs. The first table supplies the sentinel. */
typedef struct { short index, arg; } RegionPair;
extern RegionPair field_802F5F60[], field_802F5F74[], field_802F5F88[], field_802F5F9C[];
extern RegionPair field_802F5FB0[], field_802F5FC4[], field_802F5FD8[];

void wind_restore_selector_triggers(void)
{
    int i;

    if (g_stage_selector >= 8) {
        for (i = 0; field_802F5F60[i].index != -1; i++) {
            field_80111FF8[field_802F5F60[i].index].y += 32000;
            field_80111FF8[field_802F5F74[i].index].y += 32000;
            field_80111FF8[field_802F5F88[i].index].y += 32000;
            field_80111FF8[field_802F5F9C[i].index].y += 32000;
            field_80111FF8[field_802F5FB0[i].index].y += 32000;
            field_80111FF8[field_802F5FC4[i].index].y += 32000;
            field_80111FF8[field_802F5FD8[i].index].y += 32000;
        }
        field_800C2568[42].field4 += 32000;
        field_800C2568[43].field4 += 32000;
        field_800C2568[44].field4 += 32000;
        field_800C2568[45].field4 += 32000;
        field_800C2568[46].field4 += 32000;
        field_800C2568[47].field4 += 32000;
        field_800C2568[48].field4 += 32000;
        return;
    }
    if (stage_awards & 1) {
        scene_trigger[42].active = 0;
        controller_clone_alloc(0x15, wind_activate_trigger_37_with_sound);
    }
    if ((u32)((u16)g_stage_selector - 5) < 4U) {
        g_current_controller->args[6] = (u32)&scene_trigger[11];
        controller_clone_alloc(0x15, func_802F08EC);
        scene_trigger[11].active = 0;
    }
}
