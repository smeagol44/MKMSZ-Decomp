#include "actors.h"
int decision_invert(int (*f)(void)) {
    if ((f() & 0xFFFF) == 0x8000) return 0x4000;
    return 0x8000;
}
