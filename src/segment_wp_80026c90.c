void func_80026C90(int *a, int b[4][4], int *out)
{
    int i, j;
    for (i = 0; i < 4; i++) {
        int sum = 0;
        for (j = 0; j < 4; j++) {
            sum += (a[j] * b[j][i]) >> 13;
        }
        out[i] = sum;
    }
}
