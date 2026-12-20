#include "audio_module.h"

int wess_measure_event_range(int first, int count)
{
    int index, total = 0;
    if (field_800BCE20) {
        index = first;
        if (!count) return 0;
        while (count--) {
            total += wess_measure_event(index);
            index++;
        }
    }
    return total;
}
