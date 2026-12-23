#include "audio_module.h"

int wess_forget_event(int index)
{
    int cleared = 0;

    if (field_800BCE20) {
        if (!wess_in_event_range(index)) return 0;
        if (MODULE_ENTRY(index)->tracks) {
            MODULE_ENTRY(index)->tracks = 0;
            cleared = 1;
        }
    }
    return cleared;
}
