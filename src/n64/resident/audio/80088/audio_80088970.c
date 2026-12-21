#include "audio_module.h"

int wess_measure_event_list(short *input)
{
    short *list;
    int total = 0;

    if (field_800BCE20) {
        if (*input != -1) {
            list = input;
            do {
                total += wess_measure_event(*list);
                list++;
            } while (*list != -1);
        }
    }
    return total;
}
