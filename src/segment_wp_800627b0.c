#include "actors.h"
extern int func_80015FD8(int);
extern void func_8005EF5C(int, byte *, int, int, int, int);
extern byte field_800B12A0[];

/* All twelve Fire calls supply a fifth stack word. This entry ignores it. */
void func_800627B0(int x0, int x1, int y0, int y1, int unused)
{
    int cx = x0 + ((x1 - x0) >> 1);
    int cy = y0 + ((y1 - y0) >> 1);
    int i;
    g_current_controller->actor = 0;
    func_8005EF5C(3, field_800B12A0, cx + func_80015FD8(x1 - x0), cy + func_80015FD8(y1 - y0), 0, 0x30);
    if (g_current_controller->actor) {
        g_current_controller->actor->phase = 0xFFFF2000;
        i = 0;
        do {
            g_current_controller->actor = 0;
            func_8005EF5C(3, field_800B12A0, cx + func_80015FD8(x1 - x0), cy + func_80015FD8(y1 - y0), 0, 0x30);
            if (!g_current_controller->actor) break;
            g_current_controller->actor->phase = 0xFFFF2000;
        } while (i-- > 0);
    }
}
