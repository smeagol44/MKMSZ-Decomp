#include "action_calls.h"

typedef struct {
    byte pad0[0xC];
    int initialX, initialY, initialZ;
    byte pad18[0x14];
    int x, y, z;
    byte pad38[0xC];
    int index;
} Region;
extern Region *field_80111FF8;
extern short field_802F10E0[], field_802F1110[];
extern int scene_advance_frame(int id), scene_advance_from_source(int id, int other);

#define REGION(table) field_80111FF8[table[i]]
#define INIT(table) \
    for (i = 0; table[i] != -1; i++) { \
        REGION(table).index = 1; \
        REGION(table).initialX = REGION(table).x; \
        REGION(table).initialY = REGION(table).y; \
        REGION(table).initialZ = REGION(table).z; \
    }

void func_802EF930(void)
{
    int i;

    INIT(field_802F10E0)
    INIT(field_802F1110)
    for (;;) {
        g_current_controller->arg0 = 0xDEAF;
        g_current_controller->records = (struct Pickup *)0xDEAF;
        g_current_controller->args[0] = 0xDEAF;
        g_current_controller->args[1] = 0xDEAF;
        scene_advance_frame(0x5A);
        scene_advance_frame(0x88);
        for (i = 1; field_802F10E0[i] != -1; i++)
            scene_advance_from_source(field_802F10E0[i], 0x5A);
        for (i = 1; field_802F1110[i] != -1; i++)
            scene_advance_from_source(field_802F1110[i], 0x88);
        controller_wait(2);
    }
}
