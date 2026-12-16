extern int func_80071394(int);

int func_80003158(int x, int y)
{
    if (x == 0) {
        if (y == 0)
            return 0;
        return (y > 0) ? 0xC00 : 0x400;
    }
    if (x < 0)
        return func_80071394((-y << 12) / x) + 0x800;
    return func_80071394((-y << 12) / x);
}
