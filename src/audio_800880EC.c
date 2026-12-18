#include "audio_module.h"

int func_800880EC(int index, int buffer)
{
    int i, count;
    unsigned size, copied;
    unsigned start = buffer;
    unsigned char *cursor;
    unsigned offset;
    SequenceEntry *entry;

    if (field_800BCE20) {
        if (!func_80087FFC(index)) return 0;
        entry = MODULE_ENTRY(index);
        count = (unsigned short)entry->count;
        if ((unsigned)count > (unsigned)field_800A8028) return 0;
        offset = entry->offset + field_800BCE1C;
        size = entry->length;
        entry->tracks = (TrackEntry *)buffer;
        buffer += (unsigned short)entry->count * sizeof(TrackEntry);
        ALIGN_EVENT(buffer);
        cursor = (unsigned char *)buffer;
        buffer += size;

        if (!entry->encoding) {
            if (!func_80088028()) {
                func_80087FA0(1);
                return 0;
            }
            if (func_80083E54(field_800BCE18, offset, 0)) {
                func_80087FA0(3);
                return 0;
            }
            size = entry->length;
            copied = func_80083E00(cursor, size, field_800BCE18);
            if (size != copied) {
                func_80087FA0(2);
                return 0;
            }
            func_80088098();
        } else if (func_80083BB4(entry->encoding, field_800BCE04, offset, cursor, size) < 0) {
            return 0;
        }

        for (i = 0; i < count; i++) {
            entry->tracks[i].header = (TrackHeader *)cursor;
            cursor += sizeof(TrackHeader);
            entry->tracks[i].field4 = (unsigned *)cursor;
            cursor += entry->tracks[i].header->fieldE * 4;
            entry->tracks[i].stream = cursor;
            cursor += entry->tracks[i].header->length;
        }
    }
    return buffer - start;
}
