#include "actors.h"
extern int func_80001CE8(void *);
extern byte D_801AE688[];
int func_8003C6D8(void)
{
    switch (func_80001CE8(D_801AE688)) {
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
