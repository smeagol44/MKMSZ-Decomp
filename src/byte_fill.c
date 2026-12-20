void fill_bytes(unsigned char *dst, unsigned char value, unsigned int length)
{
    while (length--)
        *dst++ = value;
}
