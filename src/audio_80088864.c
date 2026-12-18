#include "audio_module.h"

int func_80088864(int index, int buffer)
{
    int size = 0;

    if (field_800BCE20) {
        if (!func_80087FFC(index)) return 0;
        if (!MODULE_ENTRY(index)->tracks) size = func_800880EC(index, buffer);
    }
    return size;
}
