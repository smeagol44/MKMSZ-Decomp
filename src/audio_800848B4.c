unsigned char *wess_encode_delta(unsigned char *out, unsigned value)
{
    unsigned char bytes[12];
    unsigned char *cursor = bytes;

    *cursor++ = value & 0x7F;
    while (value >>= 7) {
        *cursor++ = (value & 0x7F) | 0x80;
    }
    cursor--;
    for (;;) {
        *out++ = *cursor;
        if (!(*cursor & 0x80)) break;
        cursor--;
    }
    return out;
}
