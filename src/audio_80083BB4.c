#include "audio_decode.h"

int func_80083BB4(unsigned char encoding, void *file, unsigned offset,
                  void *dest, unsigned size)
{
    if (field_800BA594)
        return field_800BA594(encoding, file, offset, dest, size);
    return -1;
}
