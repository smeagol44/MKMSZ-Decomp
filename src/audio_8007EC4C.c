#include "audio_track_setup.h"
#include "audio_message.h"

extern unsigned char field_800A801B;

int func_8007EC4C(unsigned char *record, int id, int handle, int paused, int params)
{
    SequenceSlot *slot;
    SequenceTrack *track;
    TrackEntry *source;
    unsigned char *indices;
    unsigned char slotIndex, trackIndex, assigned, count;
    short remaining;

    if (!func_8007DDAC(id)) return 0;
    func_80083C3C();
    count = field_800A8017;
    for (slotIndex = 0; slotIndex < count; slotIndex++) {
        if (!sequence_state->slots[slotIndex].active) break;
    }
    if (slotIndex == count) {
        func_80083C7C();
        return 0;
    }

    slot = &sequence_state->slots[slotIndex];
    count = field_800A801B;
    remaining = ((SequenceEntry *)record)->count;
    indices = slot->indices;
    assigned = 0;
    for (trackIndex = 0; trackIndex < count; trackIndex++) {
        track = sequence_state->tracks + trackIndex;
        if (!(sequence_state->tracks + trackIndex)->bit7) {
            source = &((SequenceEntry *)record)->tracks[assigned];
            track->slotIndex = slotIndex;
            func_8007E90C(track, source, (TrackParams *)params);
            func_8007EBD8(track, source);
            if (paused) {
                track->bit5 = 1;
                track->bit4 = 1;
            } else {
                track->bit5 = 0;
                track->bit4 = 0;
                slot->running++;
            }
            slot->trackCount++;
            sequence_state->activeTracks++;
            *indices++ = trackIndex;
            assigned++;
            if (!--remaining) break;
        }
    }
    if (assigned) {
        slot->sequence = id;
        slot->handle = handle;
        if (paused) {
            slot->status = 0;
            slot->bit6 = 1;
        } else {
            slot->bit6 = 0;
            slot->status = 1;
        }
        slot->field6 = 0x80;
        slot->field7 = 0x40;
        slot->active = 1;
        sequence_state->active++;
    }
    func_80083C7C();
    if (assigned) return slotIndex + 1;
    return 0;
}
