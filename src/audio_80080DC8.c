#include "track_params.h"
#include "audio_message.h"

void func_80080DC8(int handle, TrackParams *params)
{
    unsigned char count, active;
    SequenceSlot *slot;
    int remaining;
    int tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (func_8007DD88()) {
        func_80083C3C();
        count = field_800A8017;
        active = sequence_state->active;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    if (handle == slot->handle) {
                        tracks = slot->trackCount;
                        remaining = sequence_state->indexCount;
                        index = slot->indices;
                        while (remaining--) {
                            if (*index != 0xFF) {
                                track = sequence_state->tracks + *index;
                                if (params) func_80080ADC(track, params);
                                if (!--tracks) break;
                            }
                            index++;
                        }
                    }
                    if (!--active) break;
                }
                slot++;
            }
        }
        func_80083C7C();
    }
}
