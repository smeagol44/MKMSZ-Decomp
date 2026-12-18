#include "sequence.h"
#include "audio_message.h"
extern void func_800860B0(short, unsigned char, SequenceTrack *);

void func_800808AC(int notify)
{
    int count, active;
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (func_8007DD88()) {
        func_80083C3C();
        count = field_800A8014;
        active = sequence_state->active;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active && slot->bit4) {
                    slot->bit4 = 0;
                    tracks = slot->trackCount;
                    remaining = sequence_state->indexCount;
                    index = slot->indices;
                    while (remaining--) {
                        if (*index != 0xFF) {
                            track = sequence_state->tracks + *index;
                            func_8007FF30(track, slot);
                            if (notify) func_800860B0(slot->sequence, *index, track);
                            if (!--tracks) break;
                        }
                        index++;
                    }
                    if (!--active) break;
                }
                slot++;
            }
        }
        func_80083C7C();
    }
}
