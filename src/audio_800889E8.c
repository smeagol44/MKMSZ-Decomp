#include "audio_module.h"

int wess_load_event_list(short *input, int buffer)
{
    short *list;
    int total = 0;

    if (field_800BCE20) {
        if (!wess_acquire_event_stream()) return 0;
        if (*input != -1) {
            list = input;
            do {
                total += wess_load_event(*list, buffer + total);
                list++;
            } while (*list != -1);
        }
        wess_release_event_stream();
    }
    return total;
}
