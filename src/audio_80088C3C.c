#include "audio_module.h"

int func_80088C3C(int first, int count)
{
    int index, any = 0;

    if (field_800BCE20) {
        index = first;
        if (!count) return 0;
        while (count--) {
            any = 1;
            func_800888F0(index);
            index++;
        }
    }
    return any;
}
