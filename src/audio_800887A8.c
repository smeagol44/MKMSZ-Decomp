#include "audio_module.h"

int func_800887A8(int index)
{
    unsigned descriptors;
    int size = 0;
    SequenceEntry *entry;
    unsigned count;

    if (field_800BCE20) {
        if (!func_80087FFC(index)) return 0;
        entry = MODULE_ENTRY(index);
        count = (unsigned short)entry->count;
        if (count > (unsigned)field_800A8028) return 0;
        if (!entry->tracks) {
            descriptors = (unsigned short)entry->count * sizeof(TrackEntry);
            ALIGN_EVENT(descriptors);
            size = entry->length + descriptors;
        }
    }
    return size;
}
