/* Task 8B single-worker round 2: overlay_wind functions, in ROM order. */
#include "action_calls.h"
/* 0x48-byte records addressed through field_80111FF8 (layout as in
 * prison_wp_802ee048.c). The short at byte +0xB8BA of the same block is read
 * as a loop bound. */
typedef struct {
    byte pad0[0xC];
    int fieldC, field10, field14;
    byte pad18[0x14];
    int x, y, field34;
    u16 field38;
    byte pad3A[0xA];
    int field44;
} Region;
typedef struct {
    short index, arg;
} RegionPair;
/* 0x3C-byte records addressed through field_802E729C (as in earth_b.c). */
typedef struct {
    int field0, field4;
    byte pad8[0x34];
} Record3C;
extern Region *field_80111FF8;
extern Record3C *field_802E729C;
extern int *scene_trigger;
extern u32 stage_awards;
extern u16 field_8009F71C;
extern short field_802F5FEC[];
extern RegionPair field_802F6088[], field_802F6090[];
extern void func_800382DC(int, int);
extern void func_80064C18(int, int, int);

#define REGION_COUNT (*(short *)((byte *)field_80111FF8 + 0xB8BA))

void func_802F24D0(void)
{
    int i, j;
    int first, second;

    first = 0;
    second = 0;
    for (i = 0; field_802F5FEC[i] != -1; i++)
        field_80111FF8[field_802F5FEC[i]].field38 |= 0x100;
    scene_trigger[0x8C0 / 4] = 0;
    field_8009F71C = 0;
    for (i = 0; field_802F6088[i].index != -1; i++) {
        field_80111FF8[field_802F6088[i].index].field44 = 1;
        field_80111FF8[field_802F6088[i].index].fieldC = field_80111FF8[field_802F6088[i].index].x;
        field_80111FF8[field_802F6088[i].index].field10 = field_80111FF8[field_802F6088[i].index].y;
        field_80111FF8[field_802F6088[i].index].field14 = field_80111FF8[field_802F6088[i].index].field34;
    }
    for (i = 0; field_802F6090[i].index != -1; i++) {
        field_80111FF8[field_802F6090[i].index].field44 = 1;
        field_80111FF8[field_802F6090[i].index].fieldC = field_80111FF8[field_802F6090[i].index].x;
        field_80111FF8[field_802F6090[i].index].field10 = field_80111FF8[field_802F6090[i].index].y;
        field_80111FF8[field_802F6090[i].index].field14 = field_80111FF8[field_802F6090[i].index].field34;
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
