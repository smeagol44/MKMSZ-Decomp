typedef struct { short m[3][3]; int x, y, z; } Mtx33;
extern void func_80070A28(void *, short (*)[3], Mtx33 *);
short (*func_80070B30(void *src, short (*out)[3]))[3]
{
    Mtx33 tmp;
    int i, j;
    func_80070A28(src, out, &tmp);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            out[i][j] = tmp.m[i][j];
    return out;
}
