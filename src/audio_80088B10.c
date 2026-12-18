#include "audio_module.h"

int func_80088B10(int first, int count)
{
    int index, total = 0;
    if (field_800BCE20) {
        index = first;
        if (!count) return 0;
        while (count--) {
            total += func_800887A8(index);
            index++;
        }
    }
    return total;
}
