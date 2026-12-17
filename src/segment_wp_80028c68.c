#include "actors.h"
extern void gameplay_sfx_wrapper(int, int, int);
extern int func_80016008(int);
extern signed char func_80064FA4(void);
void func_80028C68(void)
{
    gameplay_sfx_wrapper(func_80016008(500) == 0x8000 ? 2 : 0x1D, 0, func_80064FA4());
}
