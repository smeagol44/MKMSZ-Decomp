#include "actors.h"
int random_uniform(unsigned int n);
void func_80064C18(int slot, int arg, int value);
void func_80064D08(int base, unsigned int n, int arg, int value)
{
    int r = random_uniform(n);
    if (r == n)
        r = 0;
    func_80064C18(base + r, arg, value);
}
