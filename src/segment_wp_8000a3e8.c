#include "actors.h"
extern int func_8000B608(void);
int func_8000A3E8(void) {
    if ((func_8000B608() & 0xFFFF) == 0x4000) return 0x8000;
    return 0x4000;
}
