#include "audio_module.h"

int func_80088B8C(int first, int count, int buffer)
{
    int index, total = 0;
    if (field_800BCE20) {
        if (!func_80088028()) return 0;
        index = first;
        if (!count) return 0;
        while (count--) {
            total += func_80088864(index, buffer + total);
            index++;
        }
        func_80088098();
    }
    return total;
}
