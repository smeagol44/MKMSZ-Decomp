void synth_copy_bytes(unsigned char *src, unsigned char *dest, int length)
{
    int i;
    for (i = 0; i < length; i++)
        *dest++ = *src++;
}
