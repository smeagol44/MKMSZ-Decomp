#include "action_calls.h"
typedef struct { short off; short pad; int f4; } Seg;
typedef struct { int x, y; int f8; int count; Seg seg[21]; byte pad[0xB8 - 0x10 - 21 * 8]; } Room;
extern Room *field_800C2568;
extern int D_80290998;
extern signed char field_801AE580[];

short func_8004B71C(int width, int x, int y)
{
    short best = -1;
    short i;
    for (i = 0; i < D_80290998; i++) {
        if (!field_801AE580[i]) continue;
        if (x - (width >> 1) < field_800C2568[i].x + field_800C2568[i].seg[0].off) continue;
        if (field_800C2568[i].x + field_800C2568[i].seg[field_800C2568[i].count - 1].off < x + (width >> 1)) continue;
        if (field_800C2568[i].y < y) continue;
        if (best == -1 || field_800C2568[i].y < field_800C2568[best].y) best = i;
    }
    return best;
}
