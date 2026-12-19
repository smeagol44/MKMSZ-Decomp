#include "audio_module.h"

int func_800889E8(short *input, int buffer)
{
    short *list;
    int total = 0;

    if (field_800BCE20) {
        if (!func_80088028()) return 0;
        if (*input != -1) {
            list = input;
            do {
                total += func_80088864(*list, buffer + total);
                list++;
            } while (*list != -1);
        }
        func_80088098();
    }
    return total;
}
