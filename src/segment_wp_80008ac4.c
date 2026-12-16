#include "actors.h"
int func_80008AC4(int (*f)(void)) {
    if ((f() & 0xFFFF) == 0x8000) return 0x4000;
    return 0x8000;
}
