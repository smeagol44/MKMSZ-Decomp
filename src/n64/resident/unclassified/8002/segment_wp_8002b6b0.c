#include "actors.h"
extern int func_80031DDC(Controller *);
extern int func_8002B72C(Controller *, int);
u16 func_8002B6B0(Controller *c) {
    return func_8002B72C(c, (func_80031DDC(c) & 0xFFFF) == 0x8000 ? 0x2000 : 0x8000);
}
