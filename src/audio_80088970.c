#include "audio_module.h"

int func_80088970(short *input)
{
    short *list;
    int total = 0;

    if (field_800BCE20) {
        if (*input != -1) {
            list = input;
            do {
                total += func_800887A8(*list);
                list++;
            } while (*list != -1);
        }
    }
    return total;
}
