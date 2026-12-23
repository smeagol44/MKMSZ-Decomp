#include "actors.h"
extern void gameplay_sfx_wrapper(int, int, int);
extern int random_permille(int);
extern signed char sfx_pan_from_view(void);
void func_80028C68(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 2 : 0x1D, 0, sfx_pan_from_view());
}
