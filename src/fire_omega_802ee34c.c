#include "action_calls.h"
#include "trigger_switch.h"

extern Trigger *scene_trigger;
extern int scene_trigger_count, field_8009FBF0, D_800BF2E0, D_801AE43C, field_800C11FC;
extern u16 field_800C2406;
extern byte field_802F18C0[];
extern short fire_802F1900, fire_802F18C4, field_802F18F8;
extern void func_80035D34(int), fire_802EE6C4(void);
extern void func_802EE6CC(Trigger *), func_802EE970(Trigger *);

void func_802EE34C(void)
{
    int i, old10, old1C;

    int count = scene_trigger_count;

    /* Stock counts through the initial trigger list before the first wait. */
    for (i = 0; i < count; i++)
        ;
    for (;;) {
        controller_wait(2);
        if (player_actor && player_actor->y > field_802909EC + 0x40000)
            func_80035D34(5);
        trigger_window.field8 = D_800BF2E0;
        trigger_window.fieldC = D_801AE43C;
        trigger_window.field14 = field_800C11FC;
        trigger_window.field18 = field_802909EC;
        old10 = trigger_window.field10;
        old1C = trigger_window.field1C;
        field_800C2406 = 0;
        fire_802F1900 = 0;
        *(short *)field_802F18C0 = 0;
        fire_802F18C4 = 0;
        trigger_window.field10 = 0;
        trigger_window.field1C = 0;
        field_8009FBF8 = 0;
        field_8009FC08 = 0;
        field_8009FBF0 = 0;
        for (i = 0; i < scene_trigger_count; i++) {
            if (scene_trigger[i].active && scene_trigger[i].flags && g_player_controller != 0) {
                int x = g_player_controller->actor->x >> 8;
                int y = g_player_controller->actor->y >> 8;
                int lim, dz;

                if ((scene_trigger[i].flags & 0xFFF) == 0x50) {
                    if (scene_trigger[i].height > scene_trigger[i].width)
                        lim = scene_trigger[i].height >> 1;
                    else
                        lim = scene_trigger[i].width >> 1;
                } else if (scene_trigger[i].height < scene_trigger[i].width)
                    lim = scene_trigger[i].height >> 1;
                else
                    lim = scene_trigger[i].width >> 1;
                dz = g_player_controller->actor->z >> 8;
                if (((dz - scene_trigger[i].field8) < 0 ? scene_trigger[i].field8 - dz : dz - scene_trigger[i].field8) > lim)
                    continue;
                if (scene_trigger[i].y >= y && y >= scene_trigger[i].y - scene_trigger[i].height) {
                    int w;
                    /* lim is reused for the trigger x; a separate local changes the registers. */
                    lim = scene_trigger[i].x;
                    w = scene_trigger[i].width >> 1;
                    if (x >= lim - w && lim + w >= x) {
                        switch ((u32)scene_trigger[i].flags & 0xC000) {
                        case 0:
                            fire_802EE6C4();
                            break;
                        case 0x4000:
                            break;
                        case 0x8000:
                            func_802EE6CC(&scene_trigger[i]);
                            break;
                        case 0xC000:
                            func_802EE970(&scene_trigger[i]);
                            break;
                        }
                    }
                }
            }
        }
        if (old10 != trigger_window.field10 && trigger_window.field0 == 0x400 && trigger_window.field10 == 1)
            trigger_window.field0 = 0;
        if (old1C != trigger_window.field1C && trigger_window.field1C == 1 && trigger_window.field0 > 0x300)
            trigger_window.field0 = 0;
        if (!fire_802F1900 && field_802F18F8)
            field_802F18F8 = 0;
    }
}
