#include "actors.h"
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char func_80064FA4(void);
void controller_wait(int ticks);
void func_80030F10(u16 words, short index);
void func_8003D370(void)
{
    gameplay_sfx_wrapper(0x23, 0, func_80064FA4());
    func_80030F10(5, 0x1E);
    controller_wait(8);
    func_80030F10(7, 0x1E);
    for (;;) controller_wait(0x100);
}
