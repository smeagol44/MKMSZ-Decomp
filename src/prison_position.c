#include "action_calls.h"

typedef struct {
    byte pad[0x2C];
    int field2C, field30;
    byte pad34[0x14];
} Block;

extern Block *field_80111FF8;
extern short field_802F26A0[2], field_802F2712[2];

/* Re-read the slot and position after each wait. */
#define SLOT (g_current_controller->arg0)
#define POSITION field_80111FF8[field_802F26A0[SLOT]].field30

void func_802F03A4(void)
{
    field_802F2712[SLOT] = 1;
    while (field_802F2712[SLOT]) {
        POSITION += 1000U;
        controller_wait(5);
        POSITION -= 1000U;
        controller_wait(10);
        POSITION += 1000U;
        controller_wait(10);
        POSITION -= 1000U;
        controller_wait(20);
        POSITION += 1000U;
        controller_wait(10);
        POSITION -= 1000U;
        controller_wait(120);

        POSITION += 1000U;
        controller_wait(5);
        POSITION -= 1000U;
        controller_wait(10);
        POSITION += 1000U;
        controller_wait(10);
        POSITION -= 1000U;
        controller_wait(20);
        POSITION += 1000U;
        controller_wait(120);
        POSITION -= 1000U;
    }
    controller_exit_current();
}
