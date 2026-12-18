#include "track_params.h"
#include "audio_message.h"

void func_80081A60(int id, TrackParams *params)
{
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (func_8007DD88()) {
        func_80083C3C();
        slot = func_80081760(id);
        if (slot) {
            tracks = slot->trackCount;
            remaining = sequence_state->indexCount;
            index = slot->indices;
            while (remaining--) {
                if (*index != 0xFF) {
                    track = sequence_state->tracks + *index;
                    func_8007FF30(track, slot);
                    func_80082B7C(track, params);
                    if (!--tracks) break;
                }
                index++;
            }
            slot->status = 1;
        }
        func_80083C7C();
    }
}
