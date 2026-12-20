#include "audio_module.h"

int wess_load_event(int index, int buffer)
{
    int size = 0;

    if (field_800BCE20) {
        if (!wess_in_event_range(index)) return 0;
        if (!MODULE_ENTRY(index)->tracks) size = wess_read_event(index, buffer);
    }
    return size;
}
