#include "actors.h"
typedef struct {
    byte pad[0x44];
    int frame_index;
} BridgeView;
extern BridgeView *field_8010BCA0;
extern int field_802E829C;
extern int func_800343E8(void);
extern void func_80067CD0(int, int), func_80067BF4(void);

void earth_boss_stand(void)
{
    Controller *c;
    if (g_current_controller->action == 0x305 && (u16)func_800343E8() == 0x8000) {
        int x, v;
        func_80067CD0(field_802E829C, 1);
        x = ((int *)g_current_controller->stream)[1];
        v = ((u32)x >> 24) | ((x >> 8) & 0xFF00) | ((x << 8) & 0xFF0000) | (x << 24);
        field_8010BCA0->frame_index = v;
        func_80067BF4();
    }
    c = g_current_controller;
    if (c->action != 0x303) {
        field_8010BCA0->frame_index = 0;
        c->action = 0x303;
        func_80067CD0(field_802E829C, 0);
    }
}
