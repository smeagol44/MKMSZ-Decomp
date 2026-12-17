int func_80027E90(int *a, int *b, int x)
{
    int p;
    x -= a[1];
    p = x * b[0];
    x = p >> 12;
    return x + a[0];
}
