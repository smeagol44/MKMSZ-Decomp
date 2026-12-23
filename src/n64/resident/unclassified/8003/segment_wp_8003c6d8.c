#include "actors.h"
extern int pad_repair_id(void *);
extern byte D_801AE688[];
int pad_repair_accessory(void)
{
    switch (pad_repair_id(D_801AE688)) {
    case 0:
        return 0;
    case 2:
        return 5;
    case 3:
    case 4:
        return 6;
    case 10:
        return 2;
    default:
        return 1;
    }
}
