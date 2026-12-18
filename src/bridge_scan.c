#include "action_calls.h"
#include "trigger_switch.h"

extern Trigger *scene_trigger;
extern int scene_trigger_count, D_800BF2E0, D_801AE43C, field_800C11FC;
extern u16 field_800C2406;
extern u16 field_800A5FA0;
extern void func_80035D34(int), bridge_802ED880(void);
extern void func_802ED888(Trigger *), func_802EDDCC(Trigger *);

static __inline__ void dispatch(Trigger *t)
{
    switch ((u32)t->flags & 0xC000) {
    case 0:
        bridge_802ED880();
        break;
    case 0x4000:
        break;
    case 0x8000:
        func_802ED888(t);
        break;
    case 0xC000:
        func_802EDDCC(t);
        break;
    }
}

void func_802ED5EC(void)
{
    int i, old10, old1C, changed;

    field_802909EC = 0xBB800;
    for (;;) {
        controller_wait(2);
        if (player_actor && player_actor->y > field_802909EC + 0x10000) {
            field_800A5FA0 = 0;
            func_80035D34(1);
        }
        trigger_window.field8 = D_800BF2E0;
        trigger_window.fieldC = D_801AE43C;
        trigger_window.field14 = field_800C11FC;
        trigger_window.field18 = field_802909EC;
        old10 = trigger_window.field10;
        old1C = trigger_window.field1C;
        field_800C2406 = 0;
        trigger_window.field10 = 0;
        trigger_window.field1C = 0;
        field_8009FBF8 = 0;
        field_8009FC08 = 0;
        for (i = 0; i < scene_trigger_count; i++) {
            if (scene_trigger[i].active && scene_trigger[i].flags && g_player_controller != 0) {
                int x = g_player_controller->actor->x >> 8;
                int y = g_player_controller->actor->y >> 8;
                if (scene_trigger[i].y >= y && y >= scene_trigger[i].y - scene_trigger[i].height) {
                    int lim, w;
                    lim = scene_trigger[i].x;
                    w = scene_trigger[i].width >> 1;
                    if (x >= lim - w && lim + w >= x)
                        dispatch(&scene_trigger[i]);
                }
            }
        }
        /* Keep this comparison separate. Both later reads observe the post-scan window. */
        changed = old10 != trigger_window.field10;
        if (changed && trigger_window.field0 == 0x400 && trigger_window.field10 == 1)
            trigger_window.field0 = 0;
        if (old1C != trigger_window.field1C && trigger_window.field1C == 1 && trigger_window.field0 > 0x300)
            trigger_window.field0 = 0;
    }
}
