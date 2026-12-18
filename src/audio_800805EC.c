#include "sequence.h"
#include "audio_message.h"

extern void func_80086074(int);
extern void func_800860A4(void);

void func_800805EC(int mode, int value)
{
    int count, active;
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (func_8007DD88()) {
        func_80083C3C();
        if (mode == 1) func_80086074(value);
        count = field_800A8014;
        active = sequence_state->active;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active && slot->bit5) {
                    slot->bit5 = 0;
                    tracks = slot->trackCount;
                    remaining = sequence_state->indexCount;
                    index = slot->indices;
                    while (remaining--) {
                        if (*index != 0xFF) {
                            track = sequence_state->tracks + *index;
                            if (mode == 1) field_800A7FD0[track->driver]->pause(track);
                            func_8007FF80(track, slot);
                            if (!--tracks) break;
                        }
                        index++;
                    }
                    if (!--active) break;
                }
                slot++;
            }
        }
        if (mode == 1) func_800860A4();
        func_80083C7C();
    }
}
