#include "actors.h"
int func_80015F80(unsigned int n);
void func_80064C18(int slot, int arg, int value);
void func_80064D08(int base, unsigned int n, int arg, int value)
{
    int r = func_80015F80(n);
    if (r == n)
        r = 0;
    func_80064C18(base + r, arg, value);
}
