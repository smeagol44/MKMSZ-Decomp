/* Task 8B single-worker round 2: overlay_wind functions, in ROM order. */
#include "action_calls.h"
/* 0x48-byte records addressed through field_80111FF8 (layout as in
 * prison_wp_802ee048.c). +3C points to rows of eight words; words 5..7 of a
 * row line up with x, y and z. The short at byte +0xB8BA of the same block is
 * read as a loop bound. */
typedef struct {
    byte pad0[0xC];
    int fieldC, field10, field14;
    int field18, field1C, field20, field24, field28;
    int x, y, z;
    u16 field38;
    byte pad3A[2];
    int *rows;
    int field40, field44;
} Region;
/* Five words at g_current_controller->args[6]; func_80034B6C takes it. */
typedef struct {
    int x, field4, field8, fieldC, field10;
} Box;
typedef struct {
    short index, arg;
} RegionPair;
/* 0xB8-byte records addressed through field_800C2568 (as in earth_b.c). */
typedef struct {
    int field0, field4, field8;
    byte padC[0xAC];
} RecordB8;
/* Scene trigger records and the trigger window (as in stage_triggers.c). */
typedef struct {
    int x, y, field8, width, height, active, flags;
    byte pad1C[0x20];
} Trigger;
typedef struct {
    int field0, field4, field8, fieldC, field10, field14, field18, field1C;
} TriggerWindow;
/* 0x3C-byte records addressed through field_802E729C (as in earth_b.c). */
typedef struct {
    int field0, field4;
    byte pad8[0x34];
} Record3C;
extern Region *field_80111FF8;
extern Record3C *field_802E729C;
extern Trigger *scene_trigger;
extern int scene_trigger_count;
extern TriggerWindow trigger_window;
extern RecordB8 *field_800C2568;
extern u16 field_800C2406;
extern int field_802F6860, field_802909EC;
extern int D_801AE43C, D_800BF2E0, D_800C11FC, D_800A1684;
extern int field_8009FBF8, field_8009FC08, field_8009FBF0, field_802F60A4, field_802F60A8;
extern short field_802F6870;
extern void func_80035D34(int);
/* func_802EE9FC and func_802EF774 read the trigger from a0; the empty
 * wind_802EE9F4 shows no argument use. */
extern void wind_802EE9F4(void), func_802EE9FC(Trigger *), func_802EF774(Trigger *);
extern u32 stage_awards;
extern u16 field_8009F71C;
extern short field_802F5FEC[];
extern RegionPair field_802F6088[], field_802F6090[];
extern void func_800382DC(int, int);
extern void func_80064C18(int, int, int);
extern short field_802F5C58[], field_802F5C60[];
extern byte field_802F69A8[];
extern byte field_800A132A;
extern short g_stage_selector;
extern int *field_802C0FA8;
extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);
extern int func_80015F80(int);
extern int func_8002E1FC(Controller *, u16 *);
extern int func_80034B6C(Actor *, Box *);
extern void func_80064EC8(int, int, int, byte *);
extern void func_800507D0(void), func_80052898(void);

#define REGION_COUNT (*(short *)((byte *)field_80111FF8 + 0xB8BA))

/* Copies x, y, z of a field_80111FF8 record into the first three words of a
 * field_800C2568 record. */
#define COPY_POS(dst, src)                                   \
    field_800C2568[dst].field0 = field_80111FF8[src].x;      \
    field_800C2568[dst].field4 = field_80111FF8[src].y;      \
    field_800C2568[dst].field8 = field_80111FF8[src].z

void func_802EE4D4(void)
{
    int i;
    int old10, old1C;

    field_802F6860 = 0;
    for (;;) {
        controller_wait(2);
        if (player_actor != 0
            && ((player_actor->y > field_802909EC + 0x40000 && field_802F6860 == 0)
                || (player_actor->y > -0x7AF00 && field_802F6860 != 0)))
            func_80035D34(0x11);
        trigger_window.field8 = D_800BF2E0;
        trigger_window.fieldC = D_801AE43C;
        trigger_window.field14 = D_800C11FC;
        trigger_window.field18 = field_802909EC;
        COPY_POS(29, 523);
        COPY_POS(30, 530);
        COPY_POS(31, 537);
        COPY_POS(32, 544);
        COPY_POS(57, 768);
        COPY_POS(58, 775);
        COPY_POS(59, 782);
        COPY_POS(60, 789);
        COPY_POS(61, 796);
        COPY_POS(70, 906);
        old10 = trigger_window.field10;
        old1C = trigger_window.field1C;
        field_800C2406 = 0;
        field_8009FBF8 = 0;
        field_8009FC08 = 0;
        D_800A1684 = 0;
        field_8009FBF0 = 0;
        field_802F60A4 = 0;
        field_802F60A8 = 0;
        field_802F6870 = 0;
        trigger_window.field10 = 0;
        trigger_window.field1C = 0;
        g_player_controller->field6D4 = 0;
        for (i = 0; i < scene_trigger_count; i++) {
            if (scene_trigger[i].active && scene_trigger[i].flags && g_player_controller != 0) {
                int x = g_player_controller->actor->x >> 8;
                int y = g_player_controller->actor->y >> 8;
                int lim, dz;

                if (scene_trigger[i].height < scene_trigger[i].width)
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
                            wind_802EE9F4();
                            break;
                        case 0x4000:
                            break;
                        case 0x8000:
                            func_802EE9FC(&scene_trigger[i]);
                            break;
                        case 0xC000:
                            func_802EF774(&scene_trigger[i]);
                            break;
                        }
                    }
                }
            }
        }
        if ((old10 == 1 && trigger_window.field10 != 1) || (old1C == 1 && trigger_window.field1C != 1))
            trigger_window.field0 = 0;
    }
}

#define REGION(i) field_80111FF8[i]

void func_802F08EC(void)
{
    u16 damage;
    int *ticks, *choice, *dx, *dy, *dz;
    Box *box;
    int *p, *tp;
    Region *r;
    int limit;
    int i, n, k, t, count;

    damage = 0x20;
    ticks = (int *)arena_bump_alloc(0x124);
    choice = (int *)arena_bump_alloc(0x124);
    count = 0;
    dx = (int *)arena_bump_alloc(0x124);
    dy = (int *)arena_bump_alloc(0x124);
    dz = (int *)arena_bump_alloc(0x124);
    box = (Box *)g_current_controller->args[6];
    limit = box->x + 0x316;
    for (i = 0; i < 0x49; i++) {
        REGION(field_802F5C60[i]).fieldC = REGION(field_802F5C60[i]).x;
        REGION(field_802F5C60[i]).field10 = REGION(field_802F5C60[i]).y;
        REGION(field_802F5C60[i]).field14 = REGION(field_802F5C60[i]).z;
    }
    func_80064EC8(0x6C, 0xC, 0, field_802F69A8);
    func_80064EC8(0x6C, 0xC, 0, field_802F69A8);
    func_80064EC8(0x6C, 0xC, 0, field_802F69A8);
    func_80064EC8(0x6C, 0xC, 0, field_802F69A8);
    func_80064C18(0x6A, 0, 0x40);
    n = 0;
    box->x -= 0xAC;
    for (;;) {
        for (i = 0; i < n; i++) {
            tp = &ticks[i];
            t = *tp;
            t += 2;
            k = choice[i];
            if (t >= 0x1F) {
                t = 0x1E;
                *tp = t;
                REGION(field_802F5C60[i]).y += 0x20;
            } else {
                *tp = t;
                p = REGION(field_802F5C58[k]).rows + t * 8;
                r = &REGION(field_802F5C60[i]);
                r->field18 = *p++;
                r->field1C = *p++;
                r->field20 = *p++;
                r->field24 = *p++;
                r->field28 = *p++;
                r->x = *p++;
                r->y = *p++;
                r->z = *p;
                REGION(field_802F5C60[i]).x -= dx[i];
                REGION(field_802F5C60[i]).y -= dy[i];
                REGION(field_802F5C60[i]).z -= dz[i];
            }
        }
        if (g_stage_selector < 5)
            controller_wait(2);
        ticks[n] = 1;
        i = func_80015F80(0x10);
        i = i & 3;
        if (i >= 3)
            i = 2;
        choice[n] = i;
        dx[n] = REGION(field_802F5C58[i]).rows[13] - REGION(field_802F5C60[n]).x;
        dy[n] = REGION(field_802F5C58[i]).rows[14] - REGION(field_802F5C60[n]).y;
        dz[n] = REGION(field_802F5C58[i]).rows[15] - REGION(field_802F5C60[n]).z;
        n++;
        if (n == 0x1E && g_stage_selector < 5)
            func_80064C18(0x6A, 0, 0x40);
        if (n >= 0x4A)
            n = 0x49;
        if (count++ > 0x100) {
            arena_rewind((u32)ticks);
            func_80028564();
        }
        field_802C0FA8[0x74C / 4] += 0x3C0;
        box->fieldC = 0x40;
        box->field10 = 0x40;
        box->x += 0xE;
        if (g_stage_selector < 5 && func_80034B6C(player_actor, box) && box->x < limit) {
            func_8002E1FC(g_player_controller, &damage);
            field_800A132A = 1;
            g_player_controller->saved_entry = func_80052898;
            func_8002E078((int)func_800507D0, g_player_controller);
        }
    }
}

void func_802F24D0(void)
{
    int i, j;
    int first, second;

    first = 0;
    second = 0;
    for (i = 0; field_802F5FEC[i] != -1; i++)
        field_80111FF8[field_802F5FEC[i]].field38 |= 0x100;
    ((int *)scene_trigger)[0x8C0 / 4] = 0;
    field_8009F71C = 0;
    for (i = 0; field_802F6088[i].index != -1; i++) {
        field_80111FF8[field_802F6088[i].index].field44 = 1;
        field_80111FF8[field_802F6088[i].index].fieldC = field_80111FF8[field_802F6088[i].index].x;
        field_80111FF8[field_802F6088[i].index].field10 = field_80111FF8[field_802F6088[i].index].y;
        field_80111FF8[field_802F6088[i].index].field14 = field_80111FF8[field_802F6088[i].index].z;
    }
    for (i = 0; field_802F6090[i].index != -1; i++) {
        field_80111FF8[field_802F6090[i].index].field44 = 1;
        field_80111FF8[field_802F6090[i].index].fieldC = field_80111FF8[field_802F6090[i].index].x;
        field_80111FF8[field_802F6090[i].index].field10 = field_80111FF8[field_802F6090[i].index].y;
        field_80111FF8[field_802F6090[i].index].field14 = field_80111FF8[field_802F6090[i].index].z;
    }
    for (;;) {
        controller_wait(6);
        if (first & second)
            func_80028564();
        if ((stage_awards >> 1) & 1 & (first == 0)) {
            func_80064C18(0x7A, 0, 0x40);
            first = 1;
            for (i = 1; i < REGION_COUNT - 1; i++) {
                if (i < 0x15)
                    field_802E729C[19].field0 += 0xA;
                if (i == 0x15) {
                    field_802E729C[19].field0 -= 0xC8;
                    field_802E729C[19].field4 -= 0x11F;
                }
                for (j = 0; field_802F6088[j].index != -1; j++)
                    func_800382DC(field_802F6088[j].index, field_802F6088[j].arg);
                controller_wait(4);
            }
        }
        if ((stage_awards >> 2) & 1 & (second == 0)) {
            func_80064C18(0x7A, 0, 0x40);
            second = 1;
            for (i = 1; i < REGION_COUNT - 1; i++) {
                if (i < 0x15)
                    field_802E729C[20].field0 += 0xA;
                if (i == 0x15) {
                    field_802E729C[20].field0 -= 0xC8;
                    field_802E729C[20].field4 -= 0x11F;
                }
                for (j = 0; field_802F6090[j].index != -1; j++)
                    func_800382DC(field_802F6090[j].index, field_802F6090[j].arg);
                controller_wait(4);
            }
        }
    }
}
