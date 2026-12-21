#include "action_calls.h"

/* Wind's region array also contains the step count used by wind_c.c. */
typedef struct {
    byte pad0[0xC];
    int base_x, base_y, base_z;
    byte pad18[0x14];
    int x, y, z;
    byte pad38[0xC];
    int field44;
} WindRegion;
typedef struct {
    short index, arg;
} RegionPair;
typedef struct {
    int field0, field4;
    byte pad8[0x34];
} Record3C;
extern WindRegion *field_80111FF8;
extern Record3C *field_802E729C;
extern RegionPair field_802F6098[];
extern short field_802F6888;
extern signed char field_802F688A;
extern int field_802F688C;
extern signed char wind_802F60A0;
extern void func_80064C18(int slot, int arg, int value);
extern int scene_advance_from_source(int id, int other);
extern int scene_reverse_from_source(int id, int other);

#define REGION(i) field_80111FF8[field_802F6098[i].index]
#define STEPS (*(short *)((byte *)field_80111FF8 + 0xB8BA))
/* Wind startup clears this flag. The process tests its unsigned byte. */
#define LATCH (*(byte *)&field_802F688A)
#define REQUESTED (field_802F688C || (wind_802F60A0 && !LATCH))

void func_802EDF30(void)
{
    int active = 0;
    int i, j, ticks;

    field_802F6888 = 0;
    for (j = 0; field_802F6098[j].index != -1; j++) {
        REGION(j).field44 = 1;
        REGION(j).base_x = REGION(j).x;
        REGION(j).base_y = REGION(j).y;
        REGION(j).base_z = REGION(j).z;
    }
    for (;;) {
        if (REQUESTED && !active) {
            field_802F6888 = 1;
            func_80064C18(0x7A, 0, 0x40);
            active = 1;
            for (i = 1; i < STEPS - 1; i++) {
                if (i < 21)
                    field_802E729C[15].field0 += 10;
                if (i == 21) {
                    field_802E729C[15].field0 -= 0xC8;
                    field_802E729C[15].field4 -= 0x11F;
                }
                for (j = 0; field_802F6098[j].index != -1; j++)
                    scene_advance_from_source(field_802F6098[j].index, field_802F6098[j].arg);
                controller_wait(4);
            }
            ticks = 4;
            do {
                if (REQUESTED)
                    ticks = 4;
                controller_wait(2);
            } while (ticks-- > 0);
        }
        if (!field_802F688C && !wind_802F60A0 && active) {
            field_802F6888 = 0;
            func_80064C18(0x7A, 0, 0x40);
            active = 0;
            for (i = STEPS - 1; i >= 2; i--) {
                if (i < 22)
                    field_802E729C[15].field0 -= 10;
                if (i == 22) {
                    field_802E729C[15].field0 += 0xC8;
                    field_802E729C[15].field4 += 0x11F;
                }
                for (j = 0; field_802F6098[j].index != -1; j++)
                    scene_reverse_from_source(field_802F6098[j].index, field_802F6098[j].arg);
                controller_wait(4);
            }
            if (wind_802F60A0 && LATCH)
                controller_wait(0xFFFF);
        }
        controller_wait(2);
    }
}
