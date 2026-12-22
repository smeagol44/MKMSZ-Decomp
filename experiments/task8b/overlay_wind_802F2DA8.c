/* NEAR MISS (not registered): overlay_wind func_802F2DA8, 802F2DA8-802F360C
 * (the range includes the detached epilogue after the final for (;;)).
 * Single-worker run (2026-12-16): 6 edits, down from 18. Check with
 *   python3 tools/workbench.py check overlay_wind 802F2DA8 802F360C \
 *       experiments/task8b/overlay_wind_802F2DA8.c \
 *       --ld experiments/task8b/overlay_wind_802F2DA8.ld --diff
 * The .ld file holds the analysis labels this file needs that config/ does
 * not define yet. They make no claim about original names.
 *
 * What changed (all found by tools/order_search.py, then read back):
 *  - `ticks = 0x78` sits after controller_clone_alloc(0x103, ...). The pseudo
 *    lives across later calls, so sched1 may hoist its set above this call;
 *    this order puts g_current_controller in a2 and the li/la sequence before
 *    the jal into ROM order.
 *  - dx0/dx1 move into the record fill; this fixes the 65B0 record and the
 *    a0/a1/s6 placement.
 * Remaining 6 edits: the ROM stores 62B0.field38 (sw 62E8) before the a->y
 * load for 6330, and 6330.field38 (sw 6368) right after the a->z load for 6330.
 * Writing the statements in that memory order (which the ROM requires,
 * because these struct stores and a->y/a->z loads are dependent in sched1)
 * gives 20+ edits: sched1 then ranks sw 62F4 (priority 3, after the load)
 * above sw 62E8 (priority 1), so the 7 is stored too early. The original must
 * give that store a higher priority or 62F4 a lower one; not found. The
 * statement order below is therefore NOT the original memory order for these
 * two stores and must not be promoted as is.
 */
#include "action_calls.h"
extern int actor_bottom_fixed(Actor *), actor_top_fixed(Actor *);
extern void controller_remove_masked(u16, u16);
extern byte field_8009F988[];
extern void func_80001F8C(short, short, short, short, u16, u16, u16, u16);
extern int func_80015F80(int);
extern void func_8002B74C(void), func_80037CA0(void), func_8005DF48(void);
extern void func_8005E530(void), func_8005E7F4(void), func_800604CC(void);
extern void func_80080A88(int, int, int), func_80081148(int);
extern void func_80035FC0(void), func_802ED5E8(void);
extern signed char sfx_pan_at_world_x(int);
extern void func_802F3698(int *, int, int);

/* 0x48-byte records addressed through scene_objects; only +2C is read here. */
typedef struct {
    byte pad0[0x2C];
    int field2C, field30, field34;
    byte pad38[0x10];
} Record48;
extern Record48 *scene_objects;

/* Seven 0x80-byte records at 802F62B0 + n * 0x80 (other wind code passes
 * their addresses). Separate symbols: each access here uses its own %hi.
 * +38 is set to 7 or cleared; +40/+44/+48 take x/y/z >> 8 style values. */
typedef struct {
    byte pad0[0xC];
    short fieldC;
    byte padE[0x2A];
    int field38, pad3C, field40, field44, field48;
    byte pad4C[0x34];
} Record80;
extern Record80 field_802F62B0, field_802F6330, field_802F63B0, field_802F6430, field_802F64B0, field_802F6530, field_802F65B0;

extern int field_800C11A0, field_802F60AC, field_802F69DC;
extern u16 field_8009F71C;
extern signed char field_800EED7A, field_802C11B0, field_802C187B;
extern byte field_802C1870[];
extern short field_802F60A2, field_802F664C;

void func_802F2DA8(void)
{
    int sp20;
    int sp2C;
    u16 sp36;
    Actor *a;
    int fixed;
    int top, half;
    int x0, x1;
    int dx0, dx1;
    int ticks;
    short flag;
    int counter;

    a = g_current_controller->actor;
    field_802F60A2 = 0;
    sp36 = 0;
    sp20 = -0x4000;
    a->flags |= 4;
    func_8002B74C();
    flag = 0;
    g_current_controller->field6BE |= 0x10;
    func_8002B05C(g_current_controller->actor, (int)field_8009F988);
    g_current_controller->action = 0x117;
    g_current_controller->floor_y = a->y;
    func_8002FE54(1, 3);
    func_80031070(3);
    a->step = 0x6000;
    a->phase = 0xFFEC0000 - ((a->y + 0xB9700) * 4);
    do {
        controller_wait(1);
    } while ((u32)a->y > 0xFFF23900u);
    actor_clear_motion(a);
    g_current_controller->field6B2 = 1;
    a->x = 0x9B4200;
    controller_wait(0x3C);
    func_8002FE54(1, 4);
    a->phase = 0x20000;
    do {
        animation_advance((byte *)a);
        controller_wait(3);
    } while ((u32)a->y < 0xFFF39700u);
    actor_clear_motion(a);
    sp2C = a->y;
    func_8002FE54(1, 0x10);
    x0 = x1 = a->x >> 8;
    if (a->x < player_actor->x) {
        field_802F62B0.fieldC = -0x1F4;
        field_802F62B0.field40 = (a->x >> 8) + 0x960;
    } else {
        field_802F62B0.fieldC = 0x1F4;
        field_802F62B0.field40 = (a->x >> 8) - 0x960;
    }
    field_802F62B0.field44 = (a->y >> 8) + 0x32;
    field_802F62B0.field48 = 0;
    field_802F6330.field44 = (a->y >> 8) + 0xC8;
    field_802F62B0.field38 = 7;
    field_802F6330.field48 = a->z >> 8;
    field_802F63B0.field44 = (a->y >> 8) + 0xC8;
    dx0 = 0xE;
    field_802F63B0.field48 = a->z >> 8;
    field_802F63B0.field38 = 7;
    field_802F6430.field44 = (a->y >> 8) + 0xC8;
    field_802F6430.field48 = a->z >> 8;
    field_802F6430.field38 = 7;
    field_802F64B0.field44 = (a->y >> 8) + 0xC8;
    field_802F64B0.field48 = a->z >> 8;
    field_802F64B0.field38 = 7;
    field_802F6530.field44 = (a->y >> 8) + 0xC8;
    field_802F6530.field48 = a->z >> 8;
    field_802F6530.field38 = 7;
    field_802F65B0.field44 = (a->y >> 8) + 0xC8;
    field_802F65B0.field48 = a->z >> 8;
    dx1 = -0xE;
    field_802F65B0.field38 = 7;
    g_current_controller->args[6] = 0x2000;
    field_802F6330.field38 = 7;
    g_current_controller->args[7] = 1;
    controller_clone_alloc(0x103, (Process)func_80037CA0);
    g_current_controller->actor = a;
    ticks = 0x78;
    func_80001F8C(0x19, 0xF0, 0xA, 4, 0, 0, 0xA, 0xA);
    do {
        if (!(counter++ & 0xF)) {
            int n = func_80015F80(2);
            gameplay_sfx_wrapper(n + 0x6F, 0, sfx_pan_at_world_x(scene_objects[field_802F664C].field2C));
        }
        field_8009F71C += 4;
        if ((short)field_8009F71C > 0x80) {
            if (!flag) {
                field_802F60A2 = 0;
                flag = 1;
            }
            field_800EED7A = 1;
            field_8009F71C = 0x80;
        }
        x1 += dx0;
        x0 += dx1;
        if ((a->x >> 8) + 0x96 < x1)
            dx0 = -dx0;
        if (x1 < (a->x >> 8) - 0x96)
            dx0 = -dx0;
        if ((a->x >> 8) + 0x96 < x0)
            dx1 = -dx1;
        if (x0 < (a->x >> 8) - 0x96)
            dx1 = -dx1;
        field_802F6330.field40 = x1;
        field_802F63B0.field40 = x1;
        field_802F6430.field40 = x1;
        field_802F64B0.field40 = x0;
        field_802F6530.field40 = x0;
        field_802F65B0.field40 = x0;
        animation_advance((byte *)a);
        func_802F3698(&sp20, sp2C, 2);
        if (field_802F60A2 && player_actor->y < (int)0xFFEF4AE0) {
            sp36 = 1;
            break;
        }
    } while ((sp2C && ticks-- > 0) || field_802F60A2);
    func_80001F8C(0x1E, 0x3C, 0xA, 4, 0, 6, 5, 2);
    field_802F60AC = 0;
    field_800EED7A = 0;
    field_802F6330.field38 = 0;
    field_802F63B0.field38 = 0;
    field_802F6430.field38 = 0;
    field_802F64B0.field38 = 0;
    field_802F6530.field38 = 0;
    field_802F65B0.field38 = 0;
    field_802F62B0.field38 = 0;
    if ((field_802C11B0 != 0) | (sp36 ^ 1) != 0) {
        func_80081148(1);
        controller_wait(2);
        *(int *)field_802C1870 = 0x100;
        field_802C187B = 1;
        func_80080A88(0x219, 1, (int)field_802C1870);
        controller_remove_masked(0x103, 0xFFFF);
        g_current_controller->arg0 = 0x12C;
        g_current_controller->records = (struct Pickup *)a->x;
        g_current_controller->args[0] = a->y;
        g_current_controller->args[1] = 0;
        controller_clone_alloc(0x15, func_802ED5E8);
        controller_wait(0x1E);
        gameplay_sfx_wrapper(0x9F, 0, 0x40);
        controller_wait(0x12C);
        gameplay_sfx_wrapper(0xA1, 0, 0x40);
        g_current_controller->args[2] = a->z;
        g_current_controller->args[3] = 0xF;
        g_current_controller->arg0 = actor_left_fixed(a);
        g_current_controller->records = (struct Pickup *)actor_right_fixed(a);
        g_current_controller->args[0] = actor_top_fixed(a);
        g_current_controller->args[1] = actor_bottom_fixed(a);
        controller_clone_alloc(0x15, func_800604CC)->actor = a;
        fixed = actor_top_fixed(a) + actor_bottom_fixed(a);
        half = fixed >> 1;
        g_current_controller->arg0 = 0;
        g_current_controller->args[7] = half + (fixed >> 2);
        field_800C11A0 = field_802F69DC;
        g_current_controller->args[6] = a->x - 0x1400;
        controller_clone_alloc(0x15, func_8005DF48);
        g_current_controller->args[6] = a->x + 0x1400;
        controller_clone_alloc(0x15, func_8005DF48);
        g_current_controller->args[7] -= half;
        g_current_controller->args[6] = a->x - 0x1400;
        controller_clone_alloc(0x15, func_8005E7F4);
        g_current_controller->args[6] = a->x + 0x1400;
        controller_clone_alloc(0x15, func_8005E7F4);
        g_current_controller->args[6] = a->x;
        g_current_controller->args[7] = actor_top_fixed(a);
        controller_clone_alloc(0x15, func_8005E530);
        actor_list_remove(a, &active_actors);
        controller_wait(0xB4);
        controller_wait(0x12C);
        g_current_controller->arg0 = 1;
        controller_clone_alloc(0x15, func_80035FC0);
        func_80028564();
    }
    for (;;) {
        animation_advance((byte *)a);
        func_802F3698(&sp20, sp2C + 0x6400, 2);
        controller_wait(2);
    }
}
