#include "audio_module.h"

int wess_forget_event_list(short *input)
{
    short *list;
    int any = 0;

    if (field_800BCE20) {
        list = input;
        while (*list != -1) {
            wess_forget_event(*list);
            any = 1;
            list++;
        }
    }
    return any;
}
