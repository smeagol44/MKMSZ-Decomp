#include "track_params.h"
#include "audio_message.h"

void func_80081928(int id)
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
                    track->bit5 = 0;
                    field_800A7FD0[track->driver]->dispatch(track);
                    if (!--tracks) break;
                }
                index++;
            }
            slot->bit6 = 0;
        }
        func_80083C7C();
    }
}
