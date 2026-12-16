extern int field_800A4E30[];

int func_80071394(int x)
{
    int a;
    int i;

    a = x < 0 ? -x : x;
    for (i = 1; i < 0x400; i++) {
        if (a < field_800A4E30[i]) {
            if (x >= 0)
                return i - 1;
            return 1 - i;
        }
    }
    return 0x400;
}
