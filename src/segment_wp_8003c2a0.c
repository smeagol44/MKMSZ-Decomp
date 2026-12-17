#include "actors.h"
extern int func_80001BA0(void *);
extern byte D_801AE688[];
int func_8003C2A0(void)
{
    switch (func_80001BA0(D_801AE688)) {
    case 0:
        return 0;
    case 1:
        return 1;
    }
}
