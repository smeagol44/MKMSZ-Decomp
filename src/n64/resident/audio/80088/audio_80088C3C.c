#include "audio_module.h"

int wess_forget_event_range(int first, int count)
{
    int index, any = 0;

    if (field_800BCE20) {
        index = first;
        if (!count) return 0;
        while (count--) {
            any = 1;
            wess_forget_event(index);
            index++;
        }
    }
    return any;
}
