#include "actors.h"
extern int func_8002B72C(Controller *, int);
int func_8002B6F4(Controller *c)
{
    return func_8002B72C(c, (c->actor->render & 0x10) ? 0x2000 : 0x8000) & 0xFFFF;
}
