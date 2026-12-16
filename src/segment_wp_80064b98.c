extern int func_80015F80(unsigned int n);
extern void func_80064B00(int, int, int, int);

void func_80064B98(int base, unsigned int n, int b, int c, int d)
{
    int r = func_80015F80(n);
    if (r == n) {
        r = 0;
    }
    func_80064B00(base + r, b, c, d);
}
