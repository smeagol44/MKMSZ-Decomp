/* Steps of the shared random number generator. */
extern short field_802E823A;
extern short field_800B7574;
extern short field_800B7576;
extern int random_word(void);

short random_step(void)
{
    unsigned short c, b, r;
    c = field_800B7576;
    b = field_800B7574;
    r = c ^ ((field_802E823A ^ (b * 32 + c * 8 - 1)) - b);
    field_800B7576 = c + 1;
    if (field_800B7576 > (short)b)
        field_800B7576 = c + 2;
    field_802E823A = b;
    field_800B7574 = r;
    return r;
}

int random_uniform(unsigned int n)
{
    if (n == 0)
        return 0;
    return (unsigned int)random_word() % n + 1;
}
