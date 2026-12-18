#include "stage_storage.h"
#include "draw_queue.h"
extern volatile int D_80291C00;
extern byte *field_800EEB8C;
extern int D_800C2454;

int func_800008E4(void)
{
    int i = 0;
    if (D_80291C00 < 0) goto search;
    goto found;
got:
    field_802C1B38[i].active = 0;
    D_80291C00 = i;
found:
    i = D_80291C00;
    field_800EEB8C = field_80112014;
    D_802C18F0 = field_802C1B38[i].dl;
    field_802C1B38[D_80291C00].f10 = D_800C2454;
    return 0;
search:
    for (i = 0; i < 2; i++) {
        if (field_802C1B38[i].active != 0) goto got;
    }
    return -1;
}
