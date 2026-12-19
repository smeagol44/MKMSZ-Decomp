#include "track_params.h"
#include "audio_message.h"

void func_80081F38(int id, short rate)
{
    int step;
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (func_8007DD88()) {
        step = 0;
        func_80083C3C();
        slot = func_80081760(id);
        if (slot) {
            tracks = slot->trackCount;
            remaining = sequence_state->indexCount;
            index = slot->indices;
            /* A zero result forces a fresh conversion at the next live index. */
            while (remaining--) {
                if (*index != 0xFF) {
                    track = sequence_state->tracks + *index;
                    track->rate = rate;
                    if (!step)
                        step = func_80083CC4(func_80083CBC(), track->factor, track->rate);
                    track->step = step;
                    if (!--tracks) break;
                }
                index++;
            }
        }
        func_80083C7C();
    }
}
