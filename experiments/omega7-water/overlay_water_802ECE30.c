/* Review only. The clone at 802ECF70 has no failure path before
 * the halfword store through its result. See the adjacent README. */
#include "action_calls.h"
#include "event_region.h"

extern int D_800BF2E0;
extern int D_801AE43C;
extern u32 arena_bump_alloc(u32 size);
extern int field_8009A630;
extern int field_8009FC00;
extern int field_8009FC10;
extern int field_800C11FC;
extern int field_800EEC1C;
extern Controller *field_801AE548;
extern int field_802909EC;
extern int *field_802C1790;
extern byte field_802C1870[];
extern signed char field_802C187B;
extern int field_802E72C8;
extern byte *field_802E82B4;
extern void func_80024108(int slot, u32 mode);
extern u32 func_80024508(short index, u32 base);
extern void func_80037CD0(int);
extern void func_800380EC(void);
extern void func_800385A0(void);
extern void func_8003BE94(void);
extern void func_800649F8(void);
extern int func_80065CE0(int i);
extern void func_80071B20(void);
extern void func_80080A88(int id, int arg, int extra);
extern void func_802ED7A8(void);
extern short g_stage_selector;
extern byte *pickup_resources;
extern int raw_file_load(int id, void *dst);
extern int view_divisor;
extern int view_scale;
extern byte field_800C2458[], field_801AE580[];
extern byte *field_8010BCF0, *field_802D0E38;

void func_802ECE30(void)
{
    Controller *controller;
    int i, value;
    byte *p;
    EventRegion *region;
    short index;
    u32 entry;

    field_800EEC1C = 0;
    field_800BF308 = 0;
    field_800C11FC = 0x80010000;
    field_802909EC = 0x7FFF0000;
    D_801AE43C = 0x7FFF0000;
    D_800BF2E0 = 0x80010000;
    view_divisor = 0x100;
    field_8009FC00 = 0x100;
    view_scale = 0x258;
    field_8009FC10 = 0x258;
    field_802E72C8 += 1U;
    pickup_resources = (byte *)arena_bump_alloc(func_80065CE0(0x75));
    raw_file_load(0x75, pickup_resources);
    field_802D0E38 = (byte *)arena_bump_alloc(func_80065CE0(0x98));
    raw_file_load(0x98, field_802D0E38);
    field_8010BCF0 = (byte *)arena_bump_alloc(func_80065CE0(0x97));
    raw_file_load(0x97, field_8010BCF0);

    /* 80071B20 interprets +6E0 as a texture selector. */
    g_current_controller->records = 0;
    g_current_controller->args[0] = 0xB;
    g_current_controller->args[2] = 3;
    g_current_controller->actor = (Actor *)0x21;
    g_current_controller->arg0 = 0;
    g_current_controller->args[1] = 0;
    g_current_controller->stream = 0;
    g_current_controller->args[6] = 0x14000;
    g_current_controller->args[7] = 0xC000;
    controller = controller_clone_alloc(0x71, func_80071B20);
    field_801AE548 = controller;
    controller->field6D0 = 1;
    if (*field_802C1790 > 0) {
        func_80037CD0(0);
    }
    value = 1;
    p = field_800C2458;
    for (i = 255; i >= 0; --i)
        p[i] = value;
    value = 1;
    p = field_801AE580;
    for (i = 255; i >= 0; --i)
        p[i] = value;

    for (i = 0; i < field_8009A630; i++) {
        region = (EventRegion *)((u32)i * sizeof(EventRegion) + (u32)field_80111FF8);
        if (region->field3A > 0) {
            if (g_stage_selector == 6) {
                index = (*(short **)(region->pad0 + 4))[3];
                entry = func_80024508(index, (u32)field_802E82B4);
                func_80024108(((short *)entry)[1], 2);
            }
            g_current_controller->args[6] = i;
            controller_clone_alloc(0x15, func_800380EC);
        }
    }
    controller_clone_alloc(0x1E, func_802ED7A8);
    func_800649F8();
    *(int *)field_802C1870 = 0x100;
    field_802C187B = 1;
    func_80080A88(0x228, 1, (int)field_802C1870);
    controller_clone_alloc(0x15, func_800385A0);
    controller_clone_alloc(0x50, func_8003BE94);
}
