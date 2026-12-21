#include "actors.h"
extern void func_80053C0C(u16 index, u16 count, u16 duration);
extern u16 func_80053BD8(void);
extern void func_80053A98(void);
void func_80053A4C(int count, int duration)
{
    int d = duration * 2;
    func_80053C0C(func_80053BD8(), count, d);
    func_80053A98();
}
