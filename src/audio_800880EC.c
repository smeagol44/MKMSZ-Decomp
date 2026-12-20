#include "audio_module.h"

int wess_read_event(int index, int buffer)
{
    int i, count;
    unsigned size, copied;
    unsigned start = buffer;
    unsigned char *cursor;
    unsigned offset;
    SequenceEntry *entry;

    if (field_800BCE20) {
        if (!wess_in_event_range(index)) return 0;
        entry = MODULE_ENTRY(index);
        count = (unsigned short)entry->count;
        if ((unsigned)count > (unsigned)field_800A8028) return 0;
        offset = entry->offset + field_800BCE1C;
        size = entry->length;
        /* Publish before I/O. The error paths do not undo the store. */
        entry->tracks = (TrackEntry *)buffer;
        buffer += (unsigned short)entry->count * sizeof(TrackEntry);
        ALIGN_EVENT(buffer);
        cursor = (unsigned char *)buffer;
        buffer += size;

        if (!entry->encoding) {
            if (!wess_acquire_event_stream()) {
                wess_report_event_error(1);
                return 0;
            }
            if (wess_seek_rom_stream(field_800BCE18, offset, 0)) {
                wess_report_event_error(3);
                return 0;
            }
            size = entry->length;
            copied = wess_read_rom_stream(cursor, size, field_800BCE18);
            if (size != copied) {
                wess_report_event_error(2);
                return 0;
            }
            wess_release_event_stream();
        } else if (wess_decode_block(entry->encoding, field_800BCE04, offset, cursor, size) < 0) {
            return 0;
        }

        for (i = 0; i < count; i++) {
            entry->tracks[i].header = (TrackHeader *)cursor;
            cursor += sizeof(TrackHeader);
            entry->tracks[i].labels = (unsigned *)cursor;
            cursor += entry->tracks[i].header->labelCount * 4;
            entry->tracks[i].stream = cursor;
            cursor += entry->tracks[i].header->length;
        }
    }
    return buffer - start;
}
