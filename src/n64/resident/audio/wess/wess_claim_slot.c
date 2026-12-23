#include "audio_track_setup.h"
#include "audio_message.h"

extern unsigned char field_800A801B;

int wess_claim_slot(SequenceEntry *record, int id, int tag, int reserve, int paramsAddress)
{
    SequenceSlot *slot;
    SequenceTrack *track;
    TrackEntry *source;
    unsigned char *indices;
    unsigned char slotIndex, trackIndex, assigned, count;
    short remaining;

    if (!wess_has_event(id)) return 0;
    wess_enter_critical();
    count = wess_slot_count_byte;
    for (slotIndex = 0; slotIndex < count; slotIndex++) {
        if (!sequence_state->slots[slotIndex].active) break;
    }
    if (slotIndex == count) {
        wess_leave_critical();
        return 0;
    }

    slot = &sequence_state->slots[slotIndex];
    count = field_800A801B;
    remaining = record->count;
    indices = slot->indices;
    assigned = 0;
    for (trackIndex = 0; trackIndex < count; trackIndex++) {
        track = sequence_state->tracks + trackIndex;
        if (!(sequence_state->tracks + trackIndex)->active) {
            source = &record->tracks[assigned];
            track->slotIndex = slotIndex;
            wess_initialize_track(track, source, (TrackParams *)paramsAddress);
            wess_bind_stream(track, source);
            if (reserve) {
                track->reserved = 1;
                track->stopped = 1;
            } else {
                track->reserved = 0;
                track->stopped = 0;
                slot->running++;
            }
            slot->trackCount++;
            sequence_state->activeTracks++;
            *indices++ = trackIndex;
            assigned++;
            if (!--remaining) break;
        }
    }
    /* Exhaustion can leave a valid slot with just part of the event. */
    if (assigned) {
        slot->sequence = id;
        slot->tag = tag;
        if (reserve) {
            slot->status = 0;
            slot->reserved = 1;
        } else {
            slot->reserved = 0;
            slot->status = 1;
        }
        slot->field6 = 0x80;
        slot->field7 = 0x40;
        slot->active = 1;
        sequence_state->activeSlots++;
    }
    wess_leave_critical();
    if (assigned) return slotIndex + 1;
    return 0;
}
