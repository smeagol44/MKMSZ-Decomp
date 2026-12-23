#include "audio_module.h"

int wess_load_event_range(int first, int count, int buffer)
{
    int index, total = 0;
    if (field_800BCE20) {
        if (!wess_acquire_event_stream()) return 0;
        index = first;
        /* An empty range returns with the open count still raised. */
        if (!count) return 0;
        while (count--) {
            total += wess_load_event(index, buffer + total);
            index++;
        }
        wess_release_event_stream();
    }
    return total;
}
