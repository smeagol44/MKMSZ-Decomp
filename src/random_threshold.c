extern int random_word(void);

int random_permille(int n)
{
    unsigned int sample = (unsigned int)random_word() >> 7;
    if (sample % 1000 < (unsigned short)n)
        return 0x8000;
    return 0x4000;
}
