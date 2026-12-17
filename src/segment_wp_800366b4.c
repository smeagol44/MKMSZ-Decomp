#include "actors.h"

typedef struct {
    byte pad0[0x10];
    u16 w;
    short h;
    int f14;
    int f18[8];
    byte pad38[0xB8 - 0x38];
} Rec;

extern int func_8000322C(byte *p);
extern void func_8001BF70(int source, short width, short height, short slot);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void func_80036964(void);
extern Rec D_80111530[];
extern Rec *field_80111FF0;
extern int D_80291C04;
extern byte *field_80291C10;

void func_800366B4(void)
{
    int i, j;

    if (D_80291C04 > 0) {
        byte *base = field_80291C10;
        int *p = (int *)(base + *(int *)(base + 0xF88));
        int v = func_8000322C(base + *p++);
        func_8001BF70(v, (((u16 *)p)[0] + 3) & ~3, ((short *)p)[1], 0x10);
    }
    for (i = 0; i < D_80291C04; i++) {
        for (j = 0; j < 8; j++)
            D_80111530[i].f18[j] = field_80111FF0[i].f18[j];
        D_80111530[i].f14 = field_80111FF0[i].f14;
        D_80111530[i].w = field_80111FF0[i].w;
        D_80111530[i].h = field_80111FF0[i].h;
        if (field_80111FF0[i].h)
            D_80111530[i].h = 1;
        g_current_controller->args[6] = i;
        g_current_controller->args[7] = (u32)&D_80111530[i];
        controller_clone_alloc((u16)(i + 0x180), func_80036964);
    }
}
