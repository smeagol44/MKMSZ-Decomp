#include "actors.h"
extern Controller *func_80009D64(void);

int func_8000A05C(void)
{
    if (!func_80009D64()) return 0x4000;
    return 0x8000;
}
