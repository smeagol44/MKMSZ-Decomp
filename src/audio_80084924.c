unsigned char wess_delta_size(unsigned value)
{
    unsigned char bytes[12];
    unsigned char *cursor = bytes;
    unsigned char output[12];
    unsigned char *out = output;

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
    return out - output;
}
