#include "stage_storage.h"
#include "actors.h"
typedef struct { int f0; int pad[2]; int active; int f10; } Slot20;
extern volatile int D_80291C00;
extern byte *field_800EEB8C;
extern int D_800C2454;
extern int D_802C18F0;
extern Slot20 field_802C1B38[];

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
    D_802C18F0 = field_802C1B38[i].f0;
    field_802C1B38[D_80291C00].f10 = D_800C2454;
    return 0;
search:
    for (i = 0; i < 2; i++) {
        if (field_802C1B38[i].active != 0) goto got;
    }
    return -1;
}
