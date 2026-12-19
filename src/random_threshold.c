extern int func_80015F28(void);

int func_80016008(int n)
{
    unsigned int sample = (unsigned int)func_80015F28() >> 7;
    if (sample % 1000 < (unsigned short)n)
        return 0x8000;
    return 0x4000;
}
