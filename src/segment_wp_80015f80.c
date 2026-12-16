extern int func_80015F28(void);

int func_80015F80(unsigned int n)
{
    if (n == 0)
        return 0;
    return (unsigned int)func_80015F28() % n + 1;
}
