int func_8007C128(int start, int step, int *tbl)
{
    int i;
    for (i = start + step; i >= 0 && i < 16; i += step)
    {
        if (tbl[i] == 0)
            return i;
    }
    if (i >= 16)
        return 16;
    return start;
}
