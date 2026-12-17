#include "actors.h"
extern int func_80031DDC(Controller *);
int func_80031EBC(Controller *c)
{
    if ((u16)func_80031DDC(c) == 0x8000) return 0x4000;
    return 0x8000;
}
