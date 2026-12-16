#include "actors.h"
extern int stage_awards;
extern int g_live_inventory[];
extern u16 field_800C2406;
extern int field_801AF414;
extern void func_8007EF30(int id);

int func_80071FE8(void)
{
    int count = 0;
    int i;

    if ((field_800C2406 & 7) == 7) {
        for (i = 0; i < 10; i++) {
            if (g_live_inventory[i] >= 0x1D && g_live_inventory[i] <= 0x1F) count++;
        }
        if (count == 3) {
            stage_awards = 7;
            func_8007EF30(field_801AF414);
        }
    }
    return 0;
}
