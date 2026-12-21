#include "audio_bank_stream.h"
extern unsigned field_800BC9B0;
extern unsigned char field_800BC9B4;

unsigned char *wess_decode_delta(unsigned char *stream, unsigned *delta)
{
    unsigned value = *stream++;
    unsigned char part;
    if (value & 0x80) {
        value &= 0x7F;
        do {
            part = *stream;
            value = (part & 0x7F) + (value << 7);
            stream++;
        } while (part & 0x80);
        field_800BC9B4 = part;
    }
    *delta = value;
    field_800BC9B0 = value;
    return stream;
}
