#include "sequence.h"
#include "audio_message.h"

void func_80081204(int handle, int extra, int value)
{
    unsigned char count, active;
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;
    int saved;

    if (func_8007DD88()) {
        func_80083C3C();
        count = field_800A8017;
        active = sequence_state->active;
        slot = sequence_state->slots;
        if (active) {
            if (extra) {
                saved = func_800862D0();
                func_800862C4(value);
            }
            while (count--) {
                if (slot->active) {
                    if (handle == slot->handle && slot->bit3) {
                        slot->bit3 = 0;
                        tracks = slot->trackCount;
                        remaining = sequence_state->indexCount;
                        index = slot->indices;
                        while (remaining--) {
                            if (*index != 0xFF) {
                                track = sequence_state->tracks + *index;
                                field_800A7FD0[track->driver]->dispatch(track);
                                if (!--tracks) break;
                            }
                            index++;
                        }
                    }
                    if (!--active) break;
                }
                slot++;
            }
            if (extra) func_800862C4(saved);
        }
        func_80083C7C();
    }
}
