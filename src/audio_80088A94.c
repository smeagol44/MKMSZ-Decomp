#include "audio_module.h"

int func_80088A94(short *input)
{
    short *list;
    int any = 0;

    if (field_800BCE20) {
        list = input;
        while (*list != -1) {
            func_800888F0(*list);
            any = 1;
            list++;
        }
    }
    return any;
}
