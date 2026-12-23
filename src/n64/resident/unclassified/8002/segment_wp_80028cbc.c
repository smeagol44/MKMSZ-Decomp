#include "actors.h"
extern void gameplay_sfx_wrapper(int, int, int);
extern int random_permille(int);
extern signed char sfx_pan_from_view(void);
void func_80028CBC(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 0x1B : 0x1C, 0, sfx_pan_from_view());
}
