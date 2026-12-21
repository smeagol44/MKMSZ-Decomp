void wess_zero_workspace(unsigned char *dst, unsigned int count)
{
    while (count--)
        *dst++ = 0;
}
